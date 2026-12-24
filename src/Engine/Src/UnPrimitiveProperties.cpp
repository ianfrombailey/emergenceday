// what the game can change on things that are drawn, their place in the world and the checks of the map.
#include "UnAnim.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnOutputDevice.h"
#include "UnComponentReattach.h"
#include "UnHitProxies.h"
#include "UnMatrix.h"
#include "UnParticle.h"
#include "UnParticleRender.h"

// 823ff918
UPrimitiveComponent::UPrimitiveComponent() : CachedParentToWorld(MatrixIdentity) {}

// 823fe4a8: the rendering thread has let go of it
UBOOL UPrimitiveComponent::IsReadyForFinishDestroy() { return DetachFence == 0; }

static UBOOL CollidesHere(const UPrimitiveComponent* component)
{
    return component->CollideActors && (!component->Owner || component->Owner->bCollideActors);
}
// 823fe4b8
UBOOL UPrimitiveComponent::NeedsLoadForClient() const
{
    if (HiddenGame && !CollidesHere(this) && !AlwaysLoadOnClient)
        return 0;
    return Super::NeedsLoadForClient();
}
// 823fe510
UBOOL UPrimitiveComponent::NeedsLoadForServer() const
{
    if (!CollidesHere(this) && !AlwaysLoadOnServer)
        return 0;
    return Super::NeedsLoadForServer();
}

// 823fdc08
void UPrimitiveComponent::SetParentToWorld(const FMatrix& parentToWorld)
{
    CachedParentToWorld = parentToWorld;
    SetTransformedToWorld();
}
// 823fef98
void UPrimitiveComponent::SetTransformedToWorld()
{
    LocalToWorld = CachedParentToWorld;
    if (AbsoluteTranslation)
        MatrixRow(LocalToWorld, 3) = MakeVector(0.f, 0.f, 0.f);
    if (AbsoluteRotation || AbsoluteScale) {
        // works on the columns, not on the axes
        FLOAT* const m = &LocalToWorld.XPlane.X;
        FVector columns[3];
        for (INT i = 0; i < 3; i++)
            columns[i] = MakeVector(m[i], m[4 + i], m[8 + i]);
        if (AbsoluteScale)
            for (FVector& column : columns)
                NormalizeInPlace(column);
        if (AbsoluteRotation) {
            columns[0] = MakeVector(Size(columns[0]), 0.f, 0.f);
            columns[1] = MakeVector(0.f, Size(columns[1]), 0.f);
            columns[2] = MakeVector(0.f, 0.f, Size(columns[2]));
        }
        for (INT i = 0; i < 3; i++) {
            m[i] = columns[i].X;
            m[4 + i] = columns[i].Y;
            m[8 + i] = columns[i].Z;
        }
    }
    if (bRemoveParentScaling)
        RemoveScaling(LocalToWorld);
    LocalToWorld = MakeScaleRotationTranslationMatrix(Scale3D * Scale, Rotation, Translation) * LocalToWorld;
    WorldToLocal = MatrixInverse(LocalToWorld);
    LocalToWorldDeterminant = MatrixDeterminant(LocalToWorld);
}
// 823fdb90: without a size of its own it is as large as the world
void UPrimitiveComponent::UpdateBounds()
{
    constexpr FLOAT HalfWorld = 262144.f;
    Bounds.Origin = MakeVector(0.f, 0.f, 0.f);
    Bounds.BoxExtent = MakeVector(HalfWorld, HalfWorld, HalfWorld);
    Bounds.SphereRadius = std::sqrt(3.f * HalfWorld * HalfWorld);
}

// 823fe240
void UPrimitiveComponent::CheckForErrors()
{
    if (!HasStaticShadowing()) {
        LightingChannels.BSP = 0;
        LightingChannels.Static = 0;
        LightingChannels.CompositeDynamic = 0;
    }
    const auto warn = [this](const TCHAR* message, const TCHAR* group) { GWarn->MapCheck_Add(MCTYPE_WARNING, Owner, message, MCACTION_NONE, group); };
    FLightingChannelContainer none{};
    none.bInitialized = LightingChannels.bInitialized;
    if (Owner && !std::memcmp(&LightingChannels, &none, sizeof(none)) && bAcceptsLights)
        warn(TEXT("Actor has bAcceptsLights set but is in no lighting channels"), TEXT("NoLightingChannels"));
    if (Owner && IsUnlit() && bAcceptsLights)
        warn(TEXT("Actor has bAcceptsLights set but only uses unlit materials"), TEXT("NoLitMaterials"));
    if (DepthPriorityGroup == SDPG_UnrealEdBackground || DepthPriorityGroup == SDPG_UnrealEdForeground)
        warn(TEXT("Actor is in Editor depth priority group"), TEXT("BadDepthPriorityGroup"));
}

// 823fd910
void UPrimitiveComponent::GetLightMapResolution(INT& width, INT& height) const
{
    width = 0;
    height = 0;
}
// 823fd978: shown in this view and not too far away
UBOOL UPrimitiveComponent::IsShownInRange(const FSceneView* view) const
{
    if (!IsShown(view))
        return 0;
    if (CullDistance <= 0.f || view->ViewOriginW <= 0.f)
        return 1;
    const FVector offset = Bounds.Origin - view->ViewOrigin;
    return offset.X * offset.X + offset.Z * offset.Z + offset.Y * offset.Y < CullDistance * CullDistance;
}

