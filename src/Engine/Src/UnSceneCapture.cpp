// scene captures: components that draw the scene into a texture, and the mirror and portal actors that show it.
#include "UnSceneCapture.h"
#include <algorithm>
#include <cmath>
#include "EngineEnums.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnOutputDevice.h"
#include "UnParticleRender.h"
#include "UnScene.h"
#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"
#include "UnTextureResource.h"
#include "UnWorld.h"

FLinearColor MakeLinearColor(const FColor& color); // 8238a2c0

FSceneRenderTargets GSceneRenderTargets = {};

FMatrix MakePerspectiveMatrix(FLOAT halfFOV, FLOAT width, FLOAT height, FLOAT minZ)
{
    constexpr FLOAT zPrecision = 0.001f;
    const FLOAT tangent = std::tan(halfFOV);
    FMatrix m{};
    m.XPlane.X = 1.f / tangent;
    m.YPlane.Y = 1.f / height / tangent * width;
    m.ZPlane.Z = 1.f - zPrecision;
    m.ZPlane.W = 1.f;
    m.WPlane.Z = minZ * -(1.f - zPrecision);
    return m;
}

FMatrix MakeBasisVectorMatrix(const FVector& x, const FVector& y, const FVector& z, const FVector& origin)
{
    FMatrix m;
    MatrixRow(m, 0) = MakeVector(x.X, y.X, z.X);
    MatrixRow(m, 1) = MakeVector(x.Y, y.Y, z.Y);
    MatrixRow(m, 2) = MakeVector(x.Z, y.Z, z.Z);
    MatrixRow(m, 3) = MakeVector(Dot(x, origin), Dot(y, origin), Dot(z, origin));
    m.XPlane.W = m.YPlane.W = m.ZPlane.W = 0.f;
    m.WPlane.W = 1.f;
    return m;
}

static FLOAT ClampNearPlane(FLOAT nearPlane) { return nearPlane - 1.f >= 0.f ? nearPlane : 1.f; }
static FLOAT ClampFarPlane(FLOAT farPlane, FLOAT nearPlane)
{
    if (farPlane < nearPlane)
        return nearPlane;
    return farPlane < 10000.f ? farPlane : 10000.f;
}

// 8250ab48
QWORD USceneCaptureComponent::GetSceneShowFlags() const
{
    enum { SceneCapView_Lit, SceneCapView_Unlit, SceneCapView_LitNoShadows };
    constexpr QWORD SHOW_PostProcess = 0x40, SHOW_Fog = 0x80000000000ull;
    QWORD flags = 0x4023bc200000000ull;
    if (ViewMode == SceneCapView_Unlit)
        flags |= 0x2362;
    else if (ViewMode == SceneCapView_LitNoShadows)
        flags |= 0xb62;
    else
        flags |= 0x3362;
    if (!bEnableFog)
        flags &= ~SHOW_Fog;
    if (!bEnablePostProcess)
        flags &= ~SHOW_PostProcess;
    return flags;
}

// 8250a960
void USceneCaptureComponent::Attach()
{
    Super::Attach();
    bNeedsSceneUpdate = 1;
}
// 8250a9c0
void USceneCaptureComponent::Detach()
{
    if (Scene)
        GetScene(this)->RemoveSceneCapture(this);
    Super::Detach();
}
void USceneCaptureComponent::UpdateSceneCapture()
{
    if (!Scene)
        return;
    GetScene(this)->RemoveSceneCapture(this);
    GetScene(this)->AddSceneCapture(this);
}
// 8250aae0
void USceneCaptureComponent::SetParentToWorld(const FMatrix&) { UpdateSceneCapture(); }
// 8250aa30: the first picture has to wait for the surfaces of the scene
void USceneCaptureComponent::Tick(FLOAT)
{
    if (!Scene || !bNeedsSceneUpdate || !GSceneRenderTargets.bAllocated || !GSceneRenderTargets.BufferSizeX || !GSceneRenderTargets.BufferSizeY)
        return;
    UpdateSceneCapture();
    bNeedsSceneUpdate = 0;
}

