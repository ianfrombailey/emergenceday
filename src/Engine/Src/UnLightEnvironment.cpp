// light environments: the lights around an actor boiled down to a point light, a sky light and a light that only throws the shadow.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include "Decomp.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnMath.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnParticle.h"
#include "UnWorld.h"

FLinearColor MakeLinearColor(const FColor& color); // 8238a2c0

namespace {
constexpr INT NumSHBasis = 4;

// a function over all directions as weights of the first two bands of spherical harmonics
struct FSHVector {
    FLOAT V[NumSHBasis] = {};
};
FLOAT Dot(const FSHVector& a, const FSHVector& b) { return a.V[3] * b.V[3] + a.V[2] * b.V[2] + a.V[0] * b.V[0] + a.V[1] * b.V[1]; }
FSHVector operator*(const FSHVector& a, FLOAT scale) { return {{a.V[0] * scale, a.V[1] * scale, a.V[2] * scale, a.V[3] * scale}}; }
FSHVector operator+(const FSHVector& a, const FSHVector& b) { return {{a.V[0] + b.V[0], a.V[1] + b.V[1], a.V[2] + b.V[2], a.V[3] + b.V[3]}}; }
FSHVector operator-(const FSHVector& a, const FSHVector& b) { return {{a.V[0] - b.V[0], a.V[1] - b.V[1], a.V[2] - b.V[2], a.V[3] - b.V[3]}}; }

struct FSHVectorRGB {
    FSHVector R, G, B;
};
// 825263d8
FSHVectorRGB operator+(const FSHVectorRGB& a, const FSHVectorRGB& b) { return {a.R + b.R, a.G + b.G, a.B + b.B}; }
// 82526690
FSHVectorRGB operator-(const FSHVectorRGB& a, const FSHVectorRGB& b) { return {a.R - b.R, a.G - b.G, a.B - b.B}; }
// 82526550
FSHVectorRGB operator*(const FSHVectorRGB& a, FLOAT scale) { return {a.R * scale, a.G * scale, a.B * scale}; }
FSHVectorRGB operator*(const FSHVector& a, const FLinearColor& color) { return {a * color.R, a * color.G, a * color.B}; }
// 82526808
FLinearColor Dot(const FSHVectorRGB& a, const FSHVector& b) { return {Dot(a.R, b), Dot(a.G, b), Dot(a.B, b), 1.f}; }
// 825268b8
FSHVector GetLuminance(const FSHVectorRGB& a) { return a.R * 0.3f + a.G * 0.59f + a.B * 0.11f; }

// 825c4430
INT Factorial(INT n) { return n == 0 ? 1 : n * Factorial(n - 1); }

// 825c4488
struct FSHTables {
    FLOAT Normalization[NumSHBasis];
    FSHTables()
    {
        INT index = 0;
        for (INT l = 0; index < NumSHBasis; l++)
            for (INT m = -l; m <= l; m++, index++) {
                const INT order = m < 0 ? -m : m;
                const FLOAT ratio = static_cast<FLOAT>(Factorial(l - order)) / static_cast<FLOAT>(Factorial(l + order));
                Normalization[index] = std::sqrt(ratio * (static_cast<FLOAT>(2 * l + 1) * 0.0795774683f));
                if (m)
                    Normalization[index] *= std::sqrt(2.f);
            }
    }
};
const FSHTables GSHTables;

// 825c45f8, for a unit vector
FSHVector SHBasisFunction(const FVector& v)
{
    const FLOAT phi = static_cast<FLOAT>(std::atan2(static_cast<DOUBLE>(v.Y), static_cast<DOUBLE>(v.X)));
    const INT angle = static_cast<INT>(phi * 65536.f * 0.15915494309189535);
    // a vertical unit vector can be a rounding step longer than 1.
    const FLOAT across = -std::sqrt(std::max(-(v.Z * v.Z - 1.f), 0.f));
    FSHVector result;
    result.V[0] = GSHTables.Normalization[0];
    result.V[1] = GSHTables.Normalization[1] * GMath.SinTab(angle) * across;
    result.V[2] = GSHTables.Normalization[2] * v.Z;
    result.V[3] = GSHTables.Normalization[3] * GMath.SinTab(angle + 16384) * across;
    return result;
}

// 82523708: a unit light from a direction
FSHVector SHDirectional(const FVector& direction)
{
    const FLOAT square = direction.Z * direction.Z + direction.X * direction.X + direction.Y * direction.Y;
    FVector unit = {};
    if (square == 1.f)
        unit = direction;
    else if (square >= 1e-8f)
        unit = direction * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(square)));
    const FSHVector v = SHBasisFunction(unit);
    return v * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(Dot(v, v))));
}

