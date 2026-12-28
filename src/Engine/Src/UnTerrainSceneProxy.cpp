// draws a piece of terrain, with more triangles where it is close.
#include "UnDecalRender.h"
#include "UnSceneRenderTargets.h"
#include "UnTerrainRender.h"
#include "UnRenderingThread.h"
#include "UnWorld.h"
#include "UnParticle.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

FLinearColor MakeLinearColor(const FColor& color); // 8238a2c0

constexpr FLOAT WORLD_MAX = 524288.f;
constexpr QWORD SHOW_TerrainFlag = QWORD(1) << 39, SHOW_TerrainPatches = QWORD(1) << 61, SHOW_DecalsFlag = QWORD(1) << 1;

// the material and the weights of a set of layers
struct FTerrainBatchInfo {
    FTerrainBatchInfo(UTerrainComponent* component, INT batchIndex); // 825aeaf8

    const FMaterialInstance* MaterialInstance; // 0x00
    UBOOL bIsTerrainMaterial = 0;              // 0x04, not the default one
    TArray<UTexture2D*> WeightMaps;            // 0x08
};
// the baked light of a component by the id of the light, vtable 82131eb8
struct FTerrainLightCache final : FLightCacheInterface {
    explicit FTerrainLightCache(UTerrainComponent* component); // 825aa3a8
    FLightInteraction GetInteraction(const FLightSceneInfo* light) const override; // 825aa558
    FLightMap* GetLightMap() const override { return const_cast<FLightMap*>(LightMap); }

    TMap<FGuid, FLightInteraction> Interactions; // 0x04
    const FLightMap* LightMap;                   // 0x18
};
struct FTerrainComponentInfo {
    explicit FTerrainComponentInfo(UTerrainComponent* component); // 825aec18
    ~FTerrainComponentInfo();                                     // 825aed90

    TArray<FTerrainBatchInfo*> Batches; // 0x00, the first has all layers
    FTerrainLightCache* LightCache;     // 0x0c
};

// vtable 82131dfc
struct FTerrainComponentSceneProxy final : FPrimitiveSceneProxy {
    explicit FTerrainComponentSceneProxy(UTerrainComponent* component); // 825aef68
    ~FTerrainComponentSceneProxy() override { delete ComponentInfo; }  // 825af1d0
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override; // 825af248
    void DrawDecalElements(FCommandContextRHI* context, FPrimitiveDrawInterface* opaquePDI, FPrimitiveDrawInterface* translucentPDI,
                           const FSceneView* view, BYTE depthPriorityGroup, UBOOL bTranslucentReceiverPass) override; // 825afd40
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override; // 825aa5f0
    void GetLightRelevance(const FLightSceneInfo* light, UBOOL& bDynamic, UBOOL& bRelevant, UBOOL& bLightMapped) override; // 825aa6a0
    DWORD GetMemoryFootprint() const override { return sizeof(*this) + Owners.ArrayMax * sizeof(const AActor*); } // 825aa750
    void UpdateData(FTerrainComponentInfo* info); // 825b0250

    AActor* Owner;                         // 0x28
    UTerrainComponent* Component;          // 0x2c
    FTerrainObject* TerrainObject;         // 0x30
    UBOOL bSelected;                       // 0x34
    FMatrix LocalToWorld;                  // 0x40
    FLOAT LocalToWorldDeterminant;         // 0x80
    FMatrix WorldToLocal;                  // 0x90
    FMatrix PreviousLocalToWorld;          // 0xd0
    FBoxSphereBounds Bounds;               // 0x110
    FColor LevelColor{255, 255, 255, 255};    // 0x12c
    FColor PropertyColor{255, 255, 255, 255}; // 0x130
    FLOAT MaxDrawDistance;                 // 0x134
    UBOOL bCastShadow;                     // 0x138
    FColoredMaterialInstance SelectedMaterial;   // 0x13c
    FColoredMaterialInstance DeselectedMaterial; // 0x154
    FTerrainComponentInfo* ComponentInfo = nullptr; // 0x16c
    INT CurrentTessellation = 0;           // 0x170
    TArray<FMeshElement> MeshElements;     // 0x174, of the last frame. decals are drawn with them.

private:
    INT DetermineTessellation(const FSceneView* view) const;
    void UpdatePatchLevels(const FSceneView* view);
    FMeshElement MakeElement(const FIndexBuffer* indices, DWORD triangles, const FVertexFactory* factory, INT vertices,
                             const FTerrainBatchInfo* batch, BYTE depthPriorityGroup) const;
};