// 8250abb8
void USceneCapture2DComponent::Attach()
{
    NearPlane = ClampNearPlane(NearPlane);
    FarPlane = ClampFarPlane(FarPlane, NearPlane);
    if (!(FieldOfView >= 1.f))
        FieldOfView = 1.f;
    else if (!(FieldOfView < 179.f))
        FieldOfView = 179.f;
    Super::Attach();
}
// 8250ac30
void USceneCapture2DComponent::SetParentToWorld(const FMatrix& parentToWorld)
{
    if (bUpdateMatrices) {
        // the view looks along z, an actor along x
        FMatrix axes{};
        axes.XPlane.Z = axes.YPlane.X = axes.ZPlane.Y = axes.WPlane.W = 1.f;
        ViewMatrix = MatrixInverse(parentToWorld) * axes;
    }
    Super::SetParentToWorld(parentToWorld);
}
// 8250adf8
void USceneCapture2DComponent::UpdateProjMatrix()
{
    if (!bUpdateMatrices)
        return;
    const FLOAT height = TextureTarget ? TextureTarget->GetSurfaceHeight() : static_cast<FLOAT>(GSceneRenderTargets.BufferSizeY);
    const FLOAT width = TextureTarget ? TextureTarget->GetSurfaceWidth() : static_cast<FLOAT>(GSceneRenderTargets.BufferSizeX);
    ProjMatrix = MakePerspectiveMatrix(FieldOfView * (3.14159265f / 360.f), width, height, NearPlane);
}
// 8250aee8
FSceneCaptureProbe* USceneCapture2DComponent::CreateSceneCaptureProbe()
{
    UpdateProjMatrix();
    return new FSceneCaptureProbe2D(GetSceneShowFlags(), MakeLinearColor(ClearColor), TextureTarget, ViewMatrix, ProjMatrix);
}

// 8250b2b0
void USceneCaptureCubeMapComponent::Attach()
{
    NearPlane = ClampNearPlane(NearPlane);
    FarPlane = ClampFarPlane(FarPlane, NearPlane);
    Super::Attach();
}
// 8250b2f8
void USceneCaptureCubeMapComponent::SetParentToWorld(const FMatrix& parentToWorld)
{
    WorldLocation = MatrixRow(parentToWorld, 3);
    Super::SetParentToWorld(parentToWorld);
}
// 8250b350
FSceneCaptureProbe* USceneCaptureCubeMapComponent::CreateSceneCaptureProbe()
{
    return new FSceneCaptureProbeCube(GetSceneShowFlags(), MakeLinearColor(ClearColor), TextureTarget, WorldLocation, NearPlane);
}

FMatrix FSceneCaptureProbeCube::CalcCubeFaceViewMatrix(INT face) const
{
    const FVector xAxis = MakeVector(1.f, 0.f, 0.f), yAxis = MakeVector(0.f, 1.f, 0.f), zAxis = MakeVector(0.f, 0.f, 1.f);
    FVector up = yAxis, direction = {};
    switch (face) {
    case 0: direction = xAxis; break;
    case 1: direction = -xAxis; break;
    case 2: up = -zAxis; direction = yAxis; break;
    case 3: up = zAxis; direction = -yAxis; break;
    case 4: direction = zAxis; break;
    case 5: direction = -zAxis; break;
    }
    return MakeBasisVectorMatrix(Cross(up, direction), up, direction, -WorldLocation);
}