// the light of the upper and of the lower half of a sky, and of both
struct FSkyBasis {
    FSHVector Upper;   // 82c0d64c
    FSHVector Lower;   // 82c0d65c
    FSHVector Ambient; // 82c0d66c
};
// 82523880
const FSkyBasis& GetSkyBasis()
{
    static const FSkyBasis basis = [] {
        FSkyBasis b;
        for (INT i = 0; i < 1024; i++) {
            const FVector direction = VRand();
            const FSHVector v = SHBasisFunction(direction);
            FSHVector& half = direction.Z > 0.f ? b.Upper : b.Lower;
            half = half + v;
        }
        b.Upper = b.Upper * (1.f / Dot(b.Upper, SHDirectional(FVector{0.f, 0.f, 1.f})));
        b.Lower = b.Lower * (1.f / Dot(b.Lower, SHDirectional(FVector{0.f, 0.f, -1.f})));
        b.Ambient = b.Upper + b.Lower;
        return b;
    }();
    return basis;
}

FLOAT AtLeastZero(FLOAT value) { return value >= 0.f ? value : 0.f; }
FLOAT AtMostOne(FLOAT value) { return 1.f - value >= 0.f ? value : 1.f; }
FLOAT AtLeastSmall(FLOAT value) { return value - 1e-5f >= 0.f ? value : 1e-5f; }

// 82523660: the biggest part of the color goes into the brightness
void SetColorAndBrightness(const FLinearColor& light, FColor& color, FLOAT& brightness)
{
    const FLOAT biggest = std::max(light.R, std::max(light.G, light.B));
    const FLOAT scale = 1.f / biggest;
    color = MakeColor(FLinearColor{light.R * scale, light.G * scale, light.B * scale, light.A * scale});
    brightness = biggest;
}

// 82523bd8: takes what a sky light can give out of the light
void ExtractSkyLight(FSHVectorRGB& light, FLinearColor& color, UBOOL bLower, UBOOL bUpper)
{
    const FSHVector luminance = GetLuminance(light);
    FLOAT z = -luminance.V[2];
    if (!bLower)
        z = AtLeastZero(z);
    if (!bUpper)
        z = z >= 0.f ? 0.f : z;
    const FLinearColor found = Dot(light, SHDirectional(FVector{luminance.V[3], luminance.V[1], z}));
    const FLinearColor sky = {AtLeastZero(found.R), AtLeastZero(found.G), AtLeastZero(found.B), found.A};
    if (!(sky.R > 0.f || sky.G > 0.f || sky.B > 0.f))
        return;
    color.R += sky.R;
    color.G += sky.G;
    color.B += sky.B;
    color.A += sky.A;
    if (bLower)
        light = light - GetSkyBasis().Lower * sky;
    if (bUpper)
        light = light - GetSkyBasis().Upper * sky;
}

// 82524028
void AddSkyLight(const USkyLightComponent* sky, FSHVectorRGB& light)
{
    light = light + GetSkyBasis().Upper * MakeLinearColor(sky->LightColor) * sky->Brightness;
    light = light + GetSkyBasis().Lower * MakeLinearColor(sky->LowerColor) * sky->LowerBrightness;
}
} // namespace

// what a light environment component knows of its actor and the lights around it
class FDynamicLightEnvironmentState {
public:
    explicit FDynamicLightEnvironmentState(UDynamicLightEnvironmentComponent* component) : Component(component) { GetSkyBasis(); } // 825243c8

    void UpdateEnvironment(FLOAT deltaTime);
    void CreateEnvironmentLights();
    void Tick(FLOAT deltaTime);

private:
    struct FLightVisibility {
        UBOOL bVisible = 0;     // one bit each on the console
        UBOOL bInitialized = 0;
        FLOAT LastUpdateTime = 0.f;
        FVector LastOwnerPosition = {};
    };