// 825abd00: the default material until the terrain's own one has its shaders
static const FMaterialInstance* GetCachedMaterial(const ATerrain* terrain, const FTerrainMaterialMask& mask, UBOOL& bIsTerrainMaterial)
{
    for (INT i = 0; i < terrain->CachedMaterialCount; i++) {
        const FTerrainMaterial* material = terrain->CachedMaterials[i];
        if (!material || material->Mask.NumBits != mask.NumBits || material->Mask.BitMask != mask.BitMask)
            continue;
        if (!material->ShaderMap)
            break;
        bIsTerrainMaterial = 1;
        return material;
    }
    bIsTerrainMaterial = 0;
    return GEngine->DefaultMaterial->GetInstance(0);
}
// 825aeaf8
FTerrainBatchInfo::FTerrainBatchInfo(UTerrainComponent* component, INT batchIndex)
{
    const ATerrain* terrain = GetTerrain(component);
    const FTerrainMaterialMask& mask = GetBatchMaterials(component)(batchIndex == -1 ? component->FullBatch : batchIndex);
    MaterialInstance = GetCachedMaterial(terrain, mask, bIsTerrainMaterial);
    for (INT i = 0; i < mask.NumBits; i++)
        if ((mask.BitMask & QWORD(1) << i) && i / 4 < terrain->WeightedTextureMaps.Num())
            WeightMaps.AddUniqueItem(terrain->WeightedTextureMaps(i / 4));
}
// 825aa3a8
FTerrainLightCache::FTerrainLightCache(UTerrainComponent* component) : LightMap(component->LightMap)
{
    for (INT i = 0; i < component->IrrelevantLights.Num(); i++)
        Interactions.Set(component->IrrelevantLights(i), FLightInteraction{LIT_CachedIrrelevant});
    if (LightMap)
        for (INT i = 0; i < LightMap->LightGuids.Num(); i++)
            Interactions.Set(LightMap->LightGuids(i), FLightInteraction{LIT_CachedLightMap});
    for (INT i = 0; i < component->ShadowMaps.Num(); i++) {
        const UShadowMap2D* shadowMap = component->ShadowMaps(i);
        if (!shadowMap || !shadowMap->Texture)
            continue;
        FLightInteraction interaction{LIT_CachedShadowMap2D};
        interaction.ShadowTexture = shadowMap->Texture;
        interaction.ShadowCoordinateScale = shadowMap->CoordinateScale;
        interaction.ShadowCoordinateBias = shadowMap->CoordinateBias;
        Interactions.Set(shadowMap->LightGuid, interaction);
        auto* object = static_cast<FTerrainObject*>(component->TerrainObject);
        object->ShadowCoordinateBias = shadowMap->CoordinateBias;
        object->ShadowCoordinateScale = shadowMap->CoordinateScale;
    }
}
// 825aa558
FLightInteraction FTerrainLightCache::GetInteraction(const FLightSceneInfo* light) const
{
    if (const FLightInteraction* found = Interactions.Find(light->LightmapGuid))
        return *found;
    if (const FLightInteraction* found = Interactions.Find(light->LightGuid))
        return *found;
    return {LIT_Uncached};
}
// 825aec18
FTerrainComponentInfo::FTerrainComponentInfo(UTerrainComponent* component)
{
    const INT batches = GetBatchMaterials(component).Num();
    Batches.Empty(batches + 1);
    for (INT i = -1; i < batches; i++)
        Batches.AddItem(new FTerrainBatchInfo(component, i));
    LightCache = new FTerrainLightCache(component);
}
// 825aed90
FTerrainComponentInfo::~FTerrainComponentInfo()
{
    delete LightCache;
    for (INT i = 0; i < Batches.Num(); i++)
        delete Batches(i);
}

