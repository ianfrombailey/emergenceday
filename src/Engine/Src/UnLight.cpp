// lights: what they affect, and the picture the editor shows for it.
#include "EngineClasses.h"
#include <cmath>
#include <cstring>
#include "UnClass.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnScene.h"
#include "UnWorld.h"
#include "UnComponentReattach.h"

static UBOOL SharesLightingChannel(const FLightingChannelContainer& a, const FLightingChannelContainer& b)
{
    // the first flag only says that the rest is set
    DWORD x, y;
    std::memcpy(&x, &a, sizeof(x));
    std::memcpy(&y, &b, sizeof(y));
    FLightingChannelContainer first{};
    first.bInitialized = 1;
    DWORD mask;
    std::memcpy(&mask, &first, sizeof(mask));
    return (x & y & ~mask) != 0;
}

enum { LAC_UserSelected, LAC_DynamicAffecting, LAC_StaticAffecting, LAC_DynamicAndStaticAffecting };

void ULightComponent::PostLoad()
{
    Super::PostLoad();
    if (ShadowProjectionTechnique == 2)
        ShadowProjectionTechnique = 0;

    // each light has a function of its own
    if (Function && Function->Outer != this)
        if (ULightFunction* copy = Cast<ULightFunction>(StaticDuplicateObject(Function, Function, this, *Function->GetName(), ~0ull))) {
            Function = copy;
            MarkPackageDirty();
        }
    if (RequireDynamicShadows) {
        RequireDynamicShadows = 0;
        bForceDynamicLight = 1;
    }
    if (GetLinkerVersion() < 0xf2) {
        LightingChannels.Static = AffectScene;
        LightingChannels.Dynamic = AffectCharacters;
    }
    if (GetLinkerVersion() < 0x154)
        LightingChannels.CompositeDynamic = LightingChannels.Static;
    SetLightAffectsClassification();
}

void ULightComponent::SetLightAffectsClassification()
{
    ALight* light = Cast<ALight>(Outer);
    if (!light || light->LightComponent != this)
        return;
    if (AffectsDynamicOnly())
        LightAffectsClassification = LAC_DynamicAffecting;
    else if (AffectsStaticOnly())
        LightAffectsClassification = LAC_StaticAffecting;
    else if (AffectsDynamicAndStatic())
        LightAffectsClassification = LAC_DynamicAndStaticAffecting;
    else
        LightAffectsClassification = LAC_UserSelected;
    light->UpdateIcon();
}
UBOOL ULightComponent::AffectsDynamicOnly() const
{
    return CastShadows && !CastStaticShadows && CastDynamicShadows && !bForceDynamicLight && !UseDirectLightMap && !LightingChannels.BSP
        && LightingChannels.Dynamic && !LightingChannels.Static;
}
// a light that can be switched off keeps its shadows in a map of its own, all others are in the light map
UBOOL ULightComponent::AffectsStaticOnly() const
{
    const ALight* light = Cast<ALight>(Outer);
    const UBOOL toggles = light && !light->bMovable && !light->bStatic && light->bHardAttach;
    return CastShadows && CastStaticShadows && !CastDynamicShadows && !bForceDynamicLight && (toggles ? !UseDirectLightMap : UseDirectLightMap)
        && LightingChannels.BSP && !LightingChannels.Dynamic && LightingChannels.Static;
}
UBOOL ULightComponent::AffectsDynamicAndStatic() const
{
    return CastShadows && CastStaticShadows && CastDynamicShadows && !bForceDynamicLight && !UseDirectLightMap && LightingChannels.BSP
        && LightingChannels.Dynamic && LightingChannels.Static;
}

void ALight::SetDefaultLighting()
{
    LightComponent->Modify();
    LightComponent->LightAffectsClassification = LAC_DynamicAffecting;
    LightComponent->CastShadows = 1;
    LightComponent->CastStaticShadows = 0;
    LightComponent->CastDynamicShadows = 1;
    LightComponent->bForceDynamicLight = 0;
    LightComponent->UseDirectLightMap = 0;
    FLightingChannelContainer channels{};
    channels.bInitialized = LightComponent->LightingChannels.bInitialized;
    channels.Dynamic = 1;
    LightComponent->LightingChannels = channels;
}

