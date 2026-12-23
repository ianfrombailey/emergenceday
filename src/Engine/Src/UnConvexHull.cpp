// the convex pieces of a simple collision shape.
#include "EngineClasses.h"
#include "UnConvexHull.h"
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

// needs the physics cooker
UBOOL GenerateHullData(FKConvexElem& elem) { NOT_DECOMPILED(0x82577e28); }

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
