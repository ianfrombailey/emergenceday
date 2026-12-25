// decals on static meshes.
#include "UnDecalRender.h"
#include "UnNavigation.h"
#include "UnRHI.h"

#include <cstring>

namespace {

// finds the leaves of the collision tree that a set of planes can touch
struct FkDOPPlanesQuery {
    const TArray<FkDOPNode>& Nodes;
    TArray<FPlane> Planes;    // 0x10, in the space of the mesh
    TArray<INT>& Leaves;      // 0x1c
    INT NumTriangles = 0;     // 0x20

    // 825982d8
    FkDOPPlanesQuery(const UStaticMeshComponent& component, const TArray<FPlane>& worldPlanes, TArray<INT>& leaves)
        : Nodes(component.StaticMesh->CollisionNodes), Leaves(leaves)
    {
        const FMatrix adjoint = TransposeAdjoint(component.WorldToLocal);
        for (INT i = 0; i < worldPlanes.Num(); i++)
            Planes.AddItem(TransformPlane(worldPlanes(i), component.WorldToLocal, component.LocalToWorldDeterminant, adjoint));
    }

    // 82598788
    UBOOL Touches(const FkDOPNode& node) const
    {
        const FVector low = MakeVector(node.Min[0], node.Min[1], node.Min[2]);
        const FVector half = (MakeVector(node.Max[0], node.Max[1], node.Max[2]) - low) * 0.5f;
        const FVector center = low + half;
        for (INT i = 0; i < Planes.Num(); i++) {
            const FPlane& p = Planes(i);
            if (std::fabs(p.Z * half.Z) + std::fabs(p.X * half.X) + std::fabs(p.Y * half.Y) < Dot(p, center) - p.W)
                return 0;
        }
        return 1;
    }

    void AddLeaf(INT node)
    {
        Leaves.AddItem(node);
        NumTriangles += Nodes(node).Data[1];
    }

    // 82598640
    UBOOL CheckNode(const FkDOPNode& node)
    {
        if (!Touches(node))
            return 0;
        for (INT i = 1; i < 3; i++) {
            const INT child = node.Data[i];
            if (child < 0 || child >= Nodes.Num())
                continue;
            if (Nodes(child).Data[0])
                AddLeaf(child);
            else
                CheckNode(Nodes(child));
        }
        return 1;
    }

    void Run()
    {
        if (Nodes.Num() > 1)
            CheckNode(Nodes(0));
        else if (Nodes.Num() == 1 && Touches(Nodes(0)))
            AddLeaf(0);
    }
};

FVector UnpackTangent(DWORD packed)
{
    constexpr FLOAT Scale = 1.f / 127.5f;
    return SafeNormal(MakeVector((packed & 0xff) * Scale - 1.f, (packed >> 8 & 0xff) * Scale - 1.f, (packed >> 16 & 0xff) * Scale - 1.f));
}

FPackedNormal PackedFromWord(DWORD packed)
{
    FPackedNormal normal;
    normal.X = BYTE(packed);
    normal.Y = BYTE(packed >> 8);
    normal.Z = BYTE(packed >> 16);
    normal.W = BYTE(packed >> 24);
    return normal;
}

} // namespace

void FDecalVertexBuffer::InitRHI()
{
    const DWORD size = Owner->Vertices.Num() * sizeof(FDecalVertex);
    if (!size)
        return;
    const FBufferRHIRef buffer = RHICreateVertexBuffer(size);
    SetBufferRHI(VertexBufferRHI, buffer.Reference);
    std::memcpy(RHILockVertexBuffer(buffer.Reference, 0, size), Owner->Vertices.GetData(), size);
    RHIUnlockBuffer(buffer.Reference);
}

void FDecalPoly::Reset()
{
    Vertices.Empty();
    Indices.Empty();
}

UBOOL FDecalPoly::CalcNormal()
{
    Normal = Cross(Vertices(1) - Vertices(0), Vertices(2) - Vertices(0));
    if (SizeSquared(Normal) < 1e-4f)
        return 1;
    Normal = NormalizeOrKeep(Normal);
    return 0;
}

FDecalPoly::ESide FDecalPoly::SplitWithPlane(const FPlane& plane, FDecalPoly* front, FDecalPoly* back) const
{
    constexpr FLOAT Slack = 0.25f;
    const INT count = Vertices.Num();
    TArray<UBOOL> isBehind;
    UBOOL bFront = 0, bBack = 0;
    for (INT i = 0; i < count; i++) {
        const FLOAT distance = Dot(Vertices(i), plane) - plane.W;
        isBehind.AddItem(distance < 0.f);
        if (distance < -Slack)
            bBack = 1;
        else if (distance > Slack)
            bFront = 1;
    }
    if (!bFront)
        return bBack ? SP_Back : SP_Coplanar;
    if (!bBack)
        return SP_Front;
    if (!front)
        return SP_Split;

    FDecalPoly* const sides[2] = { front, back };
    for (INT i = 0; i < count; i++) {
        const INT previous = i ? i - 1 : count - 1;
        const FVector vertex = Vertices(i);
        if (isBehind(i) != isBehind(previous)) {
            const FVector from = Vertices(previous);
            const FVector edge = vertex - from;
            const FVector cut = from + edge * ((plane.W - Dot(from, plane)) / Dot(plane, edge));
            for (FDecalPoly* side : sides) {
                side->Vertices.AddItem(cut);
                side->Indices.AddItem(Indices(i));
            }
        }
        FDecalPoly* const side = sides[isBehind(i)];
        side->Vertices.AddItem(vertex);
        side->Indices.AddItem(Indices(i));
    }
    front->Normal = Normal;
    back->Normal = Normal;
    return SP_Split;
}