    // what the lights that are there were made from
    struct FMadeFrom {
        FSHVectorRGB Light, Shadow;
        FBoxSphereBounds Bounds = {};
        FLightingChannelContainer Channels = {};
    };

    UBOOL IsLightVisible(const ULightComponent* light);
    UBOOL AreLightsStillRight() const;
    void CreateDominantLight(FSHVectorRGB& light, UBOOL bAddLight, UBOOL bCastShadows);
    template <class T> T* AllocateLight();

    UDynamicLightEnvironmentComponent* Component;          // 0x00
    FBoxSphereBounds OwnerBounds = {};                     // 0x04
    FLightingChannelContainer OwnerLightingChannels = {};  // 0x20
    FLOAT LastUpdateTime = 0.f;                            // 0x24
    TMap<FGuid, FLightVisibility> LightVisibility;         // 0x28
    TArray<ULightComponent*> UnusedLights;                 // 0x3c
    FSHVectorRGB StaticEnvironment;                        // 0x48, follows the static lights slowly
    FSHVectorRGB DynamicEnvironment;                       // 0x78
    FSHVectorRGB ShadowEnvironment;                        // 0xa8
    FMadeFrom MadeFrom;                                    // the port's own
    UBOOL bHasLight = 0;                                   // the port's own: updated once
};

static FDynamicLightEnvironmentState* GetState(const UDynamicLightEnvironmentComponent* component)
{
    return static_cast<FDynamicLightEnvironmentState*>(component->State);
}

// 82525878: a line from the actor to the light, not more often than the component asks for
UBOOL FDynamicLightEnvironmentState::IsLightVisible(const ULightComponent* light)
{
    if (!light->CastShadows || !light->CastStaticShadows)
        return 1;
    FLightVisibility* visibility = LightVisibility.Find(light->LightGuid); // 82525f38
    if (!visibility) {
        LightVisibility.Set(light->LightGuid, FLightVisibility()); // 82525e18
        visibility = LightVisibility.Find(light->LightGuid);
    }
    const FVector& position = OwnerBounds.Origin;
    const FVector& last = visibility->LastOwnerPosition;
    const UBOOL bMoved = !(position.X == last.X && position.Y == last.Y && position.Z == last.Z);
    const UBOOL bUpdate = bMoved && GWorld->GetTimeSeconds() > Component->LightVisibilityRefreshTime + visibility->LastUpdateTime;
    if (!GIsGame || !visibility->bInitialized || bUpdate) {
        visibility->bInitialized = 1;
        const FPlane lightPosition = light->GetPosition();
        const FVector start = position + (lightPosition - position * lightPosition.W);
        FCheckResult hit;
        visibility->bVisible = GWorld->SingleLineCheck(hit, nullptr, position, start, 0x2397, FVector{}, const_cast<ULightComponent*>(light));
        visibility->LastUpdateTime = GWorld->GetTimeSeconds();
        visibility->LastOwnerPosition = position;
    }
    return visibility->bVisible;
}

