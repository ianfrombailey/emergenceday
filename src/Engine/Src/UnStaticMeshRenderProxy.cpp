// what the renderer draws of a static mesh component: its levels of detail, decals, collision shapes and shadow volumes.
#include <cstdlib>
#include "UnDecalRender.h"
#include "UnHitProxies.h"
#include "UnMatrix.h"
#include "UnModel.h"
#include "UnParticle.h"
#include "UnParticleRender.h"
#include "UnShadowVolume.h"
#include "UnSkeletalMesh.h"
#include "UnStaticMeshRender.h"
#include "UnTerrainRender.h"
#include "UnVertexFactory.h"
#include "UnWorld.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

FLOAT GetDetailBias(); // UnSceneRenderTargets.cpp

namespace {
constexpr QWORD SHOW_LevelColoration = QWORD(1) << 10, SHOW_PropertyColoration = QWORD(1) << 19;
constexpr QWORD SHOW_CollisionNonZeroExtent = QWORD(1) << 16, SHOW_CollisionZeroExtent = QWORD(1) << 17, SHOW_CollisionRigidBody = QWORD(1) << 18;
constexpr QWORD SHOW_CollisionViews = SHOW_CollisionNonZeroExtent | SHOW_CollisionZeroExtent | SHOW_CollisionRigidBody;
constexpr QWORD SHOW_CollisionShapes = QWORD(1) << 34, SHOW_Selection = QWORD(1) << 36, SHOW_StaticMeshes = QWORD(1) << 38;
constexpr QWORD SHOW_LitModes = SHOW_Lit | SHOW_Lighting;
constexpr QWORD SHOW_SpecialModes = (QWORD(1) << 59) | (QWORD(1) << 47) | 0x84c80;
constexpr FLOAT HalfWorldMax = 524288.f;

UBOOL IsDynamicView(QWORD flags) { return (flags & SHOW_LitModes) != SHOW_LitModes || (flags & SHOW_SpecialModes); }

// vtable 821305ac
struct FStaticMeshSceneProxy final : FPrimitiveSceneProxy {
    explicit FStaticMeshSceneProxy(const UStaticMeshComponent* component); // 82596020
    ~FStaticMeshSceneProxy() override                                      // 825981d8
    {
        for (INT i = 0; i < LODs.Num(); i++)
            delete LODs(i);
    }
    void DrawStaticElements(FStaticPrimitiveDrawInterface* pdi) override;  // 825965c0
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override; // 82596b78
    void DrawDecalElements(FCommandContextRHI* context, FPrimitiveDrawInterface* opaquePDI, FPrimitiveDrawInterface* translucentPDI,
                           const FSceneView* view, BYTE depthPriorityGroup, UBOOL bTranslucentReceiverPass) override; // 82596868
    void DrawShadowVolumes(FShadowVolumeDrawInterface* svdi, const FSceneView* view, const FLightSceneInfo* light,
                           BYTE depthPriorityGroup) override;                 // 82597548
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override; // 82597b60
#if defined(__vita__)
    UBOOL GetOccluder(const FMeshElement& mesh, FOccluderTriangles& triangles) const override
    {
        for (INT lod = 0; lod < StaticMesh->LODModels.Num(); lod++) {
            auto& model = const_cast<FStaticMeshRenderData&>(StaticMesh->LODModels(lod));
            if (&model.IndexBuffer != mesh.IndexBuffer)
                continue;
            FStaticMeshVertexArray& vertices = model.VertexBuffer.Vertices;
            const TArray<WORD>& indices = model.IndexBuffer.Indices;
            if (!vertices.Num() || !indices.Num())
                return 0;
            triangles = {vertices.GetData(), vertices.GetStride(), vertices.Num(), &indices(0), indices.Num(), 0};
            return 1;
        }
        return 0;
    }
#endif
    void GetLightRelevance(const FLightSceneInfo* light, UBOOL& bDynamic, UBOOL& bRelevant, UBOOL& bLightMapped) override; // 82597c98
    void OnDetachLight(const FLightSceneInfo* light) override { ShadowVolumeCache.Remove(light); }                         // 82597540
    DWORD GetMemoryStatType() const override { return 0x3f0; } // 82597d68
    DWORD GetMemoryFootprint() const override // 82597d70
    {
        return sizeof(*this) + LODs.ArrayMax * sizeof(FLODInfo) + Owners.ArrayMax * sizeof(const AActor*);
    }

private:
    // the materials and the baked light of a level of detail, vtable 821305e0
    struct FLODInfo final : FLightCacheInterface {
        struct FElement {
            UMaterialInstance* Material;
            DWORD LightingType; // the console never sets it
        };