INT FDecalPoly::Clip(const FVector& normal, const FVector& base)
{
    FPlane plane;
    static_cast<FVector&>(plane) = normal;
    plane.W = Dot(normal, base);
    FDecalPoly front, back;
    const ESide side = SplitWithPlane(plane, &front, &back);
    if (side == SP_Back)
        return 0;
    if (side == SP_Split)
        *this = front;
    return Vertices.Num();
}

UBOOL FDecalPoly::ClipAgainstPlanes(const TArray<FPlane>& planes)
{
    for (INT i = 0; i < planes.Num(); i++) {
        const FVector normal = planes(i);
        if (!Clip(-normal, normal * planes(i).W))
            return 0;
    }
    return 1;
}

UBOOL FDecalPoly::TouchesPlanes(const TArray<FPlane>& planes) const
{
    for (INT i = 0; i < planes.Num(); i++) {
        FPlane plane;
        static_cast<FVector&>(plane) = -static_cast<const FVector&>(planes(i));
        plane.W = -planes(i).W;
        if (SplitWithPlane(plane, nullptr, nullptr) == SP_Back)
            return 0;
    }
    return 1;
}

FDecalLocalSpace::FDecalLocalSpace(const FDecalState& decal, const FMatrix& worldToLocal) : Decal(decal)
{
    const FMatrix adjoint = TransposeAdjoint(worldToLocal);
    const FLOAT determinant = MatrixDeterminant(worldToLocal);
    for (INT i = 0; i < decal.Planes.Num(); i++)
        Planes.AddItem(TransformPlane(decal.Planes(i), worldToLocal, determinant, adjoint));
    LookVector = SafeNormal(TransformNormal(worldToLocal, decal.OrientationVector));
    HitLocation = TransformPoint(worldToLocal, decal.HitLocation);
    HitTangent = SafeNormal(TransformNormal(worldToLocal, decal.HitTangent));
    HitBinormal = SafeNormal(TransformNormal(worldToLocal, decal.HitBinormal));
}

// 82595268: null when no triangle of the first level of detail is under the decal
FDecalRenderData* UStaticMeshComponent::GenerateDecalRenderData(FDecalState* decal) const
{
    if (!(decal->Flags & DECAL_ProjectOnStaticMeshes))
        return nullptr;
    TArray<INT> leaves;
    FkDOPPlanesQuery query(*this, decal->Planes, leaves);
    query.Run();
    if (!leaves.Num())
        return nullptr;

    const FDecalLocalSpace local(*decal, WorldToLocal);
    const FStaticMeshVertexArray& meshVertices = StaticMesh->LODModels(0).VertexBuffer.Vertices;
    FDecalRenderData* data = nullptr;
    FDecalPoly poly;
    for (INT leaf = 0; leaf < leaves.Num(); leaf++) {
        const FkDOPNode& node = StaticMesh->CollisionNodes(leaves(leaf));
        for (INT t = node.Data[2]; t < node.Data[2] + node.Data[1]; t++) {
            const FkDOPCollisionTriangle& triangle = StaticMesh->CollisionTriangles(t);
            poly.Reset();
            for (INT corner : { triangle.V1, triangle.V2, triangle.V3 }) {
                poly.Vertices.AddItem(meshVertices(corner).Position);
                poly.Indices.AddItem(corner);
            }
            if (poly.CalcNormal())
                continue;
            if (!FacesDecal(*decal, Dot(local.LookVector, poly.Normal)) || !poly.Cut(*decal, local.Planes))
                continue;

            if (!data)
                data = new FDecalRenderData;
            const INT first = data->Vertices.Num();
            for (INT i = 0; i < poly.Vertices.Num(); i++) {
                const DWORD* const sourceTangents = meshVertices.Tangents(poly.Indices(i));
                const FVector tangentX = UnpackTangent(sourceTangents[0]);
                const FVector tangentY = UnpackTangent(sourceTangents[1]);
                const FVector normal = UnpackTangent(sourceTangents[2]);
                // the axes of the decal, laid onto the surface
                const FVector binormal = SafeNormal(local.HitBinormal - normal * Dot(normal, local.HitBinormal));
                const FVector tangent = SafeNormal(Cross(binormal, normal));

                FDecalVertex vertex;
                vertex.Position = poly.Vertices(i);
                vertex.TangentX = PackedFromWord(sourceTangents[0]);
                vertex.TangentY = PackedFromWord(sourceTangents[1]);
                vertex.TangentZ = PackedFromWord(sourceTangents[2]);
                vertex.UV = DecalUV(*decal, TransformPoint(LocalToWorld, vertex.Position));
                vertex.NormalTransform[0] = FVector2D{ Dot(tangent, tangentX), Dot(tangent, tangentY) };
                vertex.NormalTransform[1] = FVector2D{ Dot(binormal, tangentX), Dot(binormal, tangentY) };
                data->Vertices.AddItem(vertex);
            }
            for (INT i = 2; i < poly.Vertices.Num(); i++) {
                data->IndexBuffer.Indices.AddItem(WORD(first));
                data->IndexBuffer.Indices.AddItem(WORD(first + i - 1));
                data->IndexBuffer.Indices.AddItem(WORD(first + i));
            }
        }
    }
    if (data)
        data->NumTriangles = data->IndexBuffer.Indices.Num() / 3;
    return data;
}
