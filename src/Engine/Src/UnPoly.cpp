// polygons, and the hulls that are cut out of the planes of a brush.
#include "UnConvexHull.h"
#include "UnMatrix.h"
#include "UnModel.h"
#include "UnSkelControl.h"

#include <cmath>

constexpr FLOAT PolySplitThreshold = 0.25f;
constexpr FLOAT PolySize = 262144.f; // no brush is larger
constexpr BYTE NF_NotCsg = 0x21;

static FLOAT PlaneDistance(const FPlane& plane, const FVector& v) { return plane.X * v.X + plane.Y * v.Y + plane.Z * v.Z - plane.W; }

// 82534f90: which side of the plane the polygon is on. one that is on both is cut into front and back
FPoly::ESide FPoly::SplitWithPlane(const FPlane& plane, FPoly* front, FPoly* back) const
{
    bool bHasFront = false;
    bool bHasBack = false;
    TArray<BYTE> isBehind;
    for (INT i = 0; i < Vertices.Num(); i++) {
        const FLOAT distance = PlaneDistance(plane, Vertices(i));
        isBehind.AddItem(distance < 0.f);
        bHasFront |= distance > PolySplitThreshold;
        bHasBack |= distance < -PolySplitThreshold;
    }
    if (!bHasFront)
        return bHasBack ? SP_Back : SP_Coplanar;
    if (!bHasBack)
        return SP_Front;
    if (!front)
        return SP_Split;

    INT previous = Vertices.Num() - 1;
    for (INT i = 0; i < Vertices.Num(); previous = i++) {
        const FVector& from = Vertices(previous);
        const FVector& to = Vertices(i);
        if (isBehind(i) != isBehind(previous)) {
            const FVector edge = to - from;
            const FVector normal = MakeVector(plane.X, plane.Y, plane.Z);
            const FVector cut = from + edge * ((plane.W - Dot(from, normal)) / Dot(normal, edge));
            front->Vertices.AddItem(cut);
            back->Vertices.AddItem(cut);
        }
        (isBehind(i) ? back : front)->Vertices.AddItem(to);
    }
    for (FPoly* const half : { front, back }) {
        half->Base = Base;
        half->Normal = Normal;
        half->PolyFlags = PolyFlags;
    }
    return SP_Split;
}

// 82535360: keeps what is in front of the plane, gives the number of vertices left
INT FPoly::Split(const FVector& normal, const FVector& base)
{
    FPlane plane;
    plane.X = normal.X;
    plane.Y = normal.Y;
    plane.Z = normal.Z;
    plane.W = Dot(base, normal);
    FPoly front{};
    FPoly back{};
    switch (SplitWithPlane(plane, &front, &back)) {
    case SP_Back:
        return 0;
    case SP_Split:
        *this = front;
        break;
    default:
        break;
    }
    return Vertices.Num();
}

// 82534d80: the original adds up the whole parallelograms, so it is twice the area
FLOAT FPoly::Area() const
{
    FLOAT area = 0.f;
    for (INT i = 2; i < Vertices.Num(); i++) {
        const FVector normal = Cross(Vertices(i - 1) - Vertices(0), Vertices(i) - Vertices(0));
        area += std::sqrt(Dot(normal, normal));
    }
    return area;
}

// the point of the model at a corner. the corners are cut out of the planes, so they are a little off
static FVector FindModelPoint(const UModel* model, const FVector& corner)
{
    INT nearest = INDEX_NONE;
    FLOAT nearestDistance = 3.4e38f;
    for (INT i = 0; i < model->Verts.Num(); i++) {
        const INT point = model->Verts(i).pVertex;
        if (point < 0 || point >= model->Points.Num())
            continue;
        const FVector delta = corner - model->Points(point);
        const FLOAT distance = Dot(delta, delta);
        if (distance < nearestDistance) {
            nearestDistance = distance;
            nearest = point;
        }
    }
    return nearest == INDEX_NONE || nearestDistance >= 0.01f ? corner : model->Points(nearest);
}

// 82586e60
static void AddCorner(TArray<FVector>& vertices, const FVector& corner)
{
    for (INT i = 0; i < vertices.Num(); i++) {
        const FVector delta = corner - vertices(i);
        if (Dot(delta, delta) < 0.0001f)
            return;
    }
    vertices.AddItem(corner);
}