// EngineResources.LightIcons has a picture for each kind of light and what it affects
void ALight::SetIcon(const TCHAR* lightKind)
{
    USpriteComponent* sprite = nullptr;
    for (INT i = 0; i < Components.Num() && !sprite; i++)
        sprite = Cast<USpriteComponent>(Components(i));
    if (!sprite)
        return;
    static constexpr const TCHAR* affects[] = { TEXT("UserSelected"), TEXT("Dynamics"), TEXT("Statics"), TEXT("DynamicsAndStatics") };
    const BYTE kind = LightComponent->LightAffectsClassification;
    const FString name = Printf(TEXT("EngineResources.LightIcons.Light_%s_%s"), lightKind, affects[kind < 4 ? kind : 0]);
    sprite->Sprite = static_cast<UTexture2D*>(StaticFindObject(UTexture2D::StaticClass(), nullptr, *name));
}
void ASpotLight::UpdateIcon() { SetIcon(TEXT("Spot_Stationary")); }
void ASpotLightToggleable::UpdateIcon() { SetIcon(TEXT("Spot_Toggleable")); }
void ASpotLightMovable::UpdateIcon() { SetIcon(TEXT("Spot_Moveable")); }
void APointLight::UpdateIcon()
{
    // the original takes the picture of the other light here
    SetIcon(LightComponent->LightAffectsClassification == LAC_DynamicAffecting ? TEXT("Point_Toggleable") : TEXT("Point_Stationary"));
}
void APointLightToggleable::UpdateIcon() { SetIcon(TEXT("Point_Toggleable")); }
void APointLightMovable::UpdateIcon() { SetIcon(TEXT("Point_Moveable")); }
void ADirectionalLight::UpdateIcon() { SetIcon(TEXT("Directional_Stationary")); }
void ADirectionalLightToggleable::UpdateIcon() { SetIcon(TEXT("Directional_Toggleable")); }

void ULightComponent::SetParentToWorld(const FMatrix& parentToWorld)
{
    // a light shines along its own z axis, its owner looks along x
    FMatrix axes = MatrixIdentity;
    MatrixRow(axes, 0) = MakeVector(0.f, 0.f, 1.f);
    MatrixRow(axes, 1) = MakeVector(0.f, 1.f, 0.f);
    MatrixRow(axes, 2) = MakeVector(1.f, 0.f, 0.f);
    LightToWorld = axes * parentToWorld;
    // 82194da8: without the scale
    for (INT i = 0; i < 3; i++) {
        FVector& row = MatrixRow(LightToWorld, i);
        const FLOAT size = Dot(row, row);
        if (size > 1e-8f)
            row = row * (1.f / std::sqrt(size));
    }
    WorldToLight = MatrixInverse(LightToWorld);
}

// 1 when its shadows can be made ahead: it never moves
UBOOL ULightComponent::HasStaticShadowing() const { return (!Owner || Owner->IsStatic()) && !bForceDynamicLight; }

