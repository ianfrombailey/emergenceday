// makes the shapes of the physics sdk from the simple shapes of a body, and cooks the ones that need it.
#include "NxCooking.h"
#include "NxQuickLoad.h"
#include "UnAnimUnwritten.h"
#include "UnParticle.h"
#include "UnPhysicsScene.h"
#include "UnStaticMesh.h"

#include <cmath>
#include <memory>

static UBOOL IsUniform(const FVector& scale)
{
    return std::fabs(scale.X - scale.Y) < KINDA_SMALL_NUMBER && std::fabs(scale.Y - scale.Z) < KINDA_SMALL_NUMBER;
}

static FBox BoxAround(const FVector& center, FLOAT radius)
{
    const FVector extent = MakeVector(radius, radius, radius);
    FBox box;
    box.Min = center - extent;
    box.Max = center + extent;
    box.IsValid = 1;
    return box;
}

static FMatrix ScaledTransform(const FMatrix& elem, FLOAT scale)
{
    FMatrix m = elem;
    MatrixRow(m, 3) = MatrixRow(m, 3) * scale;
    return m;
}

// 82574520
static FBox CalcSphereAABB(const FKSphereElem& sphere, const FMatrix& bone, FLOAT scale)
{
    return BoxAround(TransformPoint(bone, MatrixRow(sphere.TM, 3) * scale), sphere.Radius * scale);
}

// 82574ee8
static FBox CalcBoxAABB(const FKBoxElem& elem, const FMatrix& bone, FLOAT scale)
{
    FBox box;
    box.Max = MakeVector(elem.X * scale * 0.5f, elem.Y * scale * 0.5f, elem.Z * scale * 0.5f);
    box.Min = -box.Max;
    box.IsValid = 1;
    return TransformBox(box, ScaledTransform(elem.TM, scale) * bone);
}

// 82575d48
static FBox CalcSphylAABB(const FKSphylElem& sphyl, const FMatrix& bone, FLOAT scale)
{
    // (the axis and the middle are all it needs of the element's place in the world)
    const FVector middle = TransformPoint(bone, MatrixRow(sphyl.TM, 3) * scale);
    const FVector halfLength = TransformNormal(bone, MatrixRow(sphyl.TM, 2)) * (sphyl.Length * scale * 0.5f);
    FBox box = BoxAround(middle + halfLength, sphyl.Radius * scale);
    AddBox(box, BoxAround(middle - halfLength, sphyl.Radius * scale));
    return box;
}

// 82576528
static FBox CalcConvexAABB(const FKConvexElem& convex, const FMatrix& bone, const FVector& scale)
{
    FMatrix scaling = MatrixIdentity;
    scaling.XPlane.X = scale.X;
    scaling.YPlane.Y = scale.Y;
    scaling.ZPlane.Z = scale.Z;
    return TransformBox(convex.ElemBox, scaling * bone);
}

// 82571168: only hulls can be scaled by a different amount on each axis
FBox CalcGeomAABB(const FKAggregateGeom& geom, const FMatrix& bone, const FVector& scale)
{
    FBox box = {};
    if (IsUniform(scale)) {
        for (INT i = 0; i < geom.SphereElems.Num(); i++)
            AddBox(box, CalcSphereAABB(geom.SphereElems(i), bone, scale.X));
        for (INT i = 0; i < geom.BoxElems.Num(); i++)
            AddBox(box, CalcBoxAABB(geom.BoxElems(i), bone, scale.X));
        for (INT i = 0; i < geom.SphylElems.Num(); i++)
            AddBox(box, CalcSphylAABB(geom.SphylElems(i), bone, scale.X));
    }
    for (INT i = 0; i < geom.ConvexElems.Num(); i++)
        AddBox(box, CalcConvexAABB(geom.ConvexElems(i), bone, scale));
    return box;
}

// 82572f98: a hull that cannot be cooked is left out
void MakeConvexCookedData(FKCachedConvexData& cookedData, const FKAggregateGeom& geom, const FVector& scale)
{
    cookedData.CachedConvexElements.Empty();
    for (INT i = 0; i < geom.ConvexElems.Num(); i++) {
        const TArray<FVector>& vertices = geom.ConvexElems(i).VertexData;
        if (!vertices.Num())
            continue;
        TArray<NxVec3> points;
        points.AddZeroed(vertices.Num());
        for (INT v = 0; v < vertices.Num(); v++)
            points(v) = U2NPosition(Multiply(vertices(v), scale));

        NxConvexMeshDesc desc;
        desc.numVertices = points.Num();
        desc.pointStrideBytes = sizeof(NxVec3);
        desc.points = &points(0);
        desc.flags = NX_CF_COMPUTE_CONVEX | NX_CF_INFLATE_CONVEX | NX_CF_USE_UNCOMPRESSED_NORMALS;
        const INT index = cookedData.CachedConvexElements.AddZeroed();
        FNxMemoryBuffer buffer(&cookedData.CachedConvexElements(index).ConvexElementData);
        if (!NxCookConvexMeshQL(desc, buffer))
            cookedData.CachedConvexElements.Remove(index);
    }
}