        FLODInfo(const UStaticMeshComponent* component, INT lod);                     // 82597d98
        FLightInteraction GetInteraction(const FLightSceneInfo* light) const override; // 825980c8
        FLightMap* GetLightMap() const override { return LightMap; }

        TArray<FElement> Elements;                   // 0x04
        TMap<FGuid, FLightInteraction> Interactions; // 0x10
        FLightMap* LightMap = nullptr;               // 0x24
    };

    INT GetLOD(FLOAT distance) const; // 82598160
    INT GetLOD(const FSceneView* view) const;
    UBOOL SetMeshElement(INT lod, INT element, BYTE depthPriorityGroup, FMeshElement& mesh) const; // 82596460
    void SetTransform(FMeshElement& mesh) const;
    UBOOL IsShownAsCollision(QWORD flags) const;
    UBOOL UsesSimpleCollision(QWORD flags) const;
    void DrawWireframe(FPrimitiveDrawInterface* pdi, INT lod, BYTE depthPriorityGroup, const FLinearColor& color) const;
    void DrawCollisionShapes(FPrimitiveDrawInterface* pdi, QWORD flags, UBOOL bCollisionView) const;
    void DrawBounds(FPrimitiveDrawInterface* pdi) const;
    void BuildShadowVolume(const FStaticMeshRenderData& mesh, const FPlane& light, TArray<WORD>& indices) const;