UBOOL ULightComponent::AffectsPrimitive(const UPrimitiveComponent* primitive) const
{
    const ULightEnvironmentComponent* environment = primitive->LightEnvironment;
    if (environment && !environment->bEnabled)
        environment = nullptr;
    if (environment != LightEnvironment || !SharesLightingChannel(primitive->LightingChannels, LightingChannels) || !primitive->bAcceptsLights
        || (!primitive->bAcceptsDynamicLights && !HasStaticShadowing()))
        return 0;

    const UObject* const lightPackage = GetOutermost();
    const UObject* const primitivePackage = primitive->GetOutermost();
    // a level with lighting of its own takes no static light of another one
    constexpr DWORD PKG_SelfContainedLighting = 0x1000000;
    if (static_cast<const UPackage*>(primitivePackage)->PackageFlags & PKG_SelfContainedLighting && HasStaticShadowing() && lightPackage != primitivePackage)
        return 0;
    if (bOnlyAffectSameAndSpecifiedLevels && lightPackage->GetFName() != primitivePackage->GetFName()
        && OtherLevelsToAffect.FindItem(primitivePackage->GetFName()) == -1)
        return 0;

    if (bUseVolumes) {
        const FBoxSphereBounds& bounds = primitive->Bounds;
        for (INT i = 0; i < ExclusionConvexVolumes.Num(); i++)
            if (ExclusionConvexVolumes(i).IntersectBox(bounds.Origin, bounds.BoxExtent))
                return 0;
        UBOOL inside = !InclusionConvexVolumes.Num();
        for (INT i = 0; i < InclusionConvexVolumes.Num() && !inside; i++)
            inside = InclusionConvexVolumes(i).IntersectBox(bounds.Origin, bounds.BoxExtent);
        if (!inside)
            return 0;
    }
    return AffectsBounds(primitive->Bounds);
}

FBox ULightComponent::GetBoundingBox() const
{
    constexpr FLOAT halfWorld = 262144.f;
    FBox box;
    box.Min = MakeVector(-halfWorld, -halfWorld, -halfWorld);
    box.Max = MakeVector(halfWorld, halfWorld, halfWorld);
    box.IsValid = 1;
    return box;
}
FPlane ULightComponent::GetPosition() const
{
    FPlane position;
    position.X = position.Y = position.Z = 0.f;
    position.W = 1.f;
    return position;
}
FLinearColor MakeLinearColor(const FColor& color); // 8238a2c0
FLinearColor ULightComponent::GetDirectIntensity(const FVector&) const
{
    FLinearColor color = MakeLinearColor(LightColor);
    color.R *= Brightness;
    color.G *= Brightness;
    color.B *= Brightness;
    color.A *= Brightness;
    return color;
}

DWORD GetTypeHash(const ULightComponent* light) { return light ? light->Index : 0; }

static UBOOL IsSet(const FGuid& guid) { return guid.A || guid.B || guid.C || guid.D; }

// 8250db10
void ULightComponent::ValidateLightGUIDs()
{
    if (!IsSet(LightGuid))
        LightGuid = appCreateGuid();
    if (!IsSet(LightmapGuid))
        LightmapGuid = appCreateGuid();
}
// 8250da80: shadows and light maps that were made for the old ids no longer belong to it
void ULightComponent::UpdateLightGUIDs()
{
    LightGuid = appCreateGuid();
    LightmapGuid = appCreateGuid();
    MarkLightingRequiringRebuild();
}
// 8250eab8
void ULightComponent::PostDuplicate()
{
    UpdateLightGUIDs();
    bHasLightEverBeenBuiltIntoLightMap = 0;
}

// 8250ebd8
void ULightComponent::Attach()
{
    ValidateLightGUIDs();
    Super::Attach();
    if (!bEnabled)
        return;
    GetScene(this)->AddLight(this);
    if (UWorld* world = GetScene(this)->GetWorld())
        world->LightComponents.Add(this);
}
// 8250ec90
void ULightComponent::UpdateTransform()
{
    Super::UpdateTransform();
    GetScene(this)->RemoveLight(this);
    if (!bEnabled)
        return;
    GetScene(this)->AddLight(this);
    UWorld* world = GetScene(this)->GetWorld();
    if (world && !world->LightComponents.Contains(this))
        world->LightComponents.Add(this);
}
// 8250f170
void ULightComponent::Detach()
{
    Super::Detach();
    GetScene(this)->RemoveLight(this);
    if (UWorld* world = GetScene(this)->GetWorld())
        world->LightComponents.Remove(this);
}