static bool IsFlat(const TArray<FVector>& points)
{
    const FVector first = points(0);
    const FVector direction = SafeNormal(points(1) - first);
    INT i = 2;
    FVector other = {};
    for (; i < points.Num(); i++) {
        other = SafeNormal(points(i) - first);
        if (Dot(other, direction) < 0.99f)
            break;
    }
    if (i == points.Num())
        return true;
    const FVector normal = SafeNormal(Cross(direction, other));
    for (i = 2; i < points.Num(); i++)
        if (Dot(points(i), normal) - Dot(first, normal) > 0.01f)
            return false;
    return true;
}

// 82586ef0: the space behind all planes as a hull. false when no plane touches it
static UBOOL AddHullFromPlanes(FKAggregateGeom& geom, const TArray<FPlane>& planes, const UModel* model)
{
    const INT index = geom.ConvexElems.AddZeroed();
    FKConvexElem& hull = geom.ConvexElems(index);
    FLOAT area = 0.f;
    for (INT i = 0; i < planes.Num(); i++) {
        const FVector normal = MakeVector(planes(i).X, planes(i).Y, planes(i).Z);
        FVector axisX;
        FVector axisY;
        FindAxesAcross(normal, axisX, axisY);
        const FVector base = normal * planes(i).W;
        FPoly poly{};
        poly.Normal = normal;
        poly.Vertices.AddItem(base + axisX * PolySize + axisY * PolySize);
        poly.Vertices.AddItem(base - axisX * PolySize + axisY * PolySize);
        poly.Vertices.AddItem(base - axisX * PolySize - axisY * PolySize);
        poly.Vertices.AddItem(base + axisX * PolySize - axisY * PolySize);

        for (INT j = 0; j < planes.Num(); j++) {
            if (i == j)
                continue;
            const FVector other = MakeVector(planes(j).X, planes(j).Y, planes(j).Z);
            if (!poly.Split(-other, other * planes(j).W)) {
                poly.Vertices.Empty();
                break;
            }
        }
        if (poly.Vertices.Num() > 0) {
            area += poly.Area();
            for (INT v = 0; v < poly.Vertices.Num(); v++)
                AddCorner(hull.VertexData, FindModelPoint(model, poly.Vertices(v)));
        }
    }
    if (!(area >= 0.001f))
        return 0;
    // a hull without a volume is no error, there is only nothing to add
    if (hull.VertexData.Num() <= 3 || IsFlat(hull.VertexData) || !GenerateHullData(hull))
        geom.ConvexElems.Remove(index);
    return 1;
}

// 82587798: every solid leaf of the tree becomes a hull. planes are those on the way to the node
UBOOL ModelToHulls(FKAggregateGeom& geom, const UModel* model, INT nodeIndex, UBOOL bOutside, TArray<FPlane>& planes)
{
    if (!model->Nodes.Num())
        return 1;
    const FBspNode& node = model->Nodes(nodeIndex);
    const bool bIsCsg = node.NumVertices > 0 && !(node.NodeFlags & NF_NotCsg);

    planes.AddItem(node.Plane);
    if (node.iBack != INDEX_NONE) {
        if (!ModelToHulls(geom, model, node.iBack, bOutside && !bIsCsg, planes))
            return 0;
    } else if (!bOutside || bIsCsg) {
        if (!AddHullFromPlanes(geom, planes, model))
            return 0;
    }
    planes.Remove(planes.Num() - 1);

    if (node.iFront == INDEX_NONE && (bOutside || bIsCsg))
        return 1;
    FPlane flipped;
    flipped.X = -node.Plane.X;
    flipped.Y = -node.Plane.Y;
    flipped.Z = -node.Plane.Z;
    flipped.W = -node.Plane.W;
    planes.AddItem(flipped);
    if (node.iFront == INDEX_NONE ? !AddHullFromPlanes(geom, planes, model) : !ModelToHulls(geom, model, node.iFront, bOutside || bIsCsg, planes))
        return 0;
    planes.Remove(planes.Num() - 1);
    return 1;
}