// 825244f8
void FDynamicLightEnvironmentState::UpdateEnvironment(FLOAT deltaTime)
{
    AActor* owner = Component->Owner;
    if (!owner->bDeleteMe && !owner->HasAnyFlags(RF_PendingKill) && !owner->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
        owner->UpdateComponents(0);

    OwnerBounds.Origin = Component->Owner->Location;
    OwnerBounds.BoxExtent = {};
    OwnerBounds.SphereRadius = 50.f;
    OwnerLightingChannels = {};
    OwnerLightingChannels.bInitialized = 1;
    for (INT i = 0; i < Component->Owner->Components.Num(); i++) {
        const UPrimitiveComponent* primitive = Cast<UPrimitiveComponent>(Component->Owner->Components(i));
        if (!primitive || primitive->LightEnvironment != Component)
            continue;
        OwnerBounds = UnionBounds(OwnerBounds, primitive->Bounds);
        reinterpret_cast<DWORD&>(OwnerLightingChannels) |= reinterpret_cast<const DWORD&>(primitive->LightingChannels);
    }

    FSHVectorRGB staticLight, dynamicLight, shadowLight;
    GWorld->LightComponents.ForEach([&](ULightComponent* light) {
        if (light->LightEnvironment)
            return;
        FLightingChannelContainer channels = light->LightingChannels;
        channels.Dynamic = 0;
        if (channels.CompositeDynamic) {
            channels.CompositeDynamic = 0;
            channels.Dynamic = 1;
        }
        channels.bInitialized = 0;
        if (!(reinterpret_cast<const DWORD&>(channels) & reinterpret_cast<const DWORD&>(OwnerLightingChannels)))
            return;
        if (!light->AffectsBounds(OwnerBounds) || !light->bEnabled)
            return;
        FSHVectorRGB& target = light->HasStaticShadowing() ? staticLight : dynamicLight;
        if (const USkyLightComponent* sky = Cast<USkyLightComponent>(light)) {
            AddSkyLight(sky, target);
            if (light->bCastCompositeShadow)
                AddSkyLight(sky, shadowLight);
            return;
        }
        const FPlane position = light->GetPosition();
        const FVector direction = position - OwnerBounds.Origin * position.W;
        if (!IsLightVisible(light))
            return;
        const FSHVectorRGB part = SHDirectional(direction) * light->GetDirectIntensity(OwnerBounds.Origin);
        target = target + part;
        if (light->bCastCompositeShadow)
            shadowLight = shadowLight + part;
    });

    shadowLight = shadowLight + SHDirectional(Component->AmbientShadowSourceDirection) * Component->AmbientShadowColor;

    FLOAT alpha = deltaTime / Component->EnvironmentTransitionTime;
    alpha = alpha >= 0.f ? (alpha < 1.f ? alpha : 1.f) : 0.f;
    // the first light is taken whole: from nothing the console's actor comes out of the black over the transition time, seen as a
    // black player after a loaded checkpoint
    if (!bHasLight)
        alpha = 1.f;
    bHasLight = 1;
    StaticEnvironment = StaticEnvironment * (1.f - alpha) + staticLight * alpha;
    ShadowEnvironment = ShadowEnvironment * (1.f - alpha) + shadowLight * alpha;
    DynamicEnvironment = dynamicLight;
}

// 825261f8, 825262e8: a light of the last time or a new one
template <class T> T* FDynamicLightEnvironmentState::AllocateLight()
{
    for (INT i = 0; i < UnusedLights.Num(); i++)
        if (T* light = Cast<T>(UnusedLights(i))) {
            UnusedLights.Remove(i);
            return light;
        }
    return static_cast<T*>(UObject::StaticConstructObject(T::StaticClass(), Component));
}

// 82524e78: a point light for the direction most of the light comes from. what it gives is taken out of the rest.
void FDynamicLightEnvironmentState::CreateDominantLight(FSHVectorRGB& light, UBOOL bAddLight, UBOOL bCastShadows)
{
    const FSHVector luminance = GetLuminance(light);
    const FVector direction = {-luminance.V[3], -luminance.V[1], luminance.V[2]};
    const FLOAT square = direction.X * direction.X + (direction.Y * direction.Y + direction.Z * direction.Z);
    if (square < 1e-5f)
        return;
    const FSHVector basis = SHDirectional(direction);
    const FLinearColor found = Dot(light, basis);
    const FLinearColor color = {AtLeastZero(found.R), AtLeastZero(found.G), AtLeastZero(found.B), found.A};
    if (!(color.R > 0.f || color.G > 0.f || color.B > 0.f))
        return;
    light = light - basis * color;

    UPointLightComponent* point = AllocateLight<UPointLightComponent>();
    FVector unit = {};
    if (square == 1.f)
        unit = direction;
    else if (square >= 1e-8f)
        unit = direction * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(square)));
    point->LightingChannels = OwnerLightingChannels;
    point->LightEnvironment = Component;
    point->Radius = OwnerBounds.SphereRadius * 4.f;
    const FVector position = OwnerBounds.Origin + unit * OwnerBounds.SphereRadius * 2.f;
    if (bAddLight) {
        // the falloff at the middle of the actor is taken out again
        const FVector offset = (position - OwnerBounds.Origin) * (1.f / point->Radius);
        const FLOAT base = AtLeastZero(1.f - (offset.X * offset.X + offset.Y * offset.Y + offset.Z * offset.Z));
        const FLOAT scale = 1.f / static_cast<FLOAT>(std::pow(static_cast<DOUBLE>(base), static_cast<DOUBLE>(point->FalloffExponent)));
        SetColorAndBrightness(FLinearColor{scale * color.R, scale * color.G, scale * color.B, scale * color.A}, point->LightColor, point->Brightness);
    } else
        point->Brightness = 0.f;
    point->CastShadows = bCastShadows & 1;
    if (bCastShadows) {
        point->LightShadowMode = LightShadow_Modulate;
        point->ShadowFalloffExponent = 1.f / 3.f;
        // the shadow leaves the light that does not come from this direction
        const FLinearColor rest = Dot(light, GetSkyBasis().Ambient);
        const FLOAT r = AtLeastZero(rest.R), g = AtLeastZero(rest.G), b = AtLeastZero(rest.B);
        point->ModShadowColor.R = AtMostOne(r / AtLeastSmall(r + color.R));
        point->ModShadowColor.G = AtMostOne(g / AtLeastSmall(g + color.G));
        point->ModShadowColor.B = AtMostOne(b / AtLeastSmall(b + color.B));
    }
    FMatrix parentToWorld = MatrixIdentity;
    parentToWorld.WPlane.X = position.X;
    parentToWorld.WPlane.Y = position.Y;
    parentToWorld.WPlane.Z = position.Z;
    point->ConditionalAttach(Component->Scene, nullptr, parentToWorld);
    Component->Lights.AddItem(point);
}