// 8250de70
UBOOL ULightComponent::HasProjectedShadowing(const UPrimitiveComponent* primitive) const
{
    if (primitive->HasStaticShadowing())
        return CastShadows && CastStaticShadows;
    return CastShadows && CastDynamicShadows;
}
// 8250df30
UBOOL ULightComponent::UsesDirectLightMap(UBOOL bForceDirectLightMap) const
{
    return (UseDirectLightMap || bForceDirectLightMap) && (!Owner || Owner->bStatic) && !Function && !bForceDynamicLight;
}

// 8250f2d0: everything that has this light in its light map needs a new one
void ULightComponent::InvalidateLightmapData()
{
    if (!bHasLightEverBeenBuiltIntoLightMap)
        return;
    bHasLightEverBeenBuiltIntoLightMap = 0;
    for (FObjectIterator it(UPrimitiveComponent::StaticClass()); it; ++it) {
        auto* primitive = static_cast<UPrimitiveComponent*>(*it);
        if (primitive->bAttached && AffectsPrimitive(primitive) && UsesDirectLightMap(primitive->bForceDirectLightMap))
            primitive->InvalidateLightingCache();
    }
}
// 8250f270
void ULightComponent::InvalidateLightingCache()
{
    UpdateLightGUIDs();
    InvalidateLightmapData();
    FComponentReattachContext reattach(this);
}

// 8250e518
void ULightComponent::PostEditChange(UProperty* property)
{
    const FName name = property ? property->GetFName() : FName(NAME_None);
    const auto isOneOf = [&name](std::initializer_list<const TCHAR*> names) {
        for (const TCHAR* n : names)
            if (name == FName(n))
                return true;
        return false;
    };
    MinShadowResolution = MinShadowResolution < 0 ? 0 : MinShadowResolution;
    MaxShadowResolution = MaxShadowResolution < 0 ? 0 : MaxShadowResolution;
    if (ShadowProjectionTechnique == 2)
        ShadowProjectionTechnique = 0;
    if (Function)
        UseDirectLightMap = 0; // a light map cannot hold a light function

    if (name == NAME_None
        || isOneOf({TEXT("CastShadows"), TEXT("CastStaticShadows"), TEXT("CastDynamicShadows"), TEXT("bForceDynamicLight"), TEXT("UseDirectLightMap"),
            TEXT("BSP"), TEXT("Dynamic"), TEXT("Static")}))
        SetLightAffectsClassification();

    // these only change what is in the light maps, the static shadows stay
    if (name != NAME_None && isOneOf({TEXT("LightColor"), TEXT("Brightness"), TEXT("CastDynamicShadows"), TEXT("bEnabled")})) {
        LightmapGuid = appCreateGuid();
        InvalidateLightmapData();
        MarkLightingRequiringRebuild();
    } else
        InvalidateLightingCache();

    UpdateVolumes();
    Super::PostEditChange(property);
}

// 8250e910
void ULightComponent::UpdateVolumes()
{
    const auto collect = [this](TArray<ABrush*>& volumes, TArray<FConvexVolume>& convexVolumes) {
        convexVolumes.Empty();
        for (INT i = 0; i < volumes.Num(); i++) {
            ABrush* volume = volumes(i);
            if (!volume)
                continue;
            if (volume->GetOutermost() != GetOutermost())
                volumes(i) = nullptr; // a volume of another level can go away
            else if (volume->BrushComponent)
                volume->BrushComponent->GetConvexVolumes(convexVolumes);
        }
    };
    collect(ExclusionVolumes, ExclusionConvexVolumes);
    collect(InclusionVolumes, InclusionConvexVolumes);
}

// 8250ed98
void ULightComponent::execSetEnabled(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bSetEnabled);
    P_FINISH;
    if (bEnabled != static_cast<DWORD>(bSetEnabled)) {
        bEnabled = bSetEnabled;
        bDirty = 1;
    }
}
// 8250ee68
void ULightComponent::execSetLightProperties(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(FLOAT, newBrightness, Brightness);
    P_GET_OPTX(FColor, newLightColor, LightColor);
    P_GET_OPTX(ULightFunction*, newLightFunction, Function);
    P_FINISH;
    if (Brightness == newBrightness && !std::memcmp(&LightColor, &newLightColor, sizeof(FColor)) && Function == newLightFunction)
        return;
    Brightness = newBrightness;
    LightColor = newLightColor;
    Function = newLightFunction;
    if (bEnabled && bAttached) {
        GetScene(this)->RemoveLight(this);
        GetScene(this)->AddLight(this);
    }
}