// 825a2100: the entry of the level that an object is in, to colour it by level
const ULevelStreaming* GetStreamingLevel(const UObject* level)
{
    const TArray<ULevelStreaming*>& levels = GWorld->GetWorldInfo()->StreamingLevels;
    for (INT i = 0; i < levels.Num(); i++)
        if (levels(i) && levels(i)->LoadedLevel == level)
            return levels(i);
    return nullptr;
}
// 825aef68
FTerrainComponentSceneProxy::FTerrainComponentSceneProxy(UTerrainComponent* component)
    : FPrimitiveSceneProxy(component), Owner(component->Owner), Component(component),
      TerrainObject(static_cast<FTerrainObject*>(component->TerrainObject)), bSelected(Owner && IsSelectedActor(Owner)),
      LocalToWorld(component->LocalToWorld), LocalToWorldDeterminant(component->LocalToWorldDeterminant),
      WorldToLocal(component->WorldToLocal), PreviousLocalToWorld(component->PreviousLocalToWorld), Bounds(component->Bounds),
      MaxDrawDistance(component->CullDistance > 0.f ? component->CullDistance : WORLD_MAX), bCastShadow(component->CastShadow),
      SelectedMaterial(GEngine->WireframeMaterial->GetInstance(0), GetSelectionColor({1.f, 1.f, 1.f, 1.f}, 1)),
      DeselectedMaterial(GEngine->WireframeMaterial->GetInstance(0), GetSelectionColor({1.f, 1.f, 1.f, 1.f}, 0))
{
    if (Owner)
        if (const ULevelStreaming* level = GetStreamingLevel(Owner->Outer))
            LevelColor = level->DrawColor;
    GEngine->GetPropertyColorationColor(component, PropertyColor);
}
// 825b0250
void FTerrainComponentSceneProxy::UpdateData(FTerrainComponentInfo* info)
{
    ReleaseRenderThreadResources();
    delete ComponentInfo;
    ComponentInfo = info;
    // a material of the terrain takes its weights from here
    for (INT i = 0; i < info->Batches.Num(); i++) {
        const FTerrainBatchInfo* batch = info->Batches(i);
        if (batch->MaterialInstance && batch->bIsTerrainMaterial == 1) {
            auto* material = const_cast<FTerrainMaterial*>(static_cast<const FTerrainMaterial*>(batch->MaterialInstance));
            material->WeightMaps = batch->WeightMaps;
        }
    }
    CreateRenderThreadResources();
}
// 825b0210, 825b0240
class FUpdateTerrainDataCommand final : public FRenderCommand {
public:
    FUpdateTerrainDataCommand(FTerrainComponentSceneProxy* proxy, FTerrainComponentInfo* info) : Proxy(proxy), Info(info) {}
    DWORD Execute() override
    {
        Proxy->UpdateData(Info);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("TerrainUpdateDataCommand"); }

private:
    FTerrainComponentSceneProxy* Proxy;
    FTerrainComponentInfo* Info;
};
// 825b0130
static void UpdateProxyData(FTerrainComponentSceneProxy* proxy, UTerrainComponent* component)
{
    auto* info = new FTerrainComponentInfo(component);
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FUpdateTerrainDataCommand>(proxy, info);
    else
        proxy->UpdateData(info);
}
// 825ae7b8
FPrimitiveSceneProxy* UTerrainComponent::CreateSceneProxy()
{
    if (!TerrainObject)
        return nullptr;
    auto* proxy = new FTerrainComponentSceneProxy(this);
    UpdateProxyData(proxy, this);
    return proxy;
}

// 825aa5f0
FPrimitiveViewRelevance FTerrainComponentSceneProxy::GetViewRelevance(const FSceneView* view)
{
    FPrimitiveViewRelevance relevance;
    const QWORD flags = view->Family->ShowFlags;
    if (IsShown(view) && (flags & SHOW_TerrainFlag)) {
        relevance.bDynamicRelevance = 1;
        relevance.SetDPG(GetDepthPriorityGroup(view), 1);
        relevance.bDecalRelevance = (flags & SHOW_DecalsFlag) && Decals.Num() > 0;
    }
    return relevance;
}
// 825aa6a0
void FTerrainComponentSceneProxy::GetLightRelevance(const FLightSceneInfo* light, UBOOL& bDynamic, UBOOL& bRelevant, UBOOL& bLightMapped)
{
    bDynamic = 1;
    bRelevant = 0;
    bLightMapped = 1;
    if (!ComponentInfo) {
        bRelevant = 1;
        bLightMapped = 0;
    } else if (ComponentInfo->LightCache) {
        const INT type = ComponentInfo->LightCache->GetInteraction(light).Type;
        if (type != LIT_CachedIrrelevant)
            bRelevant = 1;
        if (type != LIT_CachedLightMap && type != LIT_CachedIrrelevant)
            bLightMapped = 0;
        if (type != LIT_Uncached)
            bDynamic = 0;
    }
}