// draws the scene for a probe with a single view, into the target of its texture
static void RenderCapture(const FSceneCaptureProbe& probe, FSceneRenderer* renderer, const FRenderTarget* target, const FMatrix& view,
    const FMatrix& projection)
{
    const AWorldInfo* info = GWorld->GetWorldInfo();
    const FSceneView& parent = renderer->Views(0);
    FSceneViewFamilyContext family;
    family.RenderTarget = target;
    family.Scene = renderer->Scene;
    family.ShowFlags = probe.ShowFlags;
    family.CurrentTime = info->TimeSeconds;
    family.CurrentRealTime = info->RealTimeSeconds;
    family.bResolveScene = 0;
    family.Views.AddItem(new FSceneView(&family, const_cast<FSceneViewState*>(parent.State), nullptr, parent.ViewActor, nullptr, nullptr, parent.Drawer, 0.f, 0.f,
        static_cast<FLOAT>(target->GetSizeX()), static_cast<FLOAT>(target->GetSizeY()), view, projection, probe.BackgroundColor,
        FLinearColor{0.f, 0.f, 0.f, 0.f}, FLinearColor{1.f, 1.f, 1.f, 1.f}, TArray<const FPrimitiveSceneInfo*>()));

    FSceneRenderer captureRenderer(&family, nullptr, renderer->CanvasTransform);
    captureRenderer.Context = renderer->Context;
    captureRenderer.Render();
    RHICopyToResolveTarget(target->RenderTargetSurfaceRHI, 0, FResolveParams());
}

static UBOOL CanCapture(const UTexture* texture, const FSceneRenderer* renderer)
{
    return texture && texture->Resource && texture->Resource->bInitialized && renderer->Views.Num();
}

// 8250afc0
void FSceneCaptureProbe2D::CaptureScene(FSceneRenderer* renderer)
{
    if (CanCapture(TextureTarget, renderer))
        RenderCapture(*this, renderer, static_cast<FTextureRenderTarget2DResource*>(TextureTarget->Resource), ViewMatrix, ProjMatrix);
}
// 8250b428: six pictures, one for each side
void FSceneCaptureProbeCube::CaptureScene(FSceneRenderer* renderer)
{
    if (!CanCapture(TextureTarget, renderer))
        return;
    auto* target = static_cast<FTextureRenderTargetCubeResource*>(TextureTarget->Resource);
    const FMatrix projection =
        MakePerspectiveMatrix(3.14159265f / 4.f, static_cast<FLOAT>(target->GetSizeX()), static_cast<FLOAT>(target->GetSizeY()), NearPlane);
    for (INT face = 0; face < 6; face++) {
        target->SetCurrentTargetFace(face);
        RenderCapture(*this, renderer, target, CalcCubeFaceViewMatrix(face), projection);
    }
}

// 8250bab0
void USceneCapturePortalComponent::execSetCaptureParameters(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(UTextureRenderTarget2D*, newTextureTarget, TextureTarget);
    P_GET_OPTX(FLOAT, newScaleFOV, ScaleFOV);
    P_GET_OPTX(AActor*, newViewDestination, ViewDestination);
    P_FINISH;
    TextureTarget = newTextureTarget;
    ScaleFOV = newScaleFOV;
    ViewDestination = newViewDestination;
    UpdateSceneCapture();
    if (ASceneCaptureActor* actor = Cast<ASceneCaptureActor>(Owner))
        actor->SyncComponents();
}

// 8250bc78
void ASceneCaptureActor::PostEditChange(UProperty* property)
{
    SyncComponents();
    Super::PostEditChange(property);
}
// 8250bd08
void ASceneCaptureActor::CheckForErrors()
{
    Super::CheckForErrors();
    if (!SceneCapture)
        GWarn->MapCheck_Add(MCTYPE_WARNING, this, *Printf(TEXT("%s : SceneCaptureActor has NULL SceneCapture property - please delete!"), *GetName()),
                            MCACTION_DELETE, TEXT("SceneCaptureNull"));
}

