// the convex pieces of a simple collision shape.
#include "EngineClasses.h"
#include "UnConvexHull.h"
#include "NxCooking.h"
#include "NxMeshes.h"
#include "UnParticle.h"
#include "UnPhysicsScene.h"
#include "UnMatrix.h"
#include "UnLinker.h"
#include "UnMath.h"
#include "UnStaticMesh.h"
#include <cmath>

void AddVertexIfNotPresent(TArray<FVector>& vertices, const FVector& vertex)
{
    for (INT i = 0; i < vertices.Num(); i++) {
        const FVector d = vertex - vertices(i);
        if (d.X * d.X + d.Y * d.Y + d.Z * d.Z < 4e-6f)
            return;
    }
    vertices.AddItem(vertex);
}
static void RemoveDuplicateVertices(TArray<FVector>& vertices)
{
    const TArray<FVector> copy = vertices;
    vertices.Empty();
    for (INT i = 0; i < copy.Num(); i++)
        AddVertexIfNotPresent(vertices, copy(i));
}
static FLOAT Length(const FVector& v) { return std::sqrt(v.X * v.X + v.Y * v.Y + v.Z * v.Z); }

UBOOL EnsureHullIsValid(TArray<FVector>& vertices)
{
    constexpr FLOAT minimum = 0.01f;
    RemoveDuplicateVertices(vertices);
    if (vertices.Num() < 3)
        return 0;

    // the point furthest from the first
    const FVector a = vertices(0);
    INT second = -1;
    FLOAT best = 0.f;
    for (INT i = 1; i < vertices.Num(); i++)
        if (const FLOAT distance = Length(vertices(i) - a); distance > best) {
            best = distance;
            second = i;
        }
    if (second == -1 || !(best >= minimum))
        return 0;

    // the one furthest from the line through both
    const FVector line = vertices(second) - a;
    INT third = -1;
    best = 0.f;
    for (INT i = 1; i < vertices.Num(); i++) {
        if (i == second)
            continue;
        const FLOAT distance = Length(Cross(line, a - vertices(i))) / Length(line);
        if (distance > best) {
            best = distance;
            third = i;
        }
    }
    if (third == -1 || !(best >= minimum))
        return 0;

    // the one furthest from the plane
    FVector normal = Cross(line, vertices(third) - a);
    if (Dot(normal, normal) < 1e-8f)
        return 0;
    normal = SafeNormal(normal);
    best = 0.f;
    for (INT i = 1; i < vertices.Num(); i++) {
        if (i == second || i == third)
            continue;
        const FLOAT distance = std::fabs(Dot(vertices(i) - a, normal));
        if (!(distance < best))
            best = distance;
    }
    return best >= minimum;
}

// 82577b40: a direction counts the same as its opposite
static void AddDirectionIfNotPresent(TArray<FVector>& directions, const FVector& direction)
{
    for (INT i = 0; i < directions.Num(); i++)
        if (std::fabs(std::fabs(Dot(direction, directions(i))) - 1.f) < 0.01f)
            return;
    directions.AddItem(direction);
}

// 82577d00
static void AddEdgeIfNotPresent(TArray<INT>& edges, INT start, INT end)
{
    for (INT i = 0; i < edges.Num() / 2; i++) {
        const INT a = edges(i * 2);
        const INT b = edges(i * 2 + 1);
        if ((a == start && b == end) || (b == start && a == end))
            return;
    }
    edges.AddItem(start);
    edges.AddItem(end);
}

// 82577bb8: the first two triangles that have both ends of an edge
static void GetEdgeTriangles(INT start, INT end, const TArray<INT>& triangles, INT& first, INT& second)
{
    first = INDEX_NONE;
    second = INDEX_NONE;
    for (INT i = 0; i < triangles.Num() / 3; i++) {
        const INT* const corners = &triangles(i * 3);
        const auto hasCorner = [corners](INT v) { return corners[0] == v || corners[1] == v || corners[2] == v; };
        if (!hasCorner(start) || !hasCorner(end))
            continue;
        if (first == INDEX_NONE)
            first = i;
        else if (second == INDEX_NONE)
            second = i;
    }
}

static void AddPlaneIfNotPresent(TArray<FPlane>& planes, const FVector& normal, FLOAT distance)
{
    for (INT i = 0; i < planes.Num(); i++) {
        const FPlane& plane = planes(i);
        const FLOAT dot = plane.X * normal.X + plane.Y * normal.Y + plane.Z * normal.Z;
        if (std::fabs(dot - 1.f) < 0.01f && std::fabs(plane.W - distance) < 0.1f)
            return;
    }
    FPlane plane;
    plane.X = normal.X;
    plane.Y = normal.Y;
    plane.Z = normal.Z;
    plane.W = distance;
    planes.AddItem(plane);
}

static NxConvexMesh* CookHull(const TArray<FVector>& vertices)
{
    TArray<FVector> points;
    for (INT i = 0; i < vertices.Num(); i++)
        points.AddItem(vertices(i) * U2PScale);
    if (!EnsureHullIsValid(points))
        return nullptr;
    NxConvexMeshDesc desc;
    desc.numVertices = points.Num();
    desc.pointStrideBytes = sizeof(FVector);
    desc.points = points.GetData();
    desc.flags = NX_CF_COMPUTE_CONVEX;
    TArray<BYTE> cookedData;
    FNxMemoryBuffer buffer(&cookedData);
    return NxCookConvexMesh(desc, buffer) ? GNovodexSDK->createConvexMesh(buffer) : nullptr;
}