// 825aa760
static INT GetTessellationForDepth(FLOAT depth, INT least)
{
    if (depth < 4096.f)
        return 16;
    if (depth < 8192.f)
        return std::max<INT>(least, 8);
    if (depth < 16384.f)
        return std::max<INT>(least, 4);
    if (depth < 32768.f)
        return std::max<INT>(least, 2);
    return std::max<INT>(least, 1);
}
static UBOOL IsPerspective(const FSceneView* view) { return view->ProjectionMatrix.WPlane.W < 1.f; }

// what the nearest corner of the bounds needs
INT FTerrainComponentSceneProxy::DetermineTessellation(const FSceneView* view) const
{
    const ATerrain* terrain = GetTerrain(Component);
    INT level = terrain->MinTessellationLevel;
    if (terrain->MinTessellationLevel == terrain->MaxTesselationLevel || !IsPerspective(view))
        return level;
    const FMatrix& m = view->ViewMatrix;
    for (INT i = 0; i < 8; i++) {
        const FVector& e = Bounds.BoxExtent;
        const FLOAT x = Bounds.Origin.X + (i & 4 ? e.X : -e.X), y = Bounds.Origin.Y + (i & 2 ? e.Y : -e.Y);
        const FLOAT z = Bounds.Origin.Z + (i & 1 ? e.Z : -e.Z);
        const FLOAT depth = y * m.YPlane.Z + z * m.ZPlane.Z + x * m.XPlane.Z + m.WPlane.Z;
        const INT needed = GetTessellationForDepth(depth * TerrainObject->TessellationDistanceScale, terrain->MinTessellationLevel);
        level = std::max<INT>(std::min<INT>(needed, TerrainObject->MaxTessellation), level);
    }
    return level;
}
void FTerrainComponentSceneProxy::UpdatePatchLevels(const FSceneView* view)
{
    const ATerrain* terrain = GetTerrain(Component);
    const FMatrix localToView = LocalToWorld * view->ViewMatrix;
    const FTerrainObject& object = *TerrainObject;
    BYTE* level = object.TessellationLevels;
    for (INT y = -1; y <= object.SectionSizeY; y++) {
        for (INT x = -1; x <= object.SectionSizeX; x++, level++) {
            const INT patchX = object.SectionBaseX + x, patchY = object.SectionBaseY + y;
            *level = static_cast<BYTE>(object.MaxTessellation);
            if (patchX < 0 || patchY < 0 || patchX >= object.NumVerticesX || patchY >= object.NumVerticesY)
                continue;
            FLOAT depth = 0.f;
            if (IsPerspective(view)) {
                const INT heightX = std::min<INT>(patchX, terrain->NumVerticesX - 1), heightY = std::min<INT>(patchY, terrain->NumVerticesY - 1);
                const FLOAT height = (terrain->Heights(heightY * terrain->NumVerticesX + heightX) - 32768.f) * (1.f / 128.f);
                depth = (localToView.YPlane.Z * y + (height * localToView.ZPlane.Z + localToView.XPlane.Z * x) + localToView.WPlane.Z)
                      * object.TessellationDistanceScale;
            }
            *level = static_cast<BYTE>(std::min<INT>(GetTessellationForDepth(depth, terrain->MinTessellationLevel), object.MaxTessellation));
        }
    }
}
FMeshElement FTerrainComponentSceneProxy::MakeElement(const FIndexBuffer* indices, DWORD triangles, const FVertexFactory* factory,
                                                      INT vertices, const FTerrainBatchInfo* batch, BYTE depthPriorityGroup) const
{
    FMeshElement mesh;
    mesh.NumPrimitives = triangles;
    if (!triangles)
        return mesh;
    mesh.IndexBuffer = indices;
    mesh.VertexFactory = factory;
    mesh.MaterialInstance = batch->MaterialInstance ? batch->MaterialInstance : GEngine->DefaultMaterial->GetInstance(0);
    mesh.LightCacheInterface = ComponentInfo->LightCache;
    mesh.LocalToWorld = LocalToWorld;
    mesh.WorldToLocal = WorldToLocal;
    mesh.PreviousLocalToWorld = PreviousLocalToWorld;
    mesh.MaxVertexIndex = vertices - 1;
    mesh.ReverseCulling = LocalToWorldDeterminant < 0.f;
    mesh.CastShadow = bCastShadow;
    mesh.DepthPriorityGroup = depthPriorityGroup;
    return mesh;
}
// 825af248
void FTerrainComponentSceneProxy::DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup)
{
    if (GetDepthPriorityGroup(view) != depthPriorityGroup || !TerrainObject || !(view->Family->ShowFlags & SHOW_TerrainFlag))
        return;
    const auto draw = [&](const FMeshElement& mesh) {
        if (mesh.NumPrimitives)
            DrawRichMesh(pdi, mesh, {1.f, 1.f, 1.f, 1.f}, MakeLinearColor(LevelColor), MakeLinearColor(PropertyColor), 0, PrimitiveSceneInfo,
                         bSelected);
        MeshElements.AddItem(mesh);
    };

    CurrentTessellation = DetermineTessellation(view);
    if (CurrentTessellation < 2) {
        if (!TerrainObject->FullIndexBuffer) {
            TerrainObject->FullIndexBuffer = new FTerrainFullIndexBuffer(TerrainObject);
            TerrainObject->FullIndexBuffer->Init();
        }
        MeshElements.Empty(1);
        const FTerrainFullIndexBuffer* indices = TerrainObject->FullIndexBuffer;
        draw(MakeElement(indices, indices->NumTriangles, &TerrainObject->FullVertexFactory, TerrainObject->FullVertexBuffer->VertexCount,
                         ComponentInfo->Batches(0), depthPriorityGroup));
    } else {
        UpdatePatchLevels(view);
        TerrainObject->UpdateTessellation(CurrentTessellation, 1);
        const INT batches = GetBatchMaterials(Component).Num();
        MeshElements.Empty(batches);
        for (INT i = 0; i < batches; i++) {
            const FTerrainTessellationIndexBuffer* indices = TerrainObject->IndexBuffers(i);
            draw(MakeElement(indices, indices->NumTriangles, TerrainObject->VertexFactory, TerrainObject->VertexBuffer->VertexCount,
                             ComponentInfo->Batches(i + 1), depthPriorityGroup));
        }
    }
    if (view->Family->ShowFlags & SHOW_TerrainPatches) {
        const FBox box{Bounds.Origin - Bounds.BoxExtent, Bounds.Origin + Bounds.BoxExtent, 1};
        DrawWireBox(pdi, box, FColor{0, 255, 255, 255}, depthPriorityGroup);
    }
}

