// components that only draw a shape: arrows, spheres, cones, frustums, quads and sprites. mostly for the editor.
#include <algorithm>
#include <cmath>

#include "UnAnim.h"
#include "UnClass.h"
#include "UnMatrix.h"
#include "UnNavigation.h"
#include "UnParticle.h"
#include "UnParticleRender.h"
#include "UnScene.h"
#include "UnTextureResource.h"
#include "UnWorld.h"

namespace {

constexpr QWORD SHOW_LightRadius = QWORD(1) << 3;
constexpr QWORD SHOW_AudioRadius = QWORD(1) << 4;
constexpr QWORD SHOW_Sprites = QWORD(1) << 9;
constexpr QWORD SHOW_LevelColoration = QWORD(1) << 10;
constexpr QWORD SHOW_PropertyColoration = QWORD(1) << 19;
constexpr QWORD SHOW_CamFrustums = QWORD(1) << 56;

constexpr FLOAT DegreesToRadians = 0.01745329f;

constexpr FColor White{255, 255, 255, 255};
constexpr FColor Red{0, 0, 255, 255};
constexpr FColor SelectedSprite{128, 230, 128, 255};
constexpr FColor CameraColor{255, 200, 150, 255};

FBoxSphereBounds CenteredBounds(const FVector& origin, FLOAT size) { return {origin, MakeVector(size, size, size), size}; }

FMatrix WithoutScaling(FMatrix m)
{
    RemoveScaling(m);
    return m;
}

// two rings of four corners and the lines between them
void DrawWireFrustum(FPrimitiveDrawInterface* pdi, const FVector (&nearCorners)[4], const FVector (&farCorners)[4], const FColor& color,
                     BYTE depthPriority)
{
    const FLinearColor lineColor = MakeLinearColor(color);
    for (INT i = 0; i < 4; i++)
        pdi->DrawLine(nearCorners[i], nearCorners[(i + 1) % 4], lineColor, depthPriority);
    for (INT i = 0; i < 4; i++)
        pdi->DrawLine(farCorners[i], farCorners[(i + 1) % 4], lineColor, depthPriority);
    for (INT i = 0; i < 4; i++)
        pdi->DrawLine(nearCorners[i], farCorners[i], lineColor, depthPriority);
}

struct FArrowSceneProxy final : FPrimitiveSceneProxy {
    // 82400a68
    explicit FArrowSceneProxy(const UArrowComponent* component)
        : FPrimitiveSceneProxy(component), LocalToWorld(component->LocalToWorld), Color(component->ArrowColor), Size(component->ArrowSize)
    {
        constexpr FLOAT ArrowScale = 16.f;
        for (INT i = 0; i < 3; i++) {
            FPlane& row = (&LocalToWorld.XPlane)[i];
            row.X *= ArrowScale;
            row.Y *= ArrowScale;
            row.Z *= ArrowScale;
            row.W *= ArrowScale;
        }
    }
    // 82400c30
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override
    {
        if (depthPriorityGroup == GetDepthPriorityGroup(view))
            DrawDirectionalArrow(pdi, LocalToWorld, Color, Size * 3.f, 1.f, depthPriorityGroup);
    }
    // 82400c90
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override
    {
        FPrimitiveViewRelevance relevance;
        relevance.bDynamicRelevance = IsShown(view);
        relevance.SetDPG(GetDepthPriorityGroup(view), 1);
        return relevance;
    }
    DWORD GetMemoryFootprint() const override { return sizeof(*this) + Owners.Num() * sizeof(AActor*); }

private:
    FMatrix LocalToWorld; // 0x30
    FColor Color;         // 0x70
    FLOAT Size;           // 0x74
};

struct FWireSphereSceneProxy : FPrimitiveSceneProxy {
    FWireSphereSceneProxy(const UDrawSphereComponent* component, const FMatrix& localToWorld)
        : FPrimitiveSceneProxy(component), bDrawWireSphere(component->bDrawWireSphere), bDrawLitSphere(component->bDrawLitSphere),
          Color(component->SphereColor), Radius(component->SphereRadius), Sides(component->SphereSides), LocalToWorld(localToWorld)
    {
    }
    // 82400ef0, for lights 825233e0 and for sounds 822e7210
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override
    {
        if (!bDrawWireSphere)
            return;
        const FVector& origin = LocalToWorld.WPlane;
        DrawWireCircle(pdi, origin, LocalToWorld.XPlane, LocalToWorld.YPlane, Color, Radius, Sides, SDPG_World);
        DrawWireCircle(pdi, origin, LocalToWorld.XPlane, LocalToWorld.ZPlane, Color, Radius, Sides, SDPG_World);
        DrawWireCircle(pdi, origin, LocalToWorld.YPlane, LocalToWorld.ZPlane, Color, Radius, Sides, SDPG_World);
    }
    // 82401078
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override { return MakeRelevance(view, bDrawWireSphere || bDrawLitSphere); }
    DWORD GetMemoryFootprint() const override { return sizeof(*this) + Owners.Num() * sizeof(AActor*); }

protected:
    FPrimitiveViewRelevance MakeRelevance(const FSceneView* view, UBOOL bVisible) const
    {
        FPrimitiveViewRelevance relevance;
        relevance.bDynamicRelevance = IsShown(view) && bVisible;
        relevance.bWorldDPG = 1;
        return relevance;
    }