static FVector LightOrigin(const ULightComponent* light) { return MatrixRow(light->LightToWorld, 3); }
static FVector LightDirection(const ULightComponent* light)
{
    const FMatrix& m = light->WorldToLight;
    return MakeVector(m.XPlane.Z, m.YPlane.Z, m.ZPlane.Z);
}
// 8250f020
void ULightComponent::execGetOrigin(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FVector*>(Result) = LightOrigin(this);
}
// 8250f0c8
void ULightComponent::execGetDirection(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FVector*>(Result) = LightDirection(this);
}

// 82531990
void UPointLightComponent::PostEditChange(UProperty* property)
{
    FalloffExponent = 0.0001f - FalloffExponent < 0.f ? FalloffExponent : 0.0001f;
    Super::PostEditChange(property);
}
// 82531670
void UPointLightComponent::SetParentToWorld(const FMatrix& parentToWorld)
{
    CachedParentToWorld = parentToWorld;
    SetTransformedToWorld();
}
// 825313a0
void UPointLightComponent::SetTransformedToWorld()
{
    FMatrix axes = MatrixIdentity;
    MatrixRow(axes, 0) = MakeVector(0.f, 0.f, 1.f);
    MatrixRow(axes, 2) = MakeVector(1.f, 0.f, 0.f);
    FMatrix translation = MatrixIdentity;
    MatrixRow(translation, 3) = Translation;
    LightToWorld = axes * translation * CachedParentToWorld;
    RemoveScaling(LightToWorld);
    WorldToLight = MatrixInverse(LightToWorld);
}
void UPointLightComponent::UpdatePreviewLightRadius()
{
    if (!PreviewLightRadius)
        return;
    PreviewLightRadius->SphereRadius = Radius;
    PreviewLightRadius->Translation = Translation;
}
// 825316b8
void UPointLightComponent::Attach()
{
    Super::Attach();
    SetTransformedToWorld();
    UpdatePreviewLightRadius();
}
// 82531730
void UPointLightComponent::UpdateTransform()
{
    Super::UpdateTransform();
    SetTransformedToWorld();
    UpdatePreviewLightRadius();
}
// 82531930
void UPointLightComponent::SetTranslation(FVector newTranslation)
{
    FComponentReattachContext reattach(this);
    Translation = newTranslation;
}
// 8229c9d0
void UPointLightComponent::execSetTranslation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newTranslation);
    P_FINISH;
    SetTranslation(newTranslation);
}
// 82531348
UBOOL UPointLightComponent::AffectsBounds(const FBoxSphereBounds& bounds) const
{
    const FLOAT reach = Radius + bounds.SphereRadius;
    const FVector delta = bounds.Origin - LightOrigin(this);
    return !(reach * reach < Dot(delta, delta));
}
// 825317d0
FBox UPointLightComponent::GetBoundingBox() const
{
    const FVector origin = LightOrigin(this), extent = MakeVector(Radius, Radius, Radius);
    FBox box;
    box.Min = origin - extent;
    box.Max = origin + extent;
    box.IsValid = 1;
    return box;
}
// 825317a8
FPlane UPointLightComponent::GetPosition() const
{
    FPlane position;
    static_cast<FVector&>(position) = LightOrigin(this);
    position.W = 1.f;
    return position;
}
static FLinearColor Scaled(FLinearColor color, FLOAT scale)
{
    color.R *= scale;
    color.G *= scale;
    color.B *= scale;
    color.A *= scale;
    return color;
}
// 82531860
FLinearColor UPointLightComponent::GetDirectIntensity(const FVector& point) const
{
    const FVector delta = (LightOrigin(this) - point) * (1.f / Radius);
    const FLOAT left = 1.f - Dot(delta, delta);
    return Scaled(Super::GetDirectIntensity(point), std::pow(left < 0.f ? 0.f : left, FalloffExponent));
}