void FTerrainDecalVertexFactory::SetDecal(const FDecalState& state)
{
    DecalMatrix = state.Matrices[0];
    DecalLocation = state.HitLocation;
    DecalOffset = state.Offset;
}
#if defined(__vita__)
// port: the pixels a decal can change. its picture is clamped, so outside of the picture's square the shader changes nothing, but the
// gpu still pays for the whole terrain. the square is followed along its normal through the height of the terrain.
// false: nothing of it is on the screen. a rect of zeros: no limit is known
static bool GetDecalRect(const FDecalState& state, const FBoxSphereBounds& bounds, const FSceneView* view, INT (&rect)[4])
{
    static const bool whole = std::getenv("EDAY_WHOLE_TERRAIN_DECALS") != nullptr;
    std::fill(rect, rect + 4, 0);
    if (whole || state.Flags & DECAL_NoClip || state.Offset.X != 0.f || state.Offset.Y != 0.f)
        return true;
    const FMatrix& m = state.Matrices[0];
    const FLOAT alongX = std::sqrt(m.XPlane.X * m.XPlane.X + m.YPlane.X * m.YPlane.X + m.ZPlane.X * m.ZPlane.X);
    const FLOAT alongY = std::sqrt(m.XPlane.Y * m.XPlane.Y + m.YPlane.Y * m.YPlane.Y + m.ZPlane.Y * m.ZPlane.Y);
    if (!(alongX > 0.f) || !(alongY > 0.f))
        return true;
    const FVector side = state.HitTangent * std::max(state.Extent[1] * 0.5f, 0.5f / alongX);
    const FVector up = state.HitBinormal * std::max(state.Extent[2] * 0.5f, 0.5f / alongY);
    const FVector& n = state.HitNormal;
    const FLOAT middle = Dot(bounds.Origin - state.HitLocation, n);
    const FLOAT reach = std::abs(n.X) * bounds.BoxExtent.X + std::abs(n.Y) * bounds.BoxExtent.Y + std::abs(n.Z) * bounds.BoxExtent.Z;
    const FMatrix& p = view->ViewProjectionMatrix;
    FLOAT least[2] = {1.f, 1.f}, most[2] = {-1.f, -1.f};
    // the sides of the view that every corner is outside of, and whether a corner has no place on the screen (at or behind the eye)
    DWORD outside = 31;
    bool noPlace = false;
    for (INT i = 0; i < 8; i++) {
        const FVector corner = state.HitLocation + side * (i & 1 ? 1.f : -1.f) + up * (i & 2 ? 1.f : -1.f) + n * (middle + (i & 4 ? reach : -reach));
        const FLOAT w = corner.X * p.XPlane.W + corner.Y * p.YPlane.W + corner.Z * p.ZPlane.W + p.WPlane.W;
        const FVector place = TransformPoint(p, corner);
        outside &= (place.X > w ? 1 : 0) | (place.X < -w ? 2 : 0) | (place.Y > w ? 4 : 0) | (place.Y < -w ? 8 : 0) | (w <= 0.f ? 16 : 0);
        if (w < 1.f) {
            noPlace = true;
            continue;
        }
        const FLOAT at[2] = {place.X / w, place.Y / w};
        for (INT k = 0; k < 2; k++) {
            least[k] = std::min(least[k], at[k]);
            most[k] = std::max(most[k], at[k]);
        }
    }
    if (outside)
        return false;
    if (noPlace)
        return true;
    const FLOAT x = static_cast<FLOAT>(view->RenderTargetX), y = static_cast<FLOAT>(view->RenderTargetY);
    const FLOAT sizeX = static_cast<FLOAT>(view->SizeX), sizeY = static_cast<FLOAT>(view->SizeY);
    // two pixels more on each side, for the filter and the rounding
    rect[0] = static_cast<INT>(x + std::max((least[0] + 1.f) * 0.5f * sizeX - 2.f, 0.f));
    rect[1] = static_cast<INT>(y + std::max((1.f - most[1]) * 0.5f * sizeY - 2.f, 0.f));
    rect[2] = static_cast<INT>(x + std::min((most[0] + 1.f) * 0.5f * sizeX + 3.f, sizeX));
    rect[3] = static_cast<INT>(y + std::min((1.f - least[1]) * 0.5f * sizeY + 3.f, sizeY));
    return true;
}
#endif