    const AActor* Owner;                     // 0x28
    const UStaticMesh* StaticMesh;           // 0x2c
    TArray<FLODInfo*> LODs;                  // 0x30, owned
    INT ShadowVolumeLOD = -1;                // 0x3c, the level the volumes of the cache were made from
    INT ForcedLOD;                           // 0x40, from 1 on
    FMatrix LocalToWorld;                    // 0x50
    FLOAT LocalToWorldDeterminant;           // 0x90
    FMatrix WorldToLocal;                    // 0xa0
    FMatrix PreviousLocalToWorld;            // 0xe0
    FVector TotalScale;                      // 0x120
    FBoxSphereBounds Bounds;                 // 0x12c
    FColor LevelColor{255, 255, 255, 255};    // 0x148
    FColor PropertyColor{255, 255, 255, 255}; // 0x14c
    // 0x150, in this order from the top bit
    BITFIELD bCastShadow : 1;
    BITFIELD bSelected : 1;
    BITFIELD bCollides : 1;
    BITFIELD bBlocksZeroExtent : 1;
    BITFIELD bBlocksNonZeroExtent : 1;
    BITFIELD bBlocksRigidBody : 1;
    BITFIELD bTranslucent : 1;
    BITFIELD bDistortion : 1;
    BITFIELD bUsesSceneColor : 1;
    BITFIELD bHasLightMap : 1;
    FLinearColor WireframeColor;          // 0x154
    FShadowVolumeCache ShadowVolumeCache; // 0x164
};

FStaticMeshSceneProxy::FLODInfo::FLODInfo(const UStaticMeshComponent* component, INT lod)
{
    const INT numElements = component->StaticMesh->LODModels(lod).Elements.Num();
    Elements.Empty(numElements);
    for (INT i = 0; i < numElements; i++) {
        UMaterialInstance* const material = component->GetMaterial(i, lod);
        Elements.AddItem(FElement{material ? material : GEngine->DefaultMaterial, 0});
    }
    for (INT i = 0; i < component->IrrelevantLights.Num(); i++)
        Interactions.Set(component->IrrelevantLights(i), FLightInteraction{LIT_CachedIrrelevant});
    if (lod >= component->LODData.Num())
        return;

    const FStaticMeshComponentLODInfo& data = component->LODData(lod);
    LightMap = data.LightMap;
    if (LightMap)
        for (INT i = 0; i < LightMap->LightGuids.Num(); i++)
            Interactions.Set(LightMap->LightGuids(i), FLightInteraction{LIT_CachedLightMap});
    for (INT i = 0; i < data.ShadowVertexBuffers.Num(); i++)
        if (const auto* shadowMap = static_cast<const UShadowMap1D*>(data.ShadowVertexBuffers(i)))
            Interactions.Set(shadowMap->LightGuid, FLightInteraction{LIT_CachedShadowMap1D, nullptr, shadowMap});
    for (INT i = 0; i < data.ShadowMaps.Num(); i++) {
        const UShadowMap2D* const shadowMap = data.ShadowMaps(i);
        if (shadowMap && shadowMap->Texture)
            Interactions.Set(shadowMap->LightGuid, FLightInteraction{LIT_CachedShadowMap2D, shadowMap->Texture, nullptr,
                                                                     shadowMap->CoordinateScale, shadowMap->CoordinateBias});
    }
}
FLightInteraction FStaticMeshSceneProxy::FLODInfo::GetInteraction(const FLightSceneInfo* light) const
{
    const FLightInteraction* interaction = Interactions.Find(light->LightmapGuid);
    if (!interaction)
        interaction = Interactions.Find(light->LightGuid);
    return interaction ? *interaction : FLightInteraction{};
}

FStaticMeshSceneProxy::FStaticMeshSceneProxy(const UStaticMeshComponent* component)
    : FPrimitiveSceneProxy(component), Owner(component->Owner), StaticMesh(component->StaticMesh), ForcedLOD(component->ForcedLodModel),
      LocalToWorld(component->LocalToWorld), LocalToWorldDeterminant(component->LocalToWorldDeterminant), WorldToLocal(component->WorldToLocal),
      PreviousLocalToWorld(component->PreviousLocalToWorld), TotalScale(component->Scale3D * component->Scale), Bounds(component->Bounds),
      bCastShadow(component->CastShadow), bSelected(Owner && IsSelectedActor(Owner)),
      bCollides(component->CollideActors && (!Owner || Owner->bCollideActors)), bBlocksZeroExtent(component->BlockZeroExtent),
      bBlocksNonZeroExtent(component->BlockNonZeroExtent), bBlocksRigidBody(component->BlockRigidBody),
      bTranslucent(component->HasUnlitTranslucency()), bDistortion(component->HasUnlitDistortion()),
      bUsesSceneColor(bTranslucent && component->UsesSceneColor()), bHasLightMap(0), WireframeColor(MakeLinearColor(component->WireframeColor))
{
    if (Owner) {
        TotalScale.X *= Owner->DrawScale3D.X * Owner->DrawScale;
        TotalScale.Y *= Owner->DrawScale3D.Y * Owner->DrawScale;
        TotalScale.Z *= Owner->DrawScale3D.Z * Owner->DrawScale;
    }
    for (INT lod = 0; lod < StaticMesh->LODModels.Num(); lod++) {
        auto* const info = new FLODInfo(component, lod);
        LODs.AddItem(info);
        if (info->GetLightMap())
            bHasLightMap = 1;
    }
}

INT FStaticMeshSceneProxy::GetLOD(FLOAT distance) const
{
    if (ForcedLOD > 0)
        return ForcedLOD - 1;
    const INT numLODs = StaticMesh->LODModels.Num();
    const INT lod = static_cast<INT>(static_cast<FLOAT>(numLODs) / (StaticMesh->LODMaxRange * StaticMesh->LODDistanceRatio) * distance * GetDetailBias());
    return lod < 0 ? 0 : std::min(lod, numLODs - 1);
}
INT FStaticMeshSceneProxy::GetLOD(const FSceneView* view) const
{
    const FVector way = view->ViewOrigin - Bounds.Origin;
    return GetLOD(std::sqrt(Dot(way, way)));
}

void FStaticMeshSceneProxy::SetTransform(FMeshElement& mesh) const
{
    mesh.LocalToWorld = LocalToWorld;
    mesh.WorldToLocal = WorldToLocal;
    mesh.PreviousLocalToWorld = PreviousLocalToWorld;
    mesh.ReverseCulling = LocalToWorldDeterminant < 0.f;
}
// 0 when there is nothing to draw
UBOOL FStaticMeshSceneProxy::SetMeshElement(INT lod, INT index, BYTE depthPriorityGroup, FMeshElement& mesh) const
{
    const FStaticMeshRenderData& model = StaticMesh->LODModels(lod);
    const FStaticMeshElement& element = model.Elements(index);
    if (!element.NumTriangles)
        return 0;
    mesh.IndexBuffer = &model.IndexBuffer;
    mesh.VertexFactory = &model.VertexFactory;
    mesh.MaterialInstance = LODs(lod)->Elements(index).Material->GetInstance(bSelected);
    mesh.LightCacheInterface = LODs(lod);
    SetTransform(mesh);
    mesh.FirstIndex = element.FirstIndex;
    mesh.NumPrimitives = element.NumTriangles;
    mesh.MinVertexIndex = element.MinVertexIndex;
    mesh.MaxVertexIndex = element.MaxVertexIndex;
    mesh.CastShadow = bCastShadow;
    mesh.DepthPriorityGroup = depthPriorityGroup;
    return 1;
}

// each level of detail has its range of distances, a forced one is drawn at all of them
void FStaticMeshSceneProxy::DrawStaticElements(FStaticPrimitiveDrawInterface* pdi)
{
    if (bUseViewOwnerDepthPriorityGroup)
        return;
    pdi->SetHitProxy(new HActor(const_cast<AActor*>(Owner), 0));
    const INT numLODs = StaticMesh->LODModels.Num();
    // past so many of its radii an element is drawn from its thinned triangles, the coarser the farther, when it has them
    const auto draw = [&](INT lod, FLOAT least, FLOAT most) {
        for (INT i = 0; i < StaticMesh->LODModels(lod).Elements.Num(); i++) {
            FMeshElement mesh;
            if (!SetMeshElement(lod, i, DepthPriorityGroup, mesh))
                continue;
            FLOAT from = least;
            for (INT level = 0; level < ThinLevelCount && from < most; level++) {
                const FThinLevel* const thin = FindThinLevel(&StaticMesh->LODModels(lod).Elements(i), level);
                // (EDAY_THIN_NEAR=n: every level from 1/n of its distance)
                static const FLOAT nearer = std::getenv("EDAY_THIN_NEAR") ? std::max(static_cast<FLOAT>(std::atof(std::getenv("EDAY_THIN_NEAR"))), 0.25f) : 1.f;
                const FLOAT thinFrom = Bounds.SphereRadius * ThinLevelFrom[level] / (GetDetailBias() * nearer);
                if (!thin || thinFrom >= most)
                    continue;
#if defined(__vita__)
                // (a flat level is passed over: what is drawn before it goes on, as a part of its own that the bake does not know)
                if (thin->bFlat && mesh.bPastBake)
                    continue;
#endif
                // (what is drawn up to this level's distance: the mesh's own, or the level before)
                if (thinFrom > from) {
                    pdi->DrawMesh(mesh, from, thinFrom);
                    from = thinFrom;
                }
#if defined(__vita__)
                mesh.bPastBake = thin->bFlat;
                if (thin->bFlat)
                    continue;
#endif
                mesh.FirstIndex = thin->FirstIndex;
                mesh.NumPrimitives = thin->NumTriangles;
            }
            if (from < most)
                pdi->DrawMesh(mesh, from, most);
        }
    };
    if (ForcedLOD > 0) {
        draw(ForcedLOD - 1, 0.f, HalfWorldMax);
        return;
    }
    const auto start = [&](INT lod) {
        return static_cast<FLOAT>(lod) * StaticMesh->LODDistanceRatio * StaticMesh->LODMaxRange / static_cast<FLOAT>(numLODs) / GetDetailBias();
    };
    for (INT lod = 0; lod < numLODs; lod++)
        draw(lod, start(lod), lod + 1 == numLODs ? HalfWorldMax : start(lod + 1));
}

// whether the mesh blocks what the view asks for
UBOOL FStaticMeshSceneProxy::IsShownAsCollision(QWORD flags) const
{
    return ((flags & SHOW_CollisionNonZeroExtent) && bBlocksNonZeroExtent && bCollides)
        || ((flags & SHOW_CollisionZeroExtent) && bBlocksZeroExtent && bCollides) || ((flags & SHOW_CollisionRigidBody) && bBlocksRigidBody);
}
UBOOL FStaticMeshSceneProxy::UsesSimpleCollision(QWORD flags) const
{
    return (StaticMesh->UseSimpleBoxCollision && (flags & SHOW_CollisionNonZeroExtent))
        || (StaticMesh->UseSimpleLineCollision && (flags & SHOW_CollisionZeroExtent))
        || (StaticMesh->UseSimpleRigidBodyCollision && (flags & SHOW_CollisionRigidBody));
}

// the edges of the mesh, or its triangles as lines when the edges were not built
void FStaticMeshSceneProxy::DrawWireframe(FPrimitiveDrawInterface* pdi, INT lod, BYTE depthPriorityGroup, const FLinearColor& color) const
{
    const FColoredMaterialInstance colored(GEngine->WireframeMaterial->GetInstance(0), color);
    const FStaticMeshRenderData& model = StaticMesh->LODModels(lod);
    FMeshElement mesh;
    mesh.VertexFactory = &model.VertexFactory;
    mesh.MaterialInstance = &colored;
    SetTransform(mesh);
    mesh.MaxVertexIndex = model.NumVertices - 1;
    mesh.CastShadow = bCastShadow;
    mesh.DepthPriorityGroup = depthPriorityGroup;
    if (model.WireframeIndexBuffer.bInitialized) {
        mesh.IndexBuffer = &model.WireframeIndexBuffer;
        mesh.Type = PT_LineList;
        mesh.NumPrimitives = model.WireframeIndexBuffer.Indices.Num() / 2;
    } else {
        mesh.IndexBuffer = &model.IndexBuffer;
        mesh.bWireframe = 1;
        mesh.NumPrimitives = model.IndexBuffer.Indices.Num() / 3;
    }
    pdi->DrawMesh(mesh);
}
void FStaticMeshSceneProxy::DrawCollisionShapes(FPrimitiveDrawInterface* pdi, QWORD flags, UBOOL bCollisionView) const
{
    const FLinearColor color = MakeLinearColor(GEngine->C_ScaleBoxHi);
    const UMaterial* const material = flags & (SHOW_LitModes | (QWORD(1) << 45)) ? GEngine->LevelColorationLitMaterial
                                                                                : GEngine->LevelColorationUnlitMaterial;
    const FColoredMaterialInstance colored(material->GetInstance(bSelected), color);
    // the shapes get the scale by themselves
    FMatrix transform = LocalToWorld;
    const auto unscale = [](FPlane& row, FLOAT scale) {
        const FLOAT inverse = 1.f / scale;
        row.X *= inverse;
        row.Y *= inverse;
        row.Z *= inverse;
    };
    unscale(transform.XPlane, TotalScale.X);
    unscale(transform.YPlane, TotalScale.Y);
    unscale(transform.ZPlane, TotalScale.Z);
    const UBOOL solid = bCollisionView && !(flags & SHOW_Wireframe);
    const FColor shapeColor = MakeColor(GetSelectionColor(color, bSelected || (flags & SHOW_CollisionShapes)));
    DrawAggregateGeom(StaticMesh->BodySetup->AggGeom, pdi, transform, TotalScale, shapeColor, &colored, !Owner, solid);
}
void FStaticMeshSceneProxy::DrawBounds(FPrimitiveDrawInterface* pdi) const
{
    const FColor boxColor{255, 72, 72, 255}, sphereColor{0, 255, 255, 255};
    DrawWireBox(pdi, FBox{Bounds.Origin - Bounds.BoxExtent, Bounds.Origin + Bounds.BoxExtent, 1}, boxColor, SDPG_Foreground);
    const FVector x{1.f, 0.f, 0.f}, y{0.f, 1.f, 0.f}, z{0.f, 0.f, 1.f};
    DrawWireCircle(pdi, Bounds.Origin, x, y, sphereColor, Bounds.SphereRadius, 32, SDPG_Foreground);
    DrawWireCircle(pdi, Bounds.Origin, x, z, sphereColor, Bounds.SphereRadius, 32, SDPG_Foreground);
    DrawWireCircle(pdi, Bounds.Origin, y, z, sphereColor, Bounds.SphereRadius, 32, SDPG_Foreground);
}

void FStaticMeshSceneProxy::DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup)
{
    const QWORD flags = view->Family->ShowFlags;
    const UBOOL bCollisionView = (flags & SHOW_CollisionViews) != 0;
    const UBOOL bBlocks = bCollisionView && IsShownAsCollision(flags), bSimple = UsesSimpleCollision(flags);
    // the mesh itself stands for the collision when it has no simpler shapes
    const UBOOL bMeshAsCollision = bBlocks && !bSimple, bShapesAsCollision = bBlocks && bSimple;
    const UBOOL bDrawMesh = (IsDynamicView(flags) && !bCollisionView) || bMeshAsCollision || bUseViewOwnerDepthPriorityGroup;

    if (bDrawMesh && (flags & SHOW_StaticMeshes) && GetDepthPriorityGroup(view) == depthPriorityGroup) {
        const INT lod = GetLOD(view);
        if ((flags & SHOW_Wireframe) && !(flags & SHOW_Lighting)) {
            FLinearColor color = flags & SHOW_LevelColoration ? MakeLinearColor(LevelColor) : WireframeColor;
            if (flags & SHOW_PropertyColoration)
                color = MakeLinearColor(PropertyColor);
            else if (bMeshAsCollision)
                color = MakeLinearColor(GEngine->C_ScaleBoxHi);
            DrawWireframe(pdi, lod, depthPriorityGroup, GetSelectionColor(color, (flags & SHOW_Selection) && bSelected));
        } else {
            const FLinearColor levelColor = MakeLinearColor(bCollisionView ? GEngine->C_ScaleBoxHi : LevelColor);
            for (INT i = 0; i < StaticMesh->LODModels(lod).Elements.Num(); i++) {
                FMeshElement mesh;
                if (SetMeshElement(lod, i, depthPriorityGroup, mesh))
                    DrawRichMesh(pdi, mesh, WireframeColor, levelColor, MakeLinearColor(PropertyColor), LODs(lod)->Elements(i).LightingType,
                                 PrimitiveSceneInfo, bSelected);
            }
        }
    }
    if (depthPriorityGroup == SDPG_World && (((flags & SHOW_CollisionShapes) && bCollides) || bShapesAsCollision) && StaticMesh->BodySetup)
        DrawCollisionShapes(pdi, flags, bShapesAsCollision);
    if (depthPriorityGroup == SDPG_Foreground && (flags & SHOW_Bounds) && (GIsGame || !Owner || bSelected))
        DrawBounds(pdi);
}

