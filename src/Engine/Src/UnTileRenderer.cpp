#include "UnTileRenderer.h"

#include "UnDrawingPolicy.h"
#include "UnMaterial.h"
#include "UnMatrix.h"
#include "UnSceneRenderTargets.h"
#include "UnShaderShadow.h"
#include "UnTerrainRender.h"
#include "UnVertexFactory.h"
#include "UnWorld.h"

// 82557500
static FDynamicMeshVertex MakeTileVertex(FLOAT x, FLOAT y, FLOAT u, FLOAT v)
{
    FDynamicMeshVertex vertex;
    vertex.Position = MakeVector(x, y, 0.f);
    vertex.TangentX = FPackedNormal(MakeVector(1.f, 0.f, 0.f));
    vertex.TangentY = FPackedNormal(MakeVector(0.f, 1.f, 0.f));
    vertex.TangentZ = FPackedNormal(MakeVector(0.f, 0.f, 1.f));
    vertex.U = u;
    vertex.V = v;
    return vertex;
}

namespace {

// the four corners of the screen after projection
class FTileVertexBuffer final : public FVertexBuffer {
public:
    // 82557590
    void InitRHI() override
    {
        const FDynamicMeshVertex corners[4] = {MakeTileVertex(-1.f, 1.f, 0.f, 0.f), MakeTileVertex(-1.f, -1.f, 0.f, 1.f), MakeTileVertex(1.f, -1.f, 1.f, 1.f),
                                               MakeTileVertex(1.f, 1.f, 1.f, 0.f)};
        const FBufferRHIRef buffer = RHICreateVertexBuffer(sizeof(corners));
        SetBufferRHI(VertexBufferRHI, buffer);
        std::memcpy(RHILockVertexBuffer(buffer, 0, sizeof(corners)), corners, sizeof(corners));
        RHIUnlockBuffer(buffer);
    }
};

struct FTileMesh {
    FTileVertexBuffer Vertices;   // 82bc1658
    FLocalVertexFactory Factory;  // 82bc1568
    FMeshElement Mesh;            // 82bfab20

    FTileMesh()
    {
        Vertices.Init();
        constexpr BYTE stride = sizeof(FDynamicMeshVertex);
        Factory.Data.Position = {&Vertices, offsetof(FDynamicMeshVertex, Position), stride, VET_Float3};
        Factory.Data.TangentBasis[0] = {&Vertices, offsetof(FDynamicMeshVertex, TangentX), stride, VET_PackedNormal};
        Factory.Data.TangentBasis[1] = {&Vertices, offsetof(FDynamicMeshVertex, TangentY), stride, VET_PackedNormal};
        Factory.Data.TangentBasis[2] = {&Vertices, offsetof(FDynamicMeshVertex, TangentZ), stride, VET_PackedNormal};
        Factory.Data.TextureCoordinates[0] = {&Vertices, offsetof(FDynamicMeshVertex, U), stride, VET_Float2};
        Factory.Data.NumTextureCoordinates = 1;
        Factory.UpdateRHI();
        Factory.Init();

        Mesh.VertexFactory = &Factory;
        Mesh.DynamicVertexStride = stride;
        Mesh.WorldToLocal = MatrixIdentity;
        Mesh.NumPrimitives = 2;
        Mesh.MaxVertexIndex = 3;
        Mesh.UseDynamicData = 1;
        Mesh.Type = PT_TriangleFan;
        Mesh.DepthPriorityGroup = SDPG_Foreground;
    }
};

FMeshElement& GetTileMesh()
{
    static FTileMesh* const tile = new FTileMesh; // the device may be gone when the statics are destroyed
    return tile->Mesh;
}

bool IsOpaque(const FMaterialInstance* material)
{
    const BYTE blendMode = material->GetMaterial()->GetBlendMode();
    return blendMode == BLEND_Opaque || blendMode == BLEND_Masked;
}

} // namespace

// 82557a48
static void DrawTileMesh(FCommandContextRHI* context, const FSceneView& view, const FMaterialInstance* material, UBOOL bIsHitTesting, INT hitProxyId)
{
    FMeshElement& mesh = GetTileMesh();
    RHISetDepthState(context, TStaticDepthState<0, CF_Always>::GetRHI());
    RHISetRasterizerState(context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
    mesh.LocalToWorld = MatrixIdentity;
    if (!IsOpaque(material)) {
        DrawDynamicTranslucent(context, view, mesh, 0, 0);
        return;
    }
    RHISetOpaqueBlendState(context);
    if (bIsHitTesting)
        DrawDynamicHitProxy(context, view, mesh, hitProxyId);
    else if (!mesh.MaterialInstance || IsOpaque(mesh.MaterialInstance))
        DrawDynamicEmissive(context, view, mesh, 0, nullptr);
}

void FTileRenderer::DrawTile(FCommandContextRHI* context, const FSceneView& view, const FMaterialInstance* material, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY,
                             FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV, UBOOL bIsHitTesting, INT hitProxyId)
{
    if (bIsHitTesting)
        material = GEngine->DefaultMaterial->GetInstance(0);
    const FDynamicMeshVertex corners[4] = {MakeTileVertex(x, y, u, v), MakeTileVertex(x, y + sizeY, u, v + sizeV),
                                           MakeTileVertex(x + sizeX, y + sizeY, u + sizeU, v + sizeV), MakeTileVertex(x + sizeX, y, u + sizeU, v)};
    FMeshElement& mesh = GetTileMesh();
    mesh.UseDynamicData = 1;
    mesh.DynamicVertexData = corners;
    mesh.MaterialInstance = material;
    DrawTileMesh(context, view, material, bIsHitTesting, hitProxyId);
}

void FTileRenderer::DrawTile(FCommandContextRHI* context, FSceneView& view, const FMaterialInstance* material)
{
    FMeshElement& mesh = GetTileMesh();
    mesh.UseDynamicData = 0;
    mesh.MaterialInstance = material;
    // the corners are already where they belong on the screen
    const FMatrix viewProjection = view.ViewProjectionMatrix;
    view.ViewProjectionMatrix = MatrixIdentity;
    DrawTileMesh(context, view, material, 0, -1);
    view.ViewProjectionMatrix = viewProjection;
}
