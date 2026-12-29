// the primitives and lights of the scene on the rendering thread, and which light reaches which primitive.
#include "UnScenePrivate.h"
#include "UnHitProxies.h"
#include "UnWorld.h"
#include <cstring>

static constexpr DWORD PKG_SelfContainedLighting = 0x01000000;

// the channels as bits, without the one that says they were set
static DWORD GetChannelMask(FLightingChannelContainer channels)
{
    channels.bInitialized = 0;
    DWORD mask;
    static_assert(sizeof(mask) == sizeof(channels), "one word of channels");
    memcpy(&mask, &channels, sizeof(mask));
    return mask;
}
static UBOOL IsOpaqueOrMasked(const FStaticMesh* mesh)
{
    if (!mesh->MaterialInstance)
        return 1;
    const BYTE blendMode = mesh->MaterialInstance->GetMaterial()->GetBlendMode();
    return blendMode == BLEND_Opaque || blendMode == BLEND_Masked;
}

FStaticMesh::FStaticMesh(const FMeshElement& mesh, FLOAT minDrawDistance, FLOAT maxDrawDistance, const FPrimitiveSceneInfo* primitive, INT hitProxyId)
    : FMeshElement(mesh), MinDrawDistanceSquared(minDrawDistance * minDrawDistance), MaxDrawDistanceSquared(maxDrawDistance * maxDrawDistance),
      PrimitiveSceneInfo(primitive), HitProxyId(hitProxyId), Id(-1)
{
}
#if defined(__vita__)
void BakedMeshChanged(FStaticMesh* mesh, bool leaves); // UnLevelBake.cpp, which keeps pointers to them
#endif

FStaticMesh::~FStaticMesh()
{
#if defined(__vita__)
    if (Id != INDEX_NONE)
        BakedMeshChanged(this, true);
#endif
    PrimitiveSceneInfo->Scene->StaticMeshes.Remove(Id);
    // each one takes itself out of the list
    while (DrawListLinks.Num())
        DrawListLinks(0)->Remove();
}

// 82132db4
class FBatchingStaticPrimitiveDrawer final : public FStaticPrimitiveDrawInterface {
public:
    explicit FBatchingStaticPrimitiveDrawer(FPrimitiveSceneInfo* primitive) : Primitive(primitive) {}
    void SetHitProxy(HHitProxy* hitProxy) override { HitProxy = hitProxy; } // 825c3918
    // 825c3920
    void DrawMesh(const FMeshElement& mesh, FLOAT minDrawDistance, FLOAT maxDrawDistance) override
    {
        FStaticMesh* staticMesh = new FStaticMesh(mesh, minDrawDistance, maxDrawDistance, Primitive, HitProxy ? HitProxy->Id : -1);
        Primitive->StaticMeshes.AddItem(staticMesh);
        if (staticMesh->DepthPriorityGroup > SDPG_UnrealEdForeground)
            staticMesh->DepthPriorityGroup = SDPG_World;
    }

private:
    FPrimitiveSceneInfo* Primitive;   // 0x04
    TRefCountPtr<HHitProxy> HitProxy; // 0x08
};

FPrimitiveSceneInfo::FPrimitiveSceneInfo(UPrimitiveComponent* component, FPrimitiveSceneProxy* proxy, FScene* scene)
    : Scene(scene), Proxy(proxy), Component(component), Owner(component->Owner), bStatic(component->HasStaticShadowing()),
      bCastDynamicShadow(component->bCastDynamicShadow && component->CastShadow), bCastStaticShadow(component->CastShadow),
      bAcceptsLights(component->bAcceptsLights), bAcceptsDynamicLights(component->bAcceptsDynamicLights),
      bSelfContainedLighting((static_cast<const UPackage*>(component->GetOutermost())->PackageFlags & PKG_SelfContainedLighting) != 0),
      bUseAsOccluder(component->bUseAsOccluder), bAllowApproximateOcclusion(component->bAllowApproximateOcclusion), Bounds(component->Bounds),
      LightingChannels(GetChannelMask(component->LightingChannels)),
      LightEnvironment(component->LightEnvironment && component->LightEnvironment->bEnabled ? component->LightEnvironment : nullptr),
      LevelName(component->GetOutermost()->GetFName()),
      ShadowParent(component->ShadowParent ? static_cast<FPrimitiveSceneInfo*>(component->ShadowParent->SceneInfo) : nullptr)
{
    component->SceneInfo = this;
    Proxy->PrimitiveSceneInfo = this;
    FBatchingStaticPrimitiveDrawer drawer(this);
    Proxy->DrawStaticElements(&drawer);
    StaticMeshes.Shrink();
}