// 82525378
void FDynamicLightEnvironmentState::CreateEnvironmentLights()
{
    FSHVectorRGB light = StaticEnvironment + DynamicEnvironment;
    MadeFrom = {light, ShadowEnvironment, OwnerBounds, OwnerLightingChannels};
    UnusedLights = Component->Lights;
    for (INT i = 0; i < Component->Lights.Num(); i++)
        Component->Lights(i)->ConditionalDetach();
    Component->Lights.Empty(Component->Lights.Num());

    FLinearColor upper = {0.f, 0.f, 0.f, 1.f}, lower = {0.f, 0.f, 0.f, 1.f};
    ExtractSkyLight(light, upper, 0, 1);
    ExtractSkyLight(light, lower, 1, 0);
    CreateDominantLight(light, 1, 0);
    FSHVectorRGB shadow = ShadowEnvironment;
    CreateDominantLight(shadow, 0, 1);

    const FLinearColor rest = Dot(light, GetSkyBasis().Ambient);
    upper = {rest.R + upper.R, rest.G + upper.G, rest.B + upper.B, rest.A + upper.A};
    lower = {rest.R + lower.R, rest.G + lower.G, rest.B + lower.B, rest.A + lower.A};
#if defined(__vita__)
    // dev aid: EDAY_WATCH_CONSTANTS=3 logs the light an actor is given, each actor every five seconds
    static const bool watch = std::getenv("EDAY_WATCH_CONSTANTS") && std::atoi(std::getenv("EDAY_WATCH_CONSTANTS")) == 3;
    if (watch) {
        static std::map<const void*, DOUBLE> told;
        DOUBLE& at = told[Component];
        if (const DOUBLE now = appSeconds(); now - at >= 5.) {
            at = now;
            const FSHVectorRGB whole = StaticEnvironment + DynamicEnvironment;
            const FLinearColor all = Dot(whole, GetSkyBasis().Ambient);
            GLog->Logf(TEXT("light environment of %s: all of it %g %g %g; upper %g %g %g, lower %g %g %g, of these the rest %g %g %g"),
                         Component->Owner ? *Component->Owner->GetName() : TEXT("nobody"), DOUBLE(all.R), DOUBLE(all.G), DOUBLE(all.B), DOUBLE(upper.R), DOUBLE(upper.G), DOUBLE(upper.B),
                         DOUBLE(lower.R), DOUBLE(lower.G), DOUBLE(lower.B), DOUBLE(rest.R), DOUBLE(rest.G), DOUBLE(rest.B));
        }
    }
#endif

    USkyLightComponent* sky = AllocateLight<USkyLightComponent>();
    sky->LightingChannels = OwnerLightingChannels;
    sky->LightEnvironment = Component;
    SetColorAndBrightness(upper, sky->LightColor, sky->Brightness);
    SetColorAndBrightness(lower, sky->LowerColor, sky->LowerBrightness);
    sky->ConditionalAttach(Component->Scene, nullptr, MatrixIdentity);
    Component->Lights.AddItem(sky);
}