// 82577e28: the physics cooker finds the hull, its points and triangles are taken back
UBOOL GenerateHullData(FKConvexElem& elem)
{
    elem.FaceTriData.Empty();
    elem.EdgeDirections.Empty();
    elem.FaceNormalDirections.Empty();
    elem.FacePlaneData.Empty();
    elem.ElemBox = FBox{};
    NxConvexMesh* const mesh = CookHull(elem.VertexData);
    if (!mesh)
        return 0;

    const INT vertexCount = mesh->getCount(0, NX_ARRAY_VERTICES);
    const FVector* const vertices = static_cast<const FVector*>(mesh->getBase(0, NX_ARRAY_VERTICES));
    elem.VertexData.Empty();
    for (INT i = 0; i < vertexCount; i++) {
        const FVector vertex = vertices[i] * P2UScale;
        elem.VertexData.AddItem(vertex);
        AddBox(elem.ElemBox, FBox{ vertex, vertex, 1 });
    }

    const INT triangleCount = mesh->getCount(0, NX_ARRAY_TRIANGLES);
    const INT* corners = static_cast<const INT*>(mesh->getBase(0, NX_ARRAY_TRIANGLES));
    TArray<INT> edges;
    TArray<FVector> normals;
    for (INT i = 0; i < triangleCount; i++, corners += 3) {
        const INT a = corners[0];
        const INT b = corners[1];
        const INT c = corners[2];
        elem.FaceTriData.AddItem(a);
        elem.FaceTriData.AddItem(c);
        elem.FaceTriData.AddItem(b);
        AddEdgeIfNotPresent(edges, a, c);
        AddEdgeIfNotPresent(edges, c, b);
        AddEdgeIfNotPresent(edges, b, a);
        const FVector origin = elem.VertexData(a);
        const FVector normal = SafeNormal(Cross(elem.VertexData(b) - origin, elem.VertexData(c) - origin));
        normals.AddItem(normal);
        AddDirectionIfNotPresent(elem.FaceNormalDirections, normal);
        AddPlaneIfNotPresent(elem.FacePlaneData, normal, Dot(origin, normal));
    }

    // an edge inside of a flat face is none
    for (INT i = 0; i < edges.Num() / 2; i++) {
        const INT start = edges(i * 2);
        const INT end = edges(i * 2 + 1);
        INT first;
        INT second;
        GetEdgeTriangles(start, end, elem.FaceTriData, first, second);
        if (first != INDEX_NONE && second != INDEX_NONE && Dot(normals(first), normals(second)) < 0.99f)
            AddDirectionIfNotPresent(elem.EdgeDirections, SafeNormal(elem.VertexData(start) - elem.VertexData(end)));
    }
    GNovodexSDK->releaseConvexMesh(*mesh);
    GenPermutedVertexData(elem);
    return 1;
}

// the vertices in fours, each axis in a plane of its own. the rest is filled up with its first one.
void GenPermutedVertexData(FKConvexElem& elem)
{
    const INT count = elem.VertexData.Num();
    const INT groups = count / 4;
    const INT rest = count % 4;
    elem.PermutedVertexData.Empty(groups * 3 + (rest ? 3 : 0));

    const auto add = [&elem](const FVector& a, const FVector& b, const FVector& c, const FVector& d) {
        for (FLOAT FVector::*axis : { &FVector::X, &FVector::Y, &FVector::Z }) {
            FPlane plane;
            plane.X = a.*axis;
            plane.Y = b.*axis;
            plane.Z = c.*axis;
            plane.W = d.*axis;
            elem.PermutedVertexData.AddItem(plane);
        }
    };
    const TArray<FVector>& v = elem.VertexData;
    // counts by the planes and not by the vertices, as the original does: from four groups on some are left out
    for (INT i = 0; i < groups * 3; i += 4)
        add(v(i), v(i + 1), v(i + 2), v(i + 3));
    if (!rest)
        return;
    const INT first = groups * 3 + 1;
    const FVector& a = v(first);
    if (rest == 1)
        add(a, a, a, a);
    else if (rest == 2)
        add(a, v(first + 1), a, a);
    else
        add(a, v(first + 1), v(first + 2), a);
}

static void UpgradeConvexElems(UObject* owner, TArray<FKConvexElem>& elems)
{
    if (IsTemplate(owner, RF_ClassDefaultObject | RF_ArchetypeObject))
        return;
    if (owner->GetLinkerVersion() < 0x122) {
        for (INT i = 0; i < elems.Num();)
            if (GenerateHullData(elems(i)))
                i++;
            else
                elems.Remove(i); // 823bda38
        owner->MarkPackageDirty();
    }
    if (owner->GetLinkerVersion() < 0x15d)
        for (INT i = 0; i < elems.Num(); i++)
            GenPermutedVertexData(elems(i));
}
void UBrushComponent::PostLoad()
{
    Super::PostLoad();
    UpgradeConvexElems(this, BrushAggGeom.ConvexElems);
}
void URB_BodySetup::PostLoad()
{
    Super::PostLoad();
    UpgradeConvexElems(this, AggGeom.ConvexElems);
}
void UBrushComponent::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer > 0xec)
        ar << reinterpret_cast<FKCachedConvexData&>(CachedPhysBrushData);
}

// 82513cb8: adds the convex parts of the brush in world space
INT UBrushComponent::GetConvexVolumes(TArray<FConvexVolume>& volumes) const
{
    for (INT i = 0; i < BrushAggGeom.ConvexElems.Num(); i++) {
        FConvexVolume volume;
        volume.Planes = BrushAggGeom.ConvexElems(i).FacePlaneData;
        for (INT p = 0; p < volume.Planes.Num(); p++)
            volume.Planes(p) = TransformPlane(volume.Planes(p), LocalToWorld, MatrixDeterminant(LocalToWorld), TransposeAdjoint(LocalToWorld));
        volume.Init();
        volumes.AddItem(volume);
    }
    return BrushAggGeom.ConvexElems.Num();
}