void FStaticMeshSceneProxy::DrawDecalElements(FCommandContextRHI* context, FPrimitiveDrawInterface* opaquePDI,
                                              FPrimitiveDrawInterface* translucentPDI, const FSceneView* view, BYTE depthPriorityGroup,
                                              UBOOL bTranslucentReceiverPass)
{
    if ((bTranslucentReceiverPass != 0) != (bTranslucent != 0))
        return;
    const auto renderData = [](const FDecalInteraction* decal) { return static_cast<const FDecalRenderData*>(decal->RenderData); };
    TArray<const FDecalInteraction*> drawn;
    for (INT i = 0; i < Decals.Num(); i++)
        if (Decals(i)->DecalState.Modes[1] == depthPriorityGroup && renderData(Decals(i))->NumTriangles > 0)
            drawn.AddItem(Decals(i));
    std::sort(drawn.GetData(), drawn.GetData() + drawn.Num(),
              [](const FDecalInteraction* a, const FDecalInteraction* b) { return a->DecalState.SortOrder < b->DecalState.SortOrder; });

    for (INT i = 0; i < drawn.Num(); i++) {
        const FDecalState& state = drawn(i)->DecalState;
        const FDecalRenderData& data = *renderData(drawn(i));
        FMeshElement mesh;
        mesh.IndexBuffer = &data.IndexBuffer;
        mesh.VertexFactory = &data.VertexFactory;
        mesh.MaterialInstance = state.DecalMaterial->GetInstance(0);
        mesh.LightCacheInterface = data.LightCache;
        SetTransform(mesh);
        mesh.NumPrimitives = data.NumTriangles;
        mesh.MaxVertexIndex = data.Vertices.Num() - 1;
        mesh.DepthBias = state.DepthBias;
#if !defined(__vita__)
        // (the vita's slope offset speckles: RenderDecals pulls them instead)
        mesh.SlopeScaleDepthBias = state.SlopeScaleDepthBias;
#endif
        mesh.DepthPriorityGroup = depthPriorityGroup;
        FPrimitiveDrawInterface* pdi = translucentPDI;
        if (!(state.Flags & 0x02)) {
            RHISetOpaqueBlendState(context);
            pdi = opaquePDI;
        }
        DrawRichMesh(pdi, mesh, {0.5f, 1.f, 0.5f, 1.f}, MakeLinearColor(LevelColor), MakeLinearColor(PropertyColor), 1, PrimitiveSceneInfo, 0);
    }
}