// 8250c070
void ASceneCaptureReflectActor::PostLoad()
{
    AActor::PostLoad();
    SyncComponents();
    Init();
    SyncComponents();
}
// 8250c0d8
void ASceneCaptureReflectActor::Spawned()
{
    Init();
    SyncComponents();
}
// 8250c128
void ASceneCaptureReflectActor::FinishDestroy()
{
    // the mesh can live longer than the material
    if (StaticMesh)
        for (INT i = 0; i < StaticMesh->Materials.Num(); i++)
            if (StaticMesh->Materials(i) == ReflectMaterialInst)
                StaticMesh->Materials(i) = nullptr;
    ReflectMaterialInst = nullptr;
    Super::FinishDestroy();
}
// 8250bf88: gives the mesh a material of its own, made from the engine's template
void ASceneCaptureReflectActor::Init()
{
    if (GEngine->SceneCaptureReflectActorMaterial && !ReflectMaterialInst) {
        ReflectMaterialInst = static_cast<UMaterialInstanceConstant*>(
            StaticConstructObject(UMaterialInstanceConstant::StaticClass(), GObjTransientPkg, FName(NAME_None), RF_Transient));
        ReflectMaterialInst->Parent = GEngine->SceneCaptureReflectActorMaterial;
        ReflectMaterialInst->InitResources();
    }
    if (StaticMesh && ReflectMaterialInst) {
        if (!StaticMesh->Materials.Num())
            StaticMesh->Materials.AddZeroed(1);
        StaticMesh->Materials(0) = ReflectMaterialInst;
    }
}

// 8250c238
void APortalTeleporter::Spawned()
{
    if (USceneCapturePortalComponent* portal = Cast<USceneCapturePortalComponent>(SceneCapture))
        portal->TextureTarget = CreatePortalTexture();
    Super::Spawned();
}
// 8250c2b0
void APortalTeleporter::PostLoad()
{
    if (USceneCapturePortalComponent* portal = Cast<USceneCapturePortalComponent>(SceneCapture)) {
        portal->TextureTarget = CreatePortalTexture();
        portal->ViewDestination = SisterPortal;
    }
    Super::PostLoad();
}

static INT RoundUpToPowerOfTwo(INT value)
{
    INT result = 1;
    while (result < value)
        result <<= 1;
    return result;
}

// 8250c598
UTextureRenderTarget2D* APortalTeleporter::CreatePortalTexture()
{
    if (TextureResolutionX <= 2 || TextureResolutionY <= 2)
        return nullptr;
    TextureResolutionX = RoundUpToPowerOfTwo(TextureResolutionX);
    TextureResolutionY = RoundUpToPowerOfTwo(TextureResolutionY);
    auto* target = static_cast<UTextureRenderTarget2D*>(
        StaticConstructObject(UTextureRenderTarget2D::StaticClass(), Outer, FName(NAME_None), RF_Transient));
    target->SizeX = TextureResolutionX;
    target->SizeY = TextureResolutionY;
    target->Format = PF_A8R8G8B8;
    target->UpdateResource();
    return target;
}

// 8250c310
void APortalTeleporter::PostEditChange(UProperty* property)
{
    USceneCapturePortalComponent* portal = Cast<USceneCapturePortalComponent>(SceneCapture);
    if (property && (property->GetFName() == FName(TEXT("TextureResolutionX")) || property->GetFName() == FName(TEXT("TextureResolutionY")))) {
        TextureResolutionX = TextureResolutionX > 2 ? RoundUpToPowerOfTwo(TextureResolutionX) : 2;
        TextureResolutionY = TextureResolutionY > 2 ? RoundUpToPowerOfTwo(TextureResolutionY) : 2;
        if (portal) {
            if (UTextureRenderTarget2D* target = portal->TextureTarget) {
                target->SizeX = TextureResolutionX;
                target->SizeY = TextureResolutionY;
                target->UpdateResource();
            } else
                portal->TextureTarget = CreatePortalTexture();
        }
    }
    if (bMovable != bMovablePortal) {
        bMovable = bMovablePortal;
        GWorld->GetWorldInfo()->SetMapNeedsLightingFullyRebuilt();
    }
    if (portal)
        portal->ViewDestination = SisterPortal;
    Super::PostEditChange(property);
}
// 823b3480
void APortalTeleporter::CheckForErrors()
{
    Super::CheckForErrors();
    if (!Cast<USceneCapturePortalComponent>(SceneCapture))
        GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("No or invalid scene capture component - please delete"), MCACTION_DELETE,
                            TEXT("InvalidSceneCaptureComponent"));
    if (!SisterPortal)
        GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("No SisterPortal"), MCACTION_NONE, TEXT(""));
}