// 823fe848
void UPrimitiveComponent::SetOwnerNoSee(UBOOL bNewOwnerNoSee)
{
    if (bOwnerNoSee == bNewOwnerNoSee)
        return;
    bOwnerNoSee = bNewOwnerNoSee;
    bDirty = 1;
}
// 823fe930
void UPrimitiveComponent::SetOnlyOwnerSee(UBOOL bNewOnlyOwnerSee)
{
    if (bOnlyOwnerSee == bNewOnlyOwnerSee)
        return;
    bOnlyOwnerSee = bNewOnlyOwnerSee;
    bDirty = 1;
}
// 823fea18
void UPrimitiveComponent::SetHidden(UBOOL newHidden)
{
    if (newHidden != static_cast<UBOOL>(HiddenGame)) {
        FComponentReattachContext context(this);
        HiddenGame = newHidden;
    }
}
// 823fea80
void UPrimitiveComponent::SetHiddenEditor(UBOOL newHidden)
{
    if (newHidden != static_cast<UBOOL>(HiddenEditor)) {
        FComponentReattachContext context(this);
        HiddenEditor = newHidden;
    }
}
// 823feb90
void UPrimitiveComponent::SetShadowParent(UPrimitiveComponent* newShadowParent)
{
    FComponentReattachContext context(this);
    ShadowParent = newShadowParent;
}
// 823fec88
void UPrimitiveComponent::SetLightEnvironment(ULightEnvironmentComponent* newLightEnvironment)
{
    FComponentReattachContext context(this);
    LightEnvironment = newLightEnvironment;
}
// 823fed78
void UPrimitiveComponent::SetLightingChannels(FLightingChannelContainer newLightingChannels)
{
    FComponentReattachContext context(this);
    LightingChannels = newLightingChannels;
}
// 823fee70
void UPrimitiveComponent::SetDepthPriorityGroup(BYTE newDepthPriorityGroup)
{
    DepthPriorityGroup = newDepthPriorityGroup;
    bDirty = 1;
}
// 823fef78
void UPrimitiveComponent::SetViewOwnerDepthPriorityGroup(UBOOL bNewUseViewOwnerDepthPriorityGroup, BYTE newViewOwnerDepthPriorityGroup)
{
    bUseViewOwnerDepthPriorityGroup = bNewUseViewOwnerDepthPriorityGroup;
    ViewOwnerDepthPriorityGroup = newViewOwnerDepthPriorityGroup;
    bDirty = 1;
}

// 823fd2a8: the owner can be picked, volumes only where nothing else is
HHitProxy* FPrimitiveSceneProxy::CreateHitProxies(const UPrimitiveComponent* component, TArray<TRefCountPtr<HHitProxy>>& hitProxies)
{
    if (!component->Owner)
        return nullptr;
    HHitProxy* const hitProxy = new HActor(component->Owner, component->Owner->IsA(AVolume::StaticClass()));
    hitProxies.AddItem(hitProxy);
    return hitProxy;
}

// 823ff9c0
UMaterialInstance* UMeshComponent::GetElementMaterial(INT index) const { return index < Materials.Num() ? Materials(index) : nullptr; }
// 823ffca8
void UMeshComponent::SetMaterial(INT skinIndex, UMaterialInstance* material)
{
    FComponentReattachContext context(this);
    if (Materials.Num() <= skinIndex)
        Materials.AddZeroed(skinIndex - Materials.Num() + 1);
    Materials(skinIndex) = material;
}

static const UMaterial* ElementMaterial(const UMeshComponent* component, INT index)
{
    UMaterialInstance* const instance = component->GetElementMaterial(index);
    return instance ? instance->GetMaterial() : nullptr;
}
static UBOOL IsUnlitTranslucent(const UMaterial* material)
{
    return material && material->LightingModel == MLM_Unlit && material->BlendMode != BLEND_Opaque && material->BlendMode != BLEND_Masked;
}
// 823ff9f0
UBOOL UMeshComponent::HasUnlitDistortion() const
{
    UBOOL result = 0;
    for (INT i = 0; i < GetNumElements(); i++) {
        const UMaterial* const material = ElementMaterial(this, i);
        if (IsUnlitTranslucent(material) && material->bUsesDistortion)
            result = 1;
    }
    return result;
}
// 823ffaa8
UBOOL UMeshComponent::HasUnlitTranslucency() const
{
    for (INT i = 0; i < GetNumElements(); i++)
        if (IsUnlitTranslucent(ElementMaterial(this, i)))
            return 1;
    return 0;
}
// 823ffb58
UBOOL UMeshComponent::UsesSceneColor() const
{
    for (INT i = 0; i < GetNumElements(); i++) {
        const UMaterial* const material = ElementMaterial(this, i);
        if (material && material->bUsesSceneColor)
            return 1;
    }
    return 0;
}