// whether two lights differ by less than the eye or the lights' 8-bit colours tell
static UBOOL IsSameLight(const FSHVectorRGB& a, const FSHVectorRGB& b)
{
    const FSHVector* const now[] = {&a.R, &a.G, &a.B};
    const FSHVector* const then[] = {&b.R, &b.G, &b.B};
    FLOAT most = 0.f, apart = 0.f;
    for (INT c = 0; c < 3; c++)
        for (INT i = 0; i < 4; i++) {
            most = std::max(most, std::fabs(then[c]->V[i]));
            apart = std::max(apart, std::fabs(now[c]->V[i] - then[c]->V[i]));
        }
    return apart <= most * (1.f / 512.f);
}

// the console makes the three lights again each tick, for an actor that stands still too. each time the scene takes them out,
// puts them in and pairs them with the actor's meshes again
UBOOL FDynamicLightEnvironmentState::AreLightsStillRight() const
{
    static const bool off = std::getenv("EDAY_LIGHTS_EACH_TICK") != nullptr;
    if (off || !GIsGame || !Component->Lights.Num())
        return 0;
    const FVector moved = OwnerBounds.Origin - MadeFrom.Bounds.Origin;
    const FLOAT radius = MadeFrom.Bounds.SphereRadius, far = radius * 0.02f;
    return !std::memcmp(&OwnerLightingChannels, &MadeFrom.Channels, sizeof(OwnerLightingChannels))
        && moved.X * moved.X + moved.Y * moved.Y + moved.Z * moved.Z <= far * far && std::fabs(OwnerBounds.SphereRadius - radius) <= far
        && IsSameLight(StaticEnvironment + DynamicEnvironment, MadeFrom.Light) && IsSameLight(ShadowEnvironment, MadeFrom.Shadow);
}

// in 82525b60: an actor nobody sees waits longer
void FDynamicLightEnvironmentState::Tick(FLOAT deltaTime)
{
    const FLOAT time = GWorld->GetTimeSeconds();
    if (time - Component->Owner->LastRenderTime >= 1.f && time - LastUpdateTime <= Component->InvisibleUpdateTime)
        return;
    LastUpdateTime = time;
    UpdateEnvironment(deltaTime);
    const UBOOL bKeep = AreLightsStillRight();
    static DWORD made, kept;
    bKeep ? kept++ : made++;
    if (made + kept == 6000) {
        std::fprintf(stderr, "light environments: of 6000 updates %u made their lights again, %u kept them\n", static_cast<unsigned>(made),
                     static_cast<unsigned>(kept));
        made = kept = 0;
    }
    if (!bKeep)
        CreateEnvironmentLights();
}

// 82525ae0
void UDynamicLightEnvironmentComponent::FinishDestroy()
{
    Super::FinishDestroy();
    delete GetState(this);
    State = nullptr;
}
// 82525b60
void UDynamicLightEnvironmentComponent::Tick(FLOAT deltaTime)
{
    if (bEnabled)
        GetState(this)->Tick(deltaTime);
}
// 82525bf8
void UDynamicLightEnvironmentComponent::Attach()
{
    Super::Attach();
    if (!bEnabled)
        return;
    if (!State)
        State = new FDynamicLightEnvironmentState(this);
    if (!GIsGame)
        GetState(this)->UpdateEnvironment(3.402823466e+38f);
    GetState(this)->CreateEnvironmentLights();
}
// 82525cb8
void UDynamicLightEnvironmentComponent::UpdateTransform()
{
    Super::UpdateTransform();
    if (!bEnabled || GIsGame)
        return;
    GetState(this)->UpdateEnvironment(3.402823466e+38f);
    GetState(this)->CreateEnvironmentLights();
}
// 82525d18
void UDynamicLightEnvironmentComponent::Detach()
{
    Super::Detach();
    for (INT i = 0; i < Lights.Num(); i++)
        Lights(i)->ConditionalDetach();
    Lights.Empty();
}