void FPrimitiveSceneInfo::ReleaseSceneResources()
{
    if (ShadowParent) {
        FPrimitiveSceneInfo** link = &ShadowParent->FirstShadowChild;
        while (*link && *link != this)
            link = &(*link)->NextShadowChild;
        *link = NextShadowChild;
        NextShadowChild = nullptr;
    }
    // the children stay without a parent
    FPrimitiveSceneInfo** link = &FirstShadowChild;
    while (FPrimitiveSceneInfo* child = *link) {
        child->ShadowParent = nullptr;
        *link = nullptr;
        link = &child->NextShadowChild;
    }

    // null before the interactions go: their end would call it
    delete Proxy;
    Proxy = nullptr;
    while (LightList)
        delete LightList;
    for (INT i = 0; i < StaticMeshes.Num(); i++)
        delete StaticMeshes(i);
    StaticMeshes.Empty();
}

FLightSceneInfo::FLightSceneInfo(const ULightComponent* component)
    : LightComponent(component), LightGuid(component->LightGuid), LightmapGuid(component->LightmapGuid), WorldToLight(component->WorldToLight),
      LightToWorld(component->LightToWorld), Origin(MatrixRow(component->LightToWorld, 3)), Position(component->GetPosition()),
      LightingChannels(GetChannelMask(component->LightingChannels)), LightEnvironment(component->LightEnvironment),
      bProjectedShadows(component->HasStaticShadowing()), bStaticLighting(component->HasStaticShadowing()), bStaticShadowing(component->HasStaticShadowing()),
      bCastDynamicShadow(component->CastShadows && component->CastDynamicShadows), bCastStaticShadow(component->CastShadows && component->CastStaticShadows),
      bOnlyAffectSameAndSpecifiedLevels(component->bOnlyAffectSameAndSpecifiedLevels), bUseVolumes(component->bUseVolumes),
      LightType(static_cast<BYTE>(component->GetLightType())), LightShadowMode(component->LightShadowMode), ShadowTechnique(component->ShadowProjectionTechnique),
      MinShadowResolution(component->MinShadowResolution), MaxShadowResolution(component->MaxShadowResolution),
      LevelName(component->GetOutermost()->GetFName()), OtherLevelsToAffect(component->OtherLevelsToAffect),
      ExclusionConvexVolumes(component->ExclusionConvexVolumes), InclusionConvexVolumes(component->InclusionConvexVolumes),
      ModShadowColor(component->ModShadowColor)
{
    const FLinearColor color = MakeLinearColor(component->LightColor);
    const FLOAT brightness = component->Brightness;
    Color = {color.R * brightness, color.G * brightness, color.B * brightness, color.A * brightness};

    const ULightFunction* function = component->Function;
    if (function && function->SourceMaterial && function->SourceMaterial->GetMaterial()->bUsedAsLightFunction) {
        LightFunctionScale = function->Scale;
        LightFunction = function->SourceMaterial->GetInstance(0);
    }
}