// both angles of the cone from its axis, in radians. the outer one is always a bit wider.
static void GetConeAngles(const USpotLightComponent* light, FLOAT& inner, FLOAT& outer)
{
    constexpr FLOAT radians = 3.14159265f / 180.f, gap = 0.001f, widest = 89.f * radians + gap;
    const auto clamp = [](FLOAT x, FLOAT low, FLOAT high) { return low <= x ? (x < high ? x : high) : low; };
    inner = clamp(light->InnerConeAngle, 0.f, 89.f) * radians;
    outer = clamp(light->OuterConeAngle * radians, inner + gap, widest);
}
// 8253a7b0
void USpotLightComponent::Attach()
{
    Super::Attach();
    const auto update = [this](UDrawLightConeComponent* preview, FLOAT angle) {
        if (!preview)
            return;
        preview->ConeRadius = Radius;
        preview->ConeAngle = angle;
        preview->Translation = Translation;
    };
    update(PreviewInnerCone, InnerConeAngle);
    update(PreviewOuterCone, OuterConeAngle);
}
// 8253a5a0: a sphere against a cone. the cone is moved back so that its side is as far out as the sphere is big.
UBOOL USpotLightComponent::AffectsBounds(const FBoxSphereBounds& bounds) const
{
    const FLOAT reach = Radius + bounds.SphereRadius;
    const FVector origin = LightOrigin(this), direction = LightDirection(this);
    const FVector delta = bounds.Origin - origin;
    const FLOAT distanceSquared = Dot(delta, delta);
    if (!(distanceSquared <= reach * reach))
        return 0;

    FLOAT inner, outer;
    GetConeAngles(this, inner, outer);
    const FLOAT sine = std::sin(outer), cosine = std::cos(outer), radius = bounds.SphereRadius;
    const FVector shifted = bounds.Origin - (origin - direction * (radius / sine));
    const FLOAT along = Dot(direction, shifted);
    if (!(0.f < along) || !(Dot(shifted, shifted) * cosine * cosine <= along * along))
        return 0;

    // behind the tip only the distance to the tip counts
    const FLOAT behind = -Dot(direction, delta);
    if (behind <= 0.f || behind * behind < distanceSquared * sine * sine)
        return 1;
    return distanceSquared <= radius * radius;
}
// 8253a870
FLinearColor USpotLightComponent::GetDirectIntensity(const FVector& point) const
{
    FLOAT inner, outer;
    GetConeAngles(this, inner, outer);
    const FLOAT cosOuter = std::cos(outer), cosInner = std::cos(inner);
    const FVector toPoint = SafeNormal(point - LightOrigin(this));
    FLOAT falloff = (Dot(LightDirection(this), toPoint) - cosOuter) / (cosInner - cosOuter);
    falloff = 0.f <= falloff ? (1.f <= falloff ? 1.f : falloff) : 0.f;
    return Scaled(Super::GetDirectIntensity(point), falloff * falloff);
}

// 82515498
FPlane UDirectionalLightComponent::GetPosition() const
{
    FPlane position;
    static_cast<FVector&>(position) = -LightDirection(this) * TraceDistance;
    position.W = 0.f;
    return position;
}

// 82539900: light from everywhere has no shadows
void USkyLightComponent::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    CastShadows = 0;
}
// 825398d8
FPlane USkyLightComponent::GetPosition() const
{
    FPlane position;
    position.X = position.Y = 0.f;
    position.Z = 1.f;
    position.W = 0.f;
    return position;
}