// the triangles that look away from the light, once where they are and once pushed away, and walls between the two along the edges
// where they end
void FStaticMeshSceneProxy::BuildShadowVolume(const FStaticMeshRenderData& mesh, const FPlane& light, TArray<WORD>& indices) const
{
    const FMatrix& m = WorldToLocal;
    const auto toLocal = [&](FLOAT x, FLOAT y, FLOAT z, FLOAT w) { return x * light.X + (y * light.Y + (w * light.W + z * light.Z)); };
    const FVector localLight{toLocal(m.XPlane.X, m.YPlane.X, m.ZPlane.X, m.WPlane.X), toLocal(m.XPlane.Y, m.YPlane.Y, m.ZPlane.Y, m.WPlane.Y),
                             toLocal(m.XPlane.Z, m.YPlane.Z, m.ZPlane.Z, m.WPlane.Z)};
    const FLOAT w = toLocal(m.XPlane.W, m.YPlane.W, m.ZPlane.W, m.WPlane.W);

    const TArray<WORD>& triangles = mesh.IndexBuffer.Indices;
    const INT numTriangles = triangles.Num() / 3;
    const auto position = [&](INT corner) -> const FVector& { return mesh.VertexBuffer.Vertices(triangles(corner)).Position; };
    TArray<UBOOL> isBehind;
    isBehind.AddZeroed(numTriangles);
    for (INT i = 0; i < numTriangles; i++) {
        const FVector &v0 = position(i * 3), &v1 = position(i * 3 + 1), &v2 = position(i * 3 + 2);
        isBehind(i) = std::signbit(Dot(Cross(v1 - v2, v0 - v2), localLight - v0 * w));
    }

    const INT pushed = static_cast<WORD>(mesh.NumVertices);
    const auto add = [&](std::initializer_list<INT> list) {
        for (INT index : list)
            indices.AddItem(static_cast<WORD>(index));
    };
    indices.Empty(numTriangles * 3);
    for (INT i = 0; i < numTriangles; i++) {
        if (!isBehind(i))
            continue;
        const INT v0 = triangles(i * 3), v1 = triangles(i * 3 + 1), v2 = triangles(i * 3 + 2);
        add({v0 + pushed, v1 + pushed, v2 + pushed, v2, v1, v0});
    }
    for (INT i = 0; i < mesh.Edges.Num(); i++) {
        const FMeshEdge& edge = mesh.Edges(i);
        const UBOOL firstBehind = isBehind(edge.Faces[0]), secondBehind = edge.Faces[1] != -1 && isBehind(edge.Faces[1]);
        if ((firstBehind != 0) == (secondBehind != 0))
            continue;
        const INT start = edge.Vertices[firstBehind ? 1 : 0], end = edge.Vertices[firstBehind ? 0 : 1];
        add({start, start + pushed, end + pushed, end + pushed, end, start});
    }
}
void FStaticMeshSceneProxy::DrawShadowVolumes(FShadowVolumeDrawInterface* svdi, const FSceneView* view, const FLightSceneInfo* light,
                                              BYTE depthPriorityGroup)
{
    if (GetDepthPriorityGroup(view) != depthPriorityGroup || (view->Family->ShowFlags & SHOW_CollisionViews))
        return;
    const INT lod = GetLOD(view);
    const FStaticMeshRenderData& mesh = StaticMesh->LODModels(lod);
    const FShadowVolumeCache::FVolume* volume = ShadowVolumeCache.Find(light);
    if (volume && ShadowVolumeLOD != lod) {
        ShadowVolumeCache.Remove(light);
        volume = nullptr;
    }
    if (!volume) {
        ShadowVolumeLOD = lod;
        TArray<WORD> indices;
        BuildShadowVolume(mesh, light->Position, indices);
        volume = &ShadowVolumeCache.Add(light, indices);
    }
    if (volume->NumTriangles)
        FShadowVolumeCache::Draw(svdi, *volume, mesh.ShadowVertexFactory, LocalToWorld);
}