    UBOOL bDrawWireSphere; // 0x28
    UBOOL bDrawLitSphere;  // 0x2c
    FColor Color;
    FLOAT Radius;
    INT Sides;
    FMatrix LocalToWorld;
};

struct FLightRadiusSceneProxy final : FWireSphereSceneProxy {
    using FWireSphereSceneProxy::FWireSphereSceneProxy;
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override
    {
        return MakeRelevance(view, (view->Family->ShowFlags & SHOW_LightRadius) != 0);
    }
};

struct FSoundRadiusSceneProxy final : FWireSphereSceneProxy {
    // 822e7100: as far as the sound can be heard
    FSoundRadiusSceneProxy(const UDrawSoundRadiusComponent* component, const FMatrix& localToWorld)
        : FWireSphereSceneProxy(component, localToWorld)
    {
        Radius = 0.f;
        UObject* const distribution = static_cast<AAmbientSoundSimple*>(component->Owner)->AmbientProperties->MaxRadius.Distribution;
        if (const UDistributionFloatUniform* const uniform = Cast<UDistributionFloatUniform>(distribution))
            Radius = uniform->Max;
        else if (const UDistributionFloatConstant* const constant = Cast<UDistributionFloatConstant>(distribution))
            Radius = constant->Constant;
        else
            return;
        bHasRadius = 1;
    }
    // 822e7398
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override
    {
        return MakeRelevance(view, bHasRadius && (view->Family->ShowFlags & SHOW_AudioRadius) && (bDrawWireSphere || bDrawLitSphere));
    }

private:
    UBOOL bHasRadius = 0; // 0x30
};

struct FConeSceneProxy final : FPrimitiveSceneProxy {
    // 824011c0
    FConeSceneProxy(const UDrawConeComponent* component, const FMatrix& localToWorld)
        : FPrimitiveSceneProxy(component), Color(MakeLinearColor(component->ConeColor)), Sides(component->ConeSides),
          Radius(component->ConeRadius), Angle(component->ConeAngle), LocalToWorld(localToWorld)
    {
    }
    // 82401228
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override
    {
        constexpr FLOAT MinAngle = 0.001f, MaxAngle = 1.554343f; // 89 degrees and a bit
        const FLOAT angle = std::clamp(Angle * DegreesToRadians, MinAngle, MaxAngle);
        const FLOAT sinAngle = std::sin(angle), cosAngle = std::cos(angle);
        TArray<FVector> rim;
        for (INT i = 0; i < Sides; i++) {
            const FLOAT theta = static_cast<FLOAT>(i * 6.283185307179586 / Sides);
            const FVector local =
                MakeVector(Radius * cosAngle, std::cos(theta) * Radius * sinAngle, std::sin(theta) * sinAngle * Radius);
            rim.AddItem(TransformPoint(LocalToWorld, local));
        }
        const INT count = rim.Num();
        for (INT i = 0; i < count; i++)
            pdi->DrawLine(LocalToWorld.WPlane, rim(i), Color, SDPG_World);
        for (INT i = 0; i < count - 1; i++)
            pdi->DrawLine(rim(i), rim(i + 1), Color, SDPG_World);
        if (count > 0)
            pdi->DrawLine(rim(count - 1), rim(0), Color, SDPG_World);
    }
    // 82401588
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override
    {
        FPrimitiveViewRelevance relevance;
        relevance.bDynamicRelevance = IsShown(view) && (view->Family->ShowFlags & SHOW_LightRadius);
        relevance.bWorldDPG = 1;
        return relevance;
    }
    // 82401608
    DWORD GetMemoryFootprint() const override { return sizeof(*this) + Owners.Num() * sizeof(AActor*); }

private:
    FLinearColor Color;   // 0x28
    INT Sides;            // 0x38
    FLOAT Radius;         // 0x3c
    FLOAT Angle;          // 0x40
    FMatrix LocalToWorld; // 0x50
};

struct FCameraConeSceneProxy final : FPrimitiveSceneProxy {
    FCameraConeSceneProxy(const UCameraConeComponent* component, const FMatrix& localToWorld)
        : FPrimitiveSceneProxy(component), LocalToWorld(localToWorld)
    {
    }
    // 824018a8
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override
    {
        FVector nearCorners[4], farCorners[4];
        MakeRing(nearCorners, 24.f, 32.f);
        MakeRing(farCorners, 128.f, 64.f);
        DrawWireFrustum(pdi, nearCorners, farCorners, CameraColor, SDPG_World);
    }
    // 824cca10
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override
    {
        FPrimitiveViewRelevance relevance;
        relevance.bDynamicRelevance = IsShown(view);
        relevance.bWorldDPG = 1;
        return relevance;
    }
    // 824020c0
    DWORD GetMemoryFootprint() const override { return sizeof(*this) + Owners.Num() * sizeof(AActor*); }

private:
    void MakeRing(FVector (&corners)[4], FLOAT distance, FLOAT size) const
    {
        const FLOAT side = 1.f / std::sqrt(2.f) * size;
        corners[0] = TransformPoint(LocalToWorld, MakeVector(distance, side, side));
        corners[1] = TransformPoint(LocalToWorld, MakeVector(distance, side, -side));
        corners[2] = TransformPoint(LocalToWorld, MakeVector(distance, -side, -side));
        corners[3] = TransformPoint(LocalToWorld, MakeVector(distance, -side, side));
    }