UBOOL FLightSceneInfo::AffectsPrimitive(const FPrimitiveSceneInfo* primitive) const
{
    if (primitive->LightEnvironment != LightEnvironment || !(LightingChannels & primitive->LightingChannels) || !primitive->bAcceptsLights
        || (!primitive->bAcceptsDynamicLights && !bStaticShadowing))
        return 0;
    if (primitive->bSelfContainedLighting && bStaticShadowing && LevelName != primitive->LevelName)
        return 0;

    if (bOnlyAffectSameAndSpecifiedLevels && LevelName != primitive->LevelName) {
        INT i = 0;
        while (i < OtherLevelsToAffect.Num() && OtherLevelsToAffect(i) != primitive->LevelName)
            i++;
        if (i >= OtherLevelsToAffect.Num())
            return 0;
    }
    if (bUseVolumes) {
        const FBoxSphereBounds& bounds = primitive->Bounds;
        for (INT i = 0; i < ExclusionConvexVolumes.Num(); i++)
            if (ExclusionConvexVolumes(i).IntersectBox(bounds.Origin, bounds.BoxExtent))
                return 0;
        INT i = 0;
        while (i < InclusionConvexVolumes.Num() && !InclusionConvexVolumes(i).IntersectBox(bounds.Origin, bounds.BoxExtent))
            i++;
        if (InclusionConvexVolumes.Num() && i >= InclusionConvexVolumes.Num())
            return 0;
    }
    return AffectsBounds(primitive->Bounds);
}

void FLightSceneInfo::Detach()
{
    while (StaticPrimitiveList)
        delete StaticPrimitiveList;
    while (DynamicPrimitiveList)
        delete DynamicPrimitiveList;
    NumShadowVolumeInteractions = 0;
}

// 825c1f08: decals and unlit meshes are not lit
static void AttachStaticMesh(FLightSceneInfo* light, FStaticMesh* mesh)
{
    if (mesh->MaterialInstance && mesh->MaterialInstance->GetMaterial()->IsDistorted())
        return;
    if (mesh->MaterialInstance->GetMaterial()->GetLightingModel() == MLM_Unlit)
        return;
    light->GetDPGInfo(mesh->DepthPriorityGroup)->AttachStaticMesh(light, mesh);
}

void FLightPrimitiveInteraction::Create(FLightSceneInfo* light, FPrimitiveSceneInfo* primitive)
{
    UBOOL bDynamic = 1, bRelevant = 0, bLightMapped = 1;
    primitive->Proxy->GetLightRelevance(light, bDynamic, bRelevant, bLightMapped);
    if (!bRelevant)
        return;
    for (INT i = 0; i < primitive->StaticMeshes.Num(); i++)
        if (IsOpaqueOrMasked(primitive->StaticMeshes(i)))
            AttachStaticMesh(light, primitive->StaticMeshes(i));
    light->AttachPrimitive(primitive);
    // it stays in the two lists until one of the two goes
    new FLightPrimitiveInteraction(light, primitive, bDynamic, bLightMapped);
}

static void LinkInteraction(FLightPrimitiveInteraction* interaction, FLightPrimitiveInteraction*& first, FLightPrimitiveInteraction**& prevLink,
                            FLightPrimitiveInteraction*& next, FLightPrimitiveInteraction** FLightPrimitiveInteraction::*prevMember)
{
    prevLink = &first;
    next = first;
    if (first)
        first->*prevMember = &next;
    first = interaction;
}
FLightPrimitiveInteraction::FLightPrimitiveInteraction(FLightSceneInfo* light, FPrimitiveSceneInfo* primitive, UBOOL bDynamic, UBOOL bInLightMapped)
    : LightId(light->Id), Light(light), Primitive(primitive),
      bCastShadow(primitive->bStatic ? light->bCastStaticShadow && primitive->bCastStaticShadow : light->bCastDynamicShadow && primitive->bCastDynamicShadow),
      bLightMapped(bInLightMapped != 0), bProjectedShadow(0), bShadowVolume(0)
{
    if (bCastShadow && bDynamic) {
        if (!primitive->bStatic) {
            if (!light->bProjectedShadows && primitive->bCastDynamicShadow)
                bShadowVolume = 1;
            else
                bProjectedShadow = 1;
        }
        else if (light->bStaticShadowing && primitive->bCastStaticShadow) {
            // the shadow of the two should have been made with the level
            bShadowVolume = 1;
            if (primitive->Scene->GetWorld() == GWorld)
                GWorld->GetWorldInfo()->SetMapNeedsLightingFullyRebuilt();
        }
        else if (primitive->bCastDynamicShadow)
            bShadowVolume = 1;
    }
    if (CountsAsShadowVolume())
        light->NumShadowVolumeInteractions++;

    LinkInteraction(this, bDynamic ? light->DynamicPrimitiveList : light->StaticPrimitiveList, PrevPrimitiveLink, NextPrimitive,
                    &FLightPrimitiveInteraction::PrevPrimitiveLink);
    LinkInteraction(this, primitive->LightList, PrevLightLink, NextLight, &FLightPrimitiveInteraction::PrevLightLink);
}
FLightPrimitiveInteraction::~FLightPrimitiveInteraction()
{
    if (Primitive && Primitive->Proxy)
        Primitive->Proxy->OnDetachLight(Light);
    if (CountsAsShadowVolume())
        Light->NumShadowVolumeInteractions--;
    Light->DetachPrimitive(Primitive);
    if (NextPrimitive)
        NextPrimitive->PrevPrimitiveLink = PrevPrimitiveLink;
    *PrevPrimitiveLink = NextPrimitive;
    if (NextLight)
        NextLight->PrevLightLink = PrevLightLink;
    *PrevLightLink = NextLight;
}