// 825de238
static void GetTriangle(const NxConvexMeshDesc& desc, u32 index, const NxVec3* (&vertices)[3])
{
    const u32 flip = desc.flags & NX_CF_FLIPNORMALS;
    const BYTE* const triangle = static_cast<const BYTE*>(desc.triangles) + desc.triangleStrideBytes * index;
    const u32 corners[3] = { 0, flip + 1, 2 - flip };
    for (INT i = 0; i < 3; i++) {
        const u32 vertex = desc.flags & NX_CF_16_BIT_INDICES ? reinterpret_cast<const u16*>(triangle)[corners[i]]
                                                             : reinterpret_cast<const u32*>(triangle)[corners[i]];
        vertices[i] = reinterpret_cast<const NxVec3*>(static_cast<const BYTE*>(desc.points) + desc.pointStrideBytes * vertex);
    }
}

// 825de300: a hull that is a box is simulated as one, that is much cheaper
static UBOOL AddBoxForConvex(NxActorDesc& actor, const NxConvexMesh& mesh)
{
    NxConvexMeshDesc desc;
    mesh.saveToDesc(desc);
    if (desc.numVertices != 8 || desc.numTriangles != 12)
        return 0;

    constexpr FLOAT SameDirection = 0.9999995f;
    constexpr FLOAT RightAngle = 0.001f;
    NxVec3 axes[3];
    FLOAT halfSizes[3] = {};
    INT trianglesAlong[3] = {};
    INT trianglesAgainst[3] = {};
    INT axisCount = 0;
    for (u32 i = 0; i < 12; i++) {
        const NxVec3* corners[3];
        GetTriangle(desc, i, corners);
        NxVec3 normal = (*corners[1] - *corners[0]).Cross(*corners[2] - *corners[0]);
        const FLOAT length = std::sqrt(normal.Dot(normal));
        if (length != 0.f)
            normal = normal * (1.f / length);
        const FLOAT distance = corners[0]->Dot(normal);

        INT axis = 0;
        for (; axis < axisCount; axis++) {
            const FLOAT cosine = axes[axis].Dot(normal);
            if (cosine > SameDirection) {
                trianglesAlong[axis]++;
                break;
            }
            if (cosine < -SameDirection) {
                // the first triangle of the other side gives the size
                if (!trianglesAgainst[axis])
                    halfSizes[axis] = std::fabs((distance + halfSizes[axis]) * 0.5f);
                trianglesAgainst[axis]++;
                break;
            }
        }
        if (axis < axisCount)
            continue;
        if (axisCount > 2)
            return 0;
        axes[axisCount++] = normal;
        trianglesAlong[axis]++;
        halfSizes[axis] = distance;
    }
    if (axisCount != 3)
        return 0;
    for (INT axis = 0; axis < 3; axis++)
        if (trianglesAlong[axis] != 2 || trianglesAgainst[axis] != 2)
            return 0;
    if (!(std::fabs(axes[0].Dot(axes[1])) <= RightAngle && std::fabs(axes[1].Dot(axes[2])) <= RightAngle && std::fabs(axes[0].Dot(axes[2])) <= RightAngle))
        return 0;
    if (axes[0].Cross(axes[1]).Dot(axes[2]) < 0.f)
        axes[2] = axes[2] * -1.f;

    NxVec3 center(0.f, 0.f, 0.f);
    for (u32 i = 0; i < 8; i++)
        center = center + *reinterpret_cast<const NxVec3*>(static_cast<const BYTE*>(desc.points) + desc.pointStrideBytes * i);
    NxBoxShapeDesc* const box = new NxBoxShapeDesc;
    box->dimensions = NxVec3(halfSizes[0], halfSizes[1], halfSizes[2]);
    for (INT axis = 0; axis < 3; axis++)
        box->localPose.M.SetColumn(axis, axes[axis]);
    box->localPose.t = center * 0.125f;
    actor.shapes.PushBack(box);
    return 1;
}

static NxMat34 GetElemPose(const FMatrix& elem, const FVector& scale)
{
    NxMat34 pose;
    for (INT axis = 0; axis < 3; axis++)
        pose.M.SetColumn(axis, U2NVector(MatrixRow(elem, axis)));
    pose.t = U2NVector(Multiply(MatrixRow(elem, 3), scale));
    return pose;
}