    FMatrix LocalToWorld; // 0x30
};

struct FFrustumSceneProxy final : FPrimitiveSceneProxy {
    explicit FFrustumSceneProxy(const UDrawFrustumComponent* component)
        : FPrimitiveSceneProxy(component), LocalToWorld(component->LocalToWorld), Color(component->FrustumColor),
          Angle(component->FrustumAngle), AspectRatio(component->FrustumAspectRatio), StartDist(component->FrustumStartDist),
          EndDist(component->FrustumEndDist)
    {
    }
    // 82522758
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override
    {
        if (depthPriorityGroup != GetDepthPriorityGroup(view))
            return;
        FVector nearCorners[4], farCorners[4];
        MakeRing(nearCorners, StartDist);
        MakeRing(farCorners, EndDist);
        DrawWireFrustum(pdi, nearCorners, farCorners, Color, depthPriorityGroup);
    }
    // 82522ff8: the console takes the group from a member that is never set
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override
    {
        FPrimitiveViewRelevance relevance;
        relevance.bDynamicRelevance = IsShown(view) && (view->Family->ShowFlags & SHOW_CamFrustums);
        relevance.SetDPG(GetDepthPriorityGroup(view), 1);
        return relevance;
    }
    DWORD GetMemoryFootprint() const override { return sizeof(*this) + Owners.Num() * sizeof(AActor*); }

private:
    void MakeRing(FVector (&corners)[4], FLOAT distance) const
    {
        const FLOAT horizontal = std::tan(Angle * 0.008726646f) * distance;
        const FLOAT vertical = horizontal / AspectRatio;
        corners[0] = TransformPoint(LocalToWorld, MakeVector(distance, horizontal, vertical));
        corners[1] = TransformPoint(LocalToWorld, MakeVector(distance, -horizontal, vertical));
        corners[2] = TransformPoint(LocalToWorld, MakeVector(distance, -horizontal, -vertical));
        corners[3] = TransformPoint(LocalToWorld, MakeVector(distance, horizontal, -vertical));
    }