FLightEnvironmentSceneInfo& FScene::GetLightEnvironmentSceneInfo(const ULightEnvironmentComponent* lightEnvironment)
{
    if (FLightEnvironmentSceneInfo* found = LightEnvironments.Find(lightEnvironment))
        return *found;
    return LightEnvironments.Set(lightEnvironment, FLightEnvironmentSceneInfo());
}

void FScene::AddPrimitive_RenderThread(FPrimitiveSceneInfo* primitive)
{
    primitive->Id = Primitives.Add(primitive);
#if defined(__vita__)
    if (primitive->Id >= Places.Num())
        Places.AddZeroed(primitive->Id + 1 - Places.Num());
    Places(primitive->Id) = {primitive->Bounds.Origin, primitive->Bounds.SphereRadius, primitive->Bounds.BoxExtent, primitive->bStatic != 0};
#endif
    if (FPrimitiveSceneInfo* parent = primitive->ShadowParent) {
        primitive->NextShadowChild = parent->FirstShadowChild;
        parent->FirstShadowChild = primitive;
    }
    primitive->Proxy->CreateRenderThreadResources();

    for (INT i = 0; i < primitive->StaticMeshes.Num(); i++) {
        FStaticMesh* mesh = primitive->StaticMeshes(i);
        mesh->Id = StaticMeshes.Add(mesh);
#if defined(__vita__)
        BakedMeshChanged(mesh, false);
#endif
        if (!IsOpaqueOrMasked(mesh))
            continue;
        if (mesh->DepthPriorityGroup == SDPG_World) {
            if (mesh->MaterialInstance->GetMaterial()->GetBlendMode() == BLEND_Opaque)
                DepthPriorityGroups[mesh->DepthPriorityGroup].DepthDrawList.AddMesh(
                    mesh, {}, FDepthDrawingPolicy(mesh->VertexFactory, GetDefaultMaterialInstance()));
            if (!mesh->PrimitiveSceneInfo->bStatic)
                AddStaticMeshToVelocityList(mesh);
        }
        AddStaticMeshToEmissiveLists(mesh);
    }

    if (primitive->LightEnvironment) {
        FLightEnvironmentSceneInfo& environment = GetLightEnvironmentSceneInfo(primitive->LightEnvironment);
        for (INT i = 0; i < environment.Lights.Num(); i++)
            if (environment.Lights(i)->AffectsPrimitive(primitive))
                FLightPrimitiveInteraction::Create(environment.Lights(i), primitive);
        environment.Primitives.AddItem(primitive);
        return;
    }
    for (FSetBitIterator it = Lights.Iterate(); it; ++it)
        if (Lights(*it)->AffectsPrimitive(primitive))
            FLightPrimitiveInteraction::Create(Lights(*it), primitive);
}