// 82529ef8
void ALight::SetStaticLighting()
{
    LightComponent->Modify();
    LightComponent->LightAffectsClassification = LAC_StaticAffecting;
    LightComponent->CastShadows = 1;
    LightComponent->CastStaticShadows = 1;
    LightComponent->CastDynamicShadows = 0;
    LightComponent->bForceDynamicLight = 0;
    LightComponent->UseDirectLightMap = 1;
    FLightingChannelContainer channels{};
    channels.bInitialized = LightComponent->LightingChannels.bInitialized;
    channels.BSP = 1;
    channels.Static = 1;
    LightComponent->LightingChannels = channels;
}
// 82529fc8
void ALight::SetDynamicAndStaticLighting()
{
    LightComponent->Modify();
    LightComponent->LightAffectsClassification = LAC_DynamicAndStaticAffecting;
    LightComponent->CastShadows = 1;
    LightComponent->CastStaticShadows = 1;
    LightComponent->CastDynamicShadows = 1;
    LightComponent->bForceDynamicLight = 0;
    LightComponent->UseDirectLightMap = 0;
    FLightingChannelContainer channels{};
    channels.bInitialized = LightComponent->LightingChannels.bInitialized;
    channels.BSP = 1;
    channels.Static = 1;
    channels.Dynamic = 1;
    LightComponent->LightingChannels = channels;
}
// 8252a9a8: a light that can be switched off is not in the light map of the others
void ASpotLightToggleable::SetStaticLighting()
{
    Super::SetStaticLighting();
    LightComponent->UseDirectLightMap = 0;
}
void APointLightToggleable::SetStaticLighting()
{
    Super::SetStaticLighting();
    LightComponent->UseDirectLightMap = 0;
}
void ADirectionalLightToggleable::SetStaticLighting()
{
    Super::SetStaticLighting();
    LightComponent->UseDirectLightMap = 0;
}
// 82529de8
void ALight::PostEditMove(UBOOL bFinished)
{
    Super::PostEditMove(bFinished);
    LightComponent->InvalidateLightingCache();
}

// 82323470: grows with a drag to the positive side of any axis, shrinks otherwise
static void ScaleByDrag(FLOAT& value, const FVector& drag, FLOAT speed)
{
    if (!(drag.X > 0.f) && !(drag.Y > 0.f) && !(drag.Z > 0.f))
        speed = -speed;
    value = std::fmax(0.f, value + std::sqrt(drag.X * drag.X + drag.Y * drag.Y + drag.Z * drag.Z) * speed);
}
// 823234e0
void APointLight::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL, UBOOL, UBOOL)
{
    ScaleByDrag(Cast<UPointLightComponent>(LightComponent)->Radius, MakeVector(deltaScale.X * 500.f, deltaScale.Y * 500.f, deltaScale.Z * 500.f), 1.f);
    PostEditChange(nullptr);
}
// 82323578: with control the outer cone, with alt the inner one. the outer cone is never the smaller
void ASpotLight::EditorApplyScale(const FVector& deltaScale, const FMatrix&, const FVector*, UBOOL bAltDown, UBOOL, UBOOL bCtrlDown)
{
    USpotLightComponent* const light = Cast<USpotLightComponent>(LightComponent);
    const FVector drag = MakeVector(deltaScale.X * 500.f, deltaScale.Y * 500.f, deltaScale.Z * 500.f);
    if (bCtrlDown) {
        ScaleByDrag(light->OuterConeAngle, drag, 0.01f);
        light->OuterConeAngle = std::fmin(89.f, light->OuterConeAngle);
        light->InnerConeAngle = std::fmin(light->OuterConeAngle, light->InnerConeAngle);
    } else if (bAltDown) {
        ScaleByDrag(light->InnerConeAngle, drag, 0.01f);
        light->InnerConeAngle = std::fmin(89.f, light->InnerConeAngle);
        light->OuterConeAngle = std::fmax(light->OuterConeAngle, light->InnerConeAngle);
    } else {
        ScaleByDrag(light->Radius, drag, 1.f);
    }
    PostEditChange(nullptr);
}