    FMatrix LocalToWorld; // 0x30
    FColor Color;         // 0x74
    FLOAT Angle;          // 0x78
    FLOAT AspectRatio;    // 0x7c
    FLOAT StartDist;      // 0x80
    FLOAT EndDist;        // 0x84
};

struct FSpriteSceneProxy final : FPrimitiveSceneProxy {
    // 8253ea78
    explicit FSpriteSceneProxy(const USpriteComponent* component)
        : FPrimitiveSceneProxy(component), Origin(component->LocalToWorld.WPlane), ScreenSize(component->ScreenSize),
          bIsScreenSizeScaled(component->bIsScreenSizeScaled)
    {
        AActor* const owner = component->Owner;
        const FLOAT scale = owner ? owner->DrawScale * component->Scale : component->Scale;
        if (component->Sprite) {
            Texture = component->Sprite->Resource;
            SizeX = component->Sprite->GetSurfaceWidth() * scale;
            SizeY = component->Sprite->GetSurfaceHeight() * scale;
        }
        if (owner) {
            if (const ALight* const light = Cast<ALight>(owner); light && light->LightComponent) {
                Color = light->LightComponent->LightColor;
                Color.A = 255;
            }
            const UBOOL bSelected = IsSelectedActor(owner);
            if (bSelected)
                Color = SelectedSprite;
            if (owner->bHiddenEdGroup)
                Color = Red;
            if (const ULevelStreaming* const level = FindStreamingLevel(owner->Outer))
                LevelColor = bSelected ? Color : level->DrawColor;
        }
        GEngine->GetPropertyColorationColor(const_cast<USpriteComponent*>(component), PropertyColor);
    }
    // 8253ec80
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override
    {
        if (depthPriorityGroup != GetDepthPriorityGroup(view) || !Texture)
            return;
        FLOAT sizeX = SizeX, sizeY = SizeY;
        // close to a camera with perspective it stops to grow
        if (bIsScreenSizeScaled && view->ProjectionMatrix.WPlane.W != 1.f) {
            const FLOAT zoom = std::max(view->ProjectionMatrix.XPlane.X, view->ProjectionMatrix.YPlane.Y);
            const FLOAT scale = ScreenSize / zoom * view->WorldToScreen(Origin).W;
            if (scale < 1.f) {
                sizeX *= scale;
                sizeY *= scale;
            }
        }
        const QWORD flags = view->Family->ShowFlags;
        const FColor& color = flags & SHOW_LevelColoration ? LevelColor : flags & SHOW_PropertyColoration ? PropertyColor : Color;
        pdi->DrawSprite(Origin, sizeX, sizeY, Texture, MakeLinearColor(color), depthPriorityGroup);
    }
    // 8253eda8
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override
    {
        FPrimitiveViewRelevance relevance;
        relevance.bDynamicRelevance = IsShown(view);
        relevance.SetDPG(GetDepthPriorityGroup(view), (view->Family->ShowFlags & SHOW_Sprites) != 0);
        return relevance;
    }
    // 8253ee28
    DWORD GetMemoryFootprint() const override { return sizeof(*this) + Owners.Num() * sizeof(AActor*); }

private:
    // 825a2100
    static const ULevelStreaming* FindStreamingLevel(const UObject* level)
    {
        const TArray<ULevelStreaming*>& levels = GWorld->GetWorldInfo()->StreamingLevels;
        for (INT i = 0; i < levels.Num(); i++)
            if (levels(i) && levels(i)->LoadedLevel == level)
                return levels(i);
        return nullptr;
    }

    FVector Origin;                // 0x28
    FLOAT SizeX = 0.f;             // 0x34
    FLOAT SizeY = 0.f;             // 0x38
    FLOAT ScreenSize;              // 0x3c
    FTexture* Texture = nullptr;   // 0x40
    FColor Color = White;          // 0x44
    FColor LevelColor = White;     // 0x48
    FColor PropertyColor = White;  // 0x4c
    UBOOL bIsScreenSizeScaled;     // 0x50
};

} // namespace

// 82400d08
FPrimitiveSceneProxy* UArrowComponent::CreateSceneProxy() { return new FArrowSceneProxy(this); }

// 82400d68
void UArrowComponent::UpdateBounds()
{
    FBox box{};
    box.Min = MakeVector(0.f, -16.f, -16.f);
    box.Max = MakeVector(ArrowSize * 48.f, 16.f, 16.f);
    box.IsValid = 1;
    Bounds = TransformBounds(BoxBounds(box), LocalToWorld);
}

// 82400e48
FPrimitiveSceneProxy* UDrawSphereComponent::CreateSceneProxy() { return new FWireSphereSceneProxy(this, LocalToWorld); }

// 82401108
void UDrawSphereComponent::UpdateBounds() { Bounds = TransformBounds(CenteredBounds(FVector{}, SphereRadius), LocalToWorld); }