// 825afd40: draws the whole terrain once more for each decal, the shader changes only what is inside
void FTerrainComponentSceneProxy::DrawDecalElements(FCommandContextRHI* context, FPrimitiveDrawInterface* opaquePDI,
                                                    FPrimitiveDrawInterface* translucentPDI, const FSceneView* view, BYTE depthPriorityGroup,
                                                    UBOOL bTranslucentReceiverPass)
{
    if (bTranslucentReceiverPass || GetDepthPriorityGroup(view) != depthPriorityGroup || !TerrainObject)
        return;
    const UBOOL bFull = CurrentTessellation < 2;
    FTerrainDecalVertexFactory* factory = bFull ? &TerrainObject->FullDecalVertexFactory : TerrainObject->DecalVertexFactory;
    const INT count = bFull ? 1 : GetBatchMaterials(Component).Num();
    for (INT i = 0; i < count; i++) {
        FMeshElement mesh = MeshElements(i);
        if (!mesh.NumPrimitives)
            continue;
        mesh.VertexFactory = factory;
        mesh.LightCacheInterface = nullptr;
        mesh.CastShadow = 0;
        for (INT k = 0; k < Decals.Num(); k++) {
            const FDecalState& state = Decals(k)->DecalState;
#if defined(__vita__)
            INT rect[4];
            if (!GetDecalRect(state, Bounds, view, rect))
                continue;
            RHISetScissorRect(context, rect[2] != 0, rect[0], rect[1], rect[2], rect[3]);
#endif
            mesh.MaterialInstance = state.DecalMaterial->GetInstance(0);
            factory->SetDecal(state);
            FPrimitiveDrawInterface* pdi = translucentPDI;
            if (!(state.Flags & 0x02)) {
                RHISetOpaqueBlendState(context);
                pdi = opaquePDI;
            }
            DrawRichMesh(pdi, mesh, {0.5f, 1.f, 0.5f, 1.f}, {1.f, 1.f, 1.f, 1.f}, {1.f, 1.f, 1.f, 1.f}, 1, PrimitiveSceneInfo, 0);
        }
    }
#if defined(__vita__)
    RHISetScissorRect(context, 0, 0, 0, 0, 0);
#endif
}