// 8250ce80: tells every player that sees the portal about it
void APortalTeleporter::TickSpecial(FLOAT)
{
    for (AController* c = WorldInfo->ControllerList; c; c = c->NextController) {
        if (c->SightCounter >= 0.f)
            continue;
        FCheckResult hit;
        if (GWorld->SingleLineCheck(hit, this, Location, c->GetViewTarget()->Location, TRACE_StaticSight))
            c->VisiblePortals.AddUniqueItem(this);
        else
            for (INT i = c->VisiblePortals.Num() - 1; i >= 0; i--)
                if (c->VisiblePortals(i) == this)
                    c->VisiblePortals.Remove(i);
    }
}

// 8250d0b0
UBOOL APortalTeleporter::CanTeleport(AActor* actor)
{
    if (!actor)
        return 0;
    if (bAlwaysTeleportNonPawns && !actor->GetAPawn())
        return 1;
    return actor->bCanTeleport && (bCanTeleportVehicles || !Cast<AVehicle>(actor));
}

// 8250cbc0: a direction as it leaves the other portal
FVector APortalTeleporter::TransformVectorDir(FVector v)
{
    if (!SisterPortal)
        return v;
    const FMatrix here = MakeRotationMatrix(Rotation), there = MakeRotationMatrix(SisterPortal->Rotation);
    return TransformNormal(there, MakeVector(Dot(MatrixRow(here, 0), v), Dot(MatrixRow(here, 1), v), Dot(MatrixRow(here, 2), v)));
}
// 8250cd00: a place in front of this portal comes out in front of the other
FVector APortalTeleporter::TransformHitLocation(FVector hitLocation)
{
    if (!SisterPortal)
        return hitLocation;
    FVector local = TransformPoint(WorldToLocal(), hitLocation);
    local.X *= -1.f;
    return TransformPoint(SisterPortal->LocalToWorld(), local);
}
// 8250c6c0
UBOOL APortalTeleporter::TransformActor(AActor* actor)
{
    if (!SisterPortal || !CanTeleport(actor))
        return 0;
    if (!GWorld->FarMoveActor(actor, TransformHitLocation(actor->Location)))
        return 0;

    actor->Velocity = TransformVectorDir(actor->Velocity);
    actor->Acceleration = TransformVectorDir(actor->Acceleration);
    FRotator rotation = VectorRotation(TransformVectorDir(MakeRotationMatrix(actor->Rotation).XPlane));
    rotation.Roll = actor->Rotation.Roll;
    const FVector none = {};
    FCheckResult hit;
    GWorld->MoveActor(actor, none, rotation, 0, hit);

    APawn* pawn = actor->GetAPawn();
    if (pawn && pawn->Controller) {
        GWorld->MoveActor(pawn->Controller, none, rotation, 0, hit);
        pawn->Anchor = MyMarker;
        pawn->Controller->MoveTimer = -1.f;
    }
    return 1;
}

// 8229c950
void APortalTeleporter::execCreatePortalTexture(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UTextureRenderTarget2D**>(Result) = CreatePortalTexture();
}
// 8229c890
void APortalTeleporter::execTransformHitLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, hitLocation);
    P_FINISH;
    *static_cast<FVector*>(Result) = TransformHitLocation(hitLocation);
}
// 8229c7d0
void APortalTeleporter::execTransformVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, v);
    P_FINISH;
    *static_cast<FVector*>(Result) = TransformVectorDir(v);
}
// 8229c728
void APortalTeleporter::execTransformActor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, actor);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = TransformActor(actor);
}