// 825232d8: only while the light is selected
FPrimitiveSceneProxy* UDrawLightRadiusComponent::CreateSceneProxy()
{
    return Owner && IsSelectedActor(Owner) ? new FLightRadiusSceneProxy(this, WithoutScaling(LocalToWorld)) : nullptr;
}

// 822e7018
FPrimitiveSceneProxy* UDrawSoundRadiusComponent::CreateSceneProxy()
{
    if (!Owner || !IsSelectedActor(Owner) || !Owner->IsA(AAmbientSoundSimple::StaticClass()))
        return nullptr;
    return new FSoundRadiusSceneProxy(this, WithoutScaling(LocalToWorld));
}

// 822e7450
void UDrawSoundRadiusComponent::UpdateBounds()
{
    Bounds = TransformBounds(CenteredBounds(FVector{}, SphereRadius), WithoutScaling(LocalToWorld));
}

// 82401618
FPrimitiveSceneProxy* UDrawConeComponent::CreateSceneProxy() { return new FConeSceneProxy(this, LocalToWorld); }

// 82401678
void UDrawConeComponent::UpdateBounds() { Bounds = TransformBounds(CenteredBounds(FVector{}, ConeRadius), LocalToWorld); }

// 82401730
FPrimitiveSceneProxy* UDrawLightConeComponent::CreateSceneProxy()
{
    return Owner && IsSelectedActor(Owner) ? new FConeSceneProxy(this, WithoutScaling(LocalToWorld)) : nullptr;
}

// 824017e0
FPrimitiveSceneProxy* UCameraConeComponent::CreateSceneProxy()
{
    return Owner && IsSelectedActor(Owner) ? new FCameraConeSceneProxy(this, WithoutScaling(LocalToWorld)) : nullptr;
}

// 824020d0
void UCameraConeComponent::UpdateBounds() { Bounds = CenteredBounds(LocalToWorld.WPlane, 128.f); }

// 824021b0
void UDrawQuadComponent::Render(const FSceneView* view, FPrimitiveDrawInterface* pdi)
{
    const FVector corners[4] = {
        TransformPoint(LocalToWorld, MakeVector(0.f, Height, Width)),
        TransformPoint(LocalToWorld, MakeVector(0.f, Height, -Width)),
        TransformPoint(LocalToWorld, MakeVector(0.f, -Height, -Width)),
        TransformPoint(LocalToWorld, MakeVector(0.f, -Height, Width)),
    };
    for (INT i = 0; i < 4; i++)
        pdi->DrawLine(corners[i], corners[(i + 1) % 4], MakeLinearColor(Red), SDPG_World);
}

// 82523080
FPrimitiveSceneProxy* UDrawFrustumComponent::CreateSceneProxy() { return new FFrustumSceneProxy(this); }

// 82523158
void UDrawFrustumComponent::UpdateBounds() { Bounds = CenteredBounds(LocalToWorld.WPlane, FrustumEndDist); }

// 8253ee88
FPrimitiveSceneProxy* USpriteComponent::CreateSceneProxy() { return new FSpriteSceneProxy(this); }

// 8253eee8
void USpriteComponent::UpdateBounds()
{
    const FLOAT scale = Owner ? Owner->DrawScale : 1.f;
    const FLOAT size = (Sprite ? static_cast<FLOAT>(std::max(Sprite->SizeX, Sprite->SizeY)) : 1.f) * scale;
    Bounds.Origin = LocalToWorld.WPlane;
    Bounds.BoxExtent = MakeVector(size, size, size);
    Bounds.SphereRadius = std::sqrt(size * size * 3.f);
}

// 82501930
void UHeightFogComponent::SetParentToWorld(const FMatrix& parentToWorld) { Height = parentToWorld.WPlane.Z; }

// 82501940
void UHeightFogComponent::Attach()
{
    Super::Attach();
    if (bEnabled)
        static_cast<FSceneInterface*>(Scene)->AddHeightFog(this);
}

// 825019b8
void UHeightFogComponent::UpdateTransform()
{
    static_cast<FSceneInterface*>(Scene)->RemoveHeightFog(this);
    if (bEnabled)
        static_cast<FSceneInterface*>(Scene)->AddHeightFog(this);
}

// 82501a20
void UHeightFogComponent::Detach()
{
    Super::Detach();
    static_cast<FSceneInterface*>(Scene)->RemoveHeightFog(this);
}