FPrimitiveViewRelevance FStaticMeshSceneProxy::GetViewRelevance(const FSceneView* view)
{
    FPrimitiveViewRelevance relevance;
    if (!IsShown(view))
        return relevance;
    const QWORD flags = view->Family->ShowFlags;
    if (flags & SHOW_StaticMeshes) {
        if (flags & SHOW_CollisionViews) {
            relevance.bDynamicRelevance = 1;
            relevance.bForceDirectionalLight = 1;
        } else if (IsDynamicView(flags) || bUseViewOwnerDepthPriorityGroup) {
            relevance.bDynamicRelevance = 1;
        } else {
            relevance.bStaticRelevance = 1;
        }
        relevance.bTranslucentRelevance = bTranslucent;
        relevance.bDistortionRelevance = bDistortion;
        relevance.bUsesSceneColor = bUsesSceneColor;
        relevance.SetDPG(GetDepthPriorityGroup(view), 1);
    }
    if (flags & (SHOW_CollisionShapes | SHOW_Bounds)) {
        relevance.bDynamicRelevance = 1;
        relevance.bForegroundDPG = 1;
    }
    relevance.bDecalRelevance = (flags & SHOW_Decals) && Decals.Num() > 0;
    return relevance;
}
void FStaticMeshSceneProxy::GetLightRelevance(const FLightSceneInfo* light, UBOOL& bDynamic, UBOOL& bRelevant, UBOOL& bLightMapped)
{
    bDynamic = 1;
    bRelevant = LODs.Num() <= 0;
    bLightMapped = LODs.Num() > 0;
    for (INT i = 0; i < LODs.Num(); i++) {
        const INT type = LODs(i)->GetInteraction(light).Type;
        if (type != LIT_CachedIrrelevant)
            bRelevant = 1;
        if (type != LIT_CachedLightMap && type != LIT_CachedIrrelevant)
            bLightMapped = 0;
        if (type != LIT_Uncached)
            bDynamic = 0;
    }
}
}

// 82598278
FPrimitiveSceneProxy* UStaticMeshComponent::CreateSceneProxy() { return new FStaticMeshSceneProxy(this); }