// 82573258: the round shapes and boxes are grown by the skin so that they rest where they are drawn. null without any shape
NxActorDesc* InstanceNovodexGeom(const FKAggregateGeom& geom, const FVector& scale3D, const FKCachedConvexData* cookedData)
{
    const FVector scale = scale3D * U2PScale;
    const UBOOL bIsUniform = IsUniform(scale);
    std::unique_ptr<NxActorDesc> actor = std::make_unique<NxActorDesc>();
    if (bIsUniform) {
        for (INT i = 0; i < geom.SphereElems.Num(); i++) {
            const FKSphereElem& elem = geom.SphereElems(i);
            NxSphereShapeDesc* const sphere = new NxSphereShapeDesc;
            sphere->radius = elem.Radius * scale.X + PhysSkinWidth;
            sphere->localPose = GetElemPose(elem.TM, scale);
            actor->shapes.PushBack(sphere);
        }
        for (INT i = 0; i < geom.BoxElems.Num(); i++) {
            const FKBoxElem& elem = geom.BoxElems(i);
            NxBoxShapeDesc* const box = new NxBoxShapeDesc;
            box->dimensions.x = elem.X * scale.X * 0.5f + PhysSkinWidth;
            box->dimensions.y = elem.Y * scale.X * 0.5f + PhysSkinWidth;
            box->dimensions.z = elem.Z * scale.X * 0.5f + PhysSkinWidth;
            box->localPose = GetElemPose(elem.TM, scale);
            actor->shapes.PushBack(box);
        }
        for (INT i = 0; i < geom.SphylElems.Num(); i++) {
            const FKSphylElem& elem = geom.SphylElems(i);
            NxCapsuleShapeDesc* const capsule = new NxCapsuleShapeDesc;
            capsule->radius = elem.Radius * scale.X + PhysSkinWidth;
            capsule->height = elem.Length * scale.X;
            capsule->localPose = GetElemPose(elem.TM, scale);
            // the engine has the length along z, the sdk along y
            capsule->localPose.M.SetColumn(0, U2NVector(MatrixRow(elem.TM, 0) * -1.f));
            capsule->localPose.M.SetColumn(1, U2NVector(MatrixRow(elem.TM, 2)));
            capsule->localPose.M.SetColumn(2, U2NVector(MatrixRow(elem.TM, 1)));
            actor->shapes.PushBack(capsule);
        }
    }

    FKCachedConvexData ownData;
    if (!cookedData) {
        MakeConvexCookedData(ownData, geom, scale3D);
        cookedData = &ownData;
    }
    for (INT i = 0; i < cookedData->CachedConvexElements.Num(); i++) {
        const FNxMemoryBuffer buffer(const_cast<TArray<BYTE>*>(&cookedData->CachedConvexElements(i).ConvexElementData));
        NxConvexMesh* const mesh = NxCreateConvexMeshQL(buffer);
        GNumPhysXConvexMeshes++;
        mesh->UseCount = 2;
        if (bIsUniform && AddBoxForConvex(*actor, *mesh)) {
            NxReleaseConvexMeshQL(*mesh);
            GNumPhysXConvexMeshes--;
            continue;
        }
        NxConvexShapeDesc* const convex = new NxConvexShapeDesc;
        convex->meshData = mesh;
        actor->shapes.PushBack(convex);
    }
    return actor->shapes.Size() ? actor.release() : nullptr;
}

// cooks a mesh into the end of an array. the pc has a second version behind the first, for the hardware
void CookTriangleMesh(NxTriangleMeshDesc& desc, TArray<BYTE>& cookedData)
{
    cookedData.Empty();
    FNxMemoryBuffer buffer(&cookedData);
    NxCookTriangleMesh(desc, buffer);
    if (NxGetCookingParams().targetPlatform == PLATFORM_PC) {
        desc.flags |= NX_MF_HARDWARE_MESH;
        NxCookTriangleMesh(desc, buffer);
    }
}

// 82574078: every triangle of a static mesh. a mirrored scale turns the triangles around
void MakeStaticMeshCookedData(TArray<BYTE>& cookedData, UStaticMesh* mesh, const FVector& scale)
{
    const FStaticMeshRenderData& lod = mesh->LODModels(0);
    const INT vertexCount = lod.NumVertices;
    TArray<NxVec3> points;
    points.AddZeroed(vertexCount);
    for (INT i = 0; i < vertexCount; i++)
        points(i) = U2NPosition(Multiply(lod.VertexBuffer.Vertices(i).Position, scale));

    NxTriangleMeshDesc desc;
    desc.numVertices = vertexCount;
    desc.numTriangles = lod.IndexBuffer.Indices.Num() / 3;
    desc.pointStrideBytes = sizeof(NxVec3);
    desc.triangleStrideBytes = 3 * sizeof(WORD);
    desc.points = points.GetData();
    desc.triangles = lod.IndexBuffer.Indices.GetData();
    desc.flags = NX_MF_16_BIT_INDICES;
    if (scale.X * scale.Y * scale.Z >= 0.f)
        desc.flags |= NX_MF_FLIPNORMALS;
    desc.convexEdgeThreshold = 0.001f;
    CookTriangleMesh(desc, cookedData);
}

// 82418970: brushes are never scaled
void UBrushComponent::BuildPhysBrushData()
{
    MakeConvexCookedData(reinterpret_cast<FKCachedConvexData&>(CachedPhysBrushData), BrushAggGeom, MakeVector(1.f, 1.f, 1.f));
    CachedPhysBrushDataVersion = CurrentCachedPhysDataVersion;
}
