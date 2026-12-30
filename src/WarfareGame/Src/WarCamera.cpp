// the player's camera: where each camera mode puts it, keeping it out of walls, turning it to points of
// interest, and the shaking.
#include <cmath>
#include <cstdlib>

#include "UnClass.h"
#include "UnMatrix.h"
#include "UnMemStack.h"
#include "UnNavigation.h"
#include "UnOutputDevices.h"
#include "UnMisc.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"
#include "WarfareGameNames.h"

namespace {

constexpr FLOAT Pi = 3.1415926535897932f;
constexpr FLOAT UnitsPerDegree = 182.04f;
constexpr FLOAT MaxCosine = 0.999f;
constexpr FLOAT MovingSpeedSquared = 50.f;
constexpr INT LookToleranceStanding = 50;
constexpr INT LookToleranceMoving = 1000;
constexpr FLOAT LeastMaxPitch = 5000.f;
constexpr FLOAT MinWideAspect = 1.767778f;
constexpr FLOAT MaxWideAspect = 1.787778f;
constexpr DWORD TraceFocus = 0x2286;
constexpr DWORD TraceWorld = 0x2086;
constexpr DWORD TraceWorldAndPawns = 0x2087;

// the arrangements of the screen that have adjustments of their own, wide screens first
enum { VIEWPORT_WideFull, VIEWPORT_WideVertical, VIEWPORT_WideHorizontal, VIEWPORT_Full, VIEWPORT_Horizontal, VIEWPORT_Vertical };

void SendEvent(UObject* object, const TCHAR* name, void* parms = nullptr) { object->ProcessEvent(object->FindFunctionChecked(FName(name)), parms); }

FLOAT Clamp01(FLOAT value) { return value >= 0.f ? value < 1.f ? value : 1.f : 0.f; }

FVector Rotate(const FVector& v, const FRotator& rotation) { return TransformNormal(MakeRotationMatrix(rotation), v); }

FVector AxisX(const FMatrix& m) { return MakeVector(m.XPlane.X, m.XPlane.Y, m.XPlane.Z); }
FVector AxisY(const FMatrix& m) { return MakeVector(m.YPlane.X, m.YPlane.Y, m.YPlane.Z); }
FVector AxisZ(const FMatrix& m) { return MakeVector(m.ZPlane.X, m.ZPlane.Y, m.ZPlane.Z); }

// 821af4a0
FVector Unrotate(const FVector& v, const FRotator& rotation)
{
    const FMatrix m = MakeRotationMatrix(rotation);
    return MakeVector(Dot(v, AxisX(m)), Dot(v, AxisY(m)), Dot(v, AxisZ(m)));
}

// 821b2ce0: the sine comes from a table with 16384 steps to a turn
FVector RotateAroundAxis(const FVector& v, INT angle, const FVector& axis)
{
    const FLOAT radians = static_cast<FLOAT>((angle >> 2) & 0x3fff) * (2.f * Pi / 16384.f);
    const FLOAT sine = std::sin(radians), cosine = std::cos(radians);
    return v * cosine + Cross(axis, v) * sine + axis * (Dot(axis, v) * (1.f - cosine));
}

// 821b0758
FLOAT GetHeading(const FVector& direction)
{
    const FLOAT angle = std::acos(direction.X >= -1.f ? direction.X < 1.f ? direction.X : 1.f : -1.f);
    return direction.Y < 0.f ? -angle : angle;
}

FVector FlatDirection(const FVector& v) { return SafeNormal(MakeVector(v.X, v.Y, 0.f)); }

// from one flat direction to another, in rotation units
INT GetYawBetween(const FVector& from, const FVector& to)
{
    FLOAT angle = GetHeading(FlatDirection(to)) - GetHeading(FlatDirection(from));
    if (angle > Pi)
        angle -= 2.f * Pi;
    else if (angle < -Pi)
        angle += 2.f * Pi;
    return static_cast<INT>(angle * 180.f * (UnitsPerDegree / Pi));
}

// what is left of an angle outside of the range that counts as in focus
FLOAT GetAngleOutsideFocus(FLOAT angle, FLOAT focusUnits) { return angle - std::fabs(focusUnits / angle) * angle; }

// 821af640: a speed of its own for each axis
FRotator InterpolateRotation(const FRotator& current, const FRotator& target, FLOAT deltaTime, FLOAT pitchSpeed, FLOAT yawSpeed, FLOAT rollSpeed)
{
    if (deltaTime == 0.f || (current.Pitch == target.Pitch && current.Yaw == target.Yaw && current.Roll == target.Roll))
        return current;
    FRotator delta = {};
    delta.Pitch = static_cast<INT>(static_cast<FLOAT>(NormalizeAxis(target.Pitch - current.Pitch)) * Clamp01(deltaTime * pitchSpeed));
    delta.Yaw = static_cast<INT>(static_cast<FLOAT>(NormalizeAxis(target.Yaw - current.Yaw)) * Clamp01(deltaTime * yawSpeed));
    delta.Roll = static_cast<INT>(static_cast<FLOAT>(NormalizeAxis(target.Roll - current.Roll)) * Clamp01(deltaTime * rollSpeed));
    FRotator result = {};
    result.Pitch = NormalizeAxis(current.Pitch + delta.Pitch);
    result.Yaw = NormalizeAxis(current.Yaw + delta.Yaw);
    result.Roll = NormalizeAxis(current.Roll + delta.Roll);
    return result;
}

void NormalizeInPlace(FRotator& rotation)
{
    rotation.Pitch = NormalizeAxis(rotation.Pitch);
    rotation.Yaw = NormalizeAxis(rotation.Yaw);
    rotation.Roll = NormalizeAxis(rotation.Roll);
}

// 821b2990
FRotator LimitViewRotation(APlayerController* player, const FRotator& rotation, FLOAT minPitch, FLOAT maxPitch)
{
    struct {
        FRotator ViewRotation;
        FLOAT ViewPitchMin;
        FLOAT ViewPitchMax;
        FRotator ReturnValue;
    } parms = { rotation, minPitch, maxPitch, {} };
    SendEvent(player, TEXT("LimitViewRotation"), &parms);
    return parms.ReturnValue;
}

// a pitch the player had already must stay allowed
void LimitPitch(APawn* pawn, APlayerController* player, FLOAT oldPitch, FRotator& rotation)
{
    if (player)
        rotation = LimitViewRotation(player, rotation, pawn->ViewPitchMin, oldPitch - LeastMaxPitch < 0.f ? LeastMaxPitch : oldPitch);
}

// 821b2a78: a mode can take over the camera completely
UBOOL HijackCamera(UWarCameraMode* mode, FLOAT deltaTime, APawn* pawn, FVector& location, FRotator& rotation, AWarPlayerCamera* camera)
{
    struct {
        APawn* P;
        FLOAT DeltaTime;
        FVector Loc;
        FRotator Rot;
        AWarPlayerCamera* Camera;
        BITFIELD ReturnValue;
    } parms = { pawn, deltaTime, location, rotation, camera, 0 };
    SendEvent(mode, TEXT("HijackCamera"), &parms);
    location = parms.Loc;
    rotation = parms.Rot;
    return parms.ReturnValue != 0;
}

ULocalPlayer* GetLocalPlayer(APawn* pawn)
{
    const APlayerController* const player = Cast<APlayerController>(pawn->Controller);
    return player ? Cast<ULocalPlayer>(player->Player) : nullptr;
}

BYTE GetViewportConfig(APawn* pawn)
{
    const ULocalPlayer* const player = GetLocalPlayer(pawn);
    UGameViewportClient* const viewport = player ? player->ViewportClient : nullptr;
    if (!viewport)
        return VIEWPORT_WideFull;
    FVector2D size = {};
    viewport->GetViewportSize(size);
    const FLOAT aspect = size.X / size.Y;
    if (aspect <= MinWideAspect || MaxWideAspect <= aspect)
        return viewport->SplitscreenType == eSST_2P_VERTICAL ? VIEWPORT_Vertical
            : viewport->SplitscreenType == eSST_2P_HORIZONTAL ? VIEWPORT_Horizontal : VIEWPORT_Full;
    return viewport->SplitscreenType == eSST_2P_VERTICAL ? VIEWPORT_WideVertical
        : viewport->SplitscreenType == eSST_2P_HORIZONTAL ? VIEWPORT_WideHorizontal : VIEWPORT_WideFull;
}

void CopyOffsets(const FViewOffsetData& offsets, FVector& low, FVector& mid, FVector& high)
{
    low = offsets.OffsetLow;
    mid = offsets.OffsetMid;
    high = offsets.OffsetHigh;
}

void CopyOffsets(const FVehicleSeat& seat, FVector& low, FVector& mid, FVector& high)
{
    low = seat.CameraViewOffsetLow;
    mid = seat.CameraViewOffsetMid;
    high = seat.CameraViewOffsetHigh;
}

UBOOL IsAssessing(const APawn* pawn)
{
    const AWarPC* const player = pawn ? Cast<AWarPC>(pawn->Controller) : nullptr;
    return player && player->bAssessMode;
}

// moving to the side or ahead shifts the camera, the more the faster
FVector GetMovementOffset(FLOAT along, FLOAT speed, FLOAT fullSpeed, const FVector& forward, const FVector& backward)
{
    if (!(fullSpeed > 0.f))
        return MakeVector(0.f, 0.f, 0.f);
    const FVector offset = along >= 0.f ? forward * along : backward * -along;
    return offset * Clamp01(speed / fullSpeed);
}

UBOOL IsPlayingCustomCameraAnim(AWarPawn* pawn)
{
    struct {
        FName Anim;
        BITFIELD ReturnValue;
    } parms = {};
    SendEvent(pawn, TEXT("IsPlayingCustomCameraAnim"), &parms);
    return parms.ReturnValue != 0;
}

FLOAT GetFocusSpeed(AWarPlayerCamera* camera, const FVector& focus)
{
    const FVector2D& range = camera->FocusPoint.InterpSpeedRange;
    if (!camera->bFocusPointSet)
        return range.Y;
    if (1.f < SizeSquared(focus - camera->LastFocusPointLoc)) {
        camera->LastFocusChangeTime = camera->WorldInfo->TimeSeconds;
        camera->LastFocusPointLoc = focus;
    }
    const FLOAT elapsed = camera->WorldInfo->TimeSeconds - camera->LastFocusChangeTime;
    if (camera->Focus_FastAdjustKickInTime < elapsed)
        return range.Y;
    return (range.Y - range.X) * (elapsed / camera->Focus_FastAdjustKickInTime) + range.X;
}

UBOOL ShouldFocus(const AWarPlayerCamera* camera, const FVector& focus, const FVector& location, const FRotator& rotation)
{
    return camera->bFocusPointSet && (camera->FocusPoint.bAlwaysFocus || Dot(RotatorVector(rotation), focus - location) > 0.f);
}

FVector GetBackOff(const AWarPlayerCamera* camera, FLOAT height, const FRotator& rotation)
{
    return MakeVector(0.f, 0.f, height) + Rotate(MakeVector(-(camera->Focus_BackOffStrength * height), 0.f, 0.f), rotation);
}

// the first height from which the point can be seen. false when there is none.
UBOOL FindFocusHeight(const AWarPlayerCamera* camera, APawn* pawn, const FVector& location, const FRotator& rotation, FLOAT& height)
{
    height = 0.f;
    if (camera->FocusPoint.bIgnoreTrace)
        return camera->Focus_MaxTries > 0;
    for (INT i = 0; i < camera->Focus_MaxTries; i++) {
        height = static_cast<FLOAT>(i) * camera->Focus_StepHeightAdjustment;
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, pawn, camera->FocusPoint.FocusLoc, location + GetBackOff(camera, height, rotation), TraceFocus);
        if (!hit.Actor)
            return 1;
    }
    height = 0.f;
    return 0;
}

// what turns the aim along one side of the view so that a point stays where it is on the screen
void GetFocusTurn(FLOAT forward, FLOAT side, FLOAT distance, FLOAT& angle, FLOAT& extraDistance)
{
    angle = 0.f;
    extraDistance = 0.f;
    const FLOAT offset = std::sqrt(side * side + forward * forward);
    const FLOAT cosine = 1.f / offset * forward;
    if (!(cosine < MaxCosine) || !(-MaxCosine < cosine))
        return;
    const FLOAT inner = Pi - std::acos(cosine);
    const FLOAT ratio = std::sin(inner) / distance * offset;
    if (!(ratio < 1.f)) // no such triangle: the point is nearer than the offset
        return;
    const FLOAT turn = std::asin(ratio);
    angle = turn * 180.f * (UnitsPerDegree / Pi);
    if (side > 0.f)
        angle = -angle;
    extraDistance = std::sin(Pi - turn - inner) / ratio * offset - distance;
}

UBOOL IsHitIgnored(APawn* pawn, const FCheckResult& hit, APawn* hitPawn)
{
    if (!hitPawn)
        return Cast<AKActorSpawnable>(hit.Actor) != nullptr;
    if (pawn && pawn->DrivenVehicle == hitPawn)
        return 1;
    if (const AWarPawn* const warPawn = Cast<AWarPawn>(hitPawn))
        if (!warPawn->bBlockCamera || warPawn->Physics == PHYS_RigidBody || hit.Time == 0.f)
            return 1;
    const AWarWeaponPawn* const gunner = Cast<AWarWeaponPawn>(pawn);
    return gunner && gunner->MyVehicle == hitPawn;
}

// what last pulled the camera in, for the line below
FName GFeelerActor; // (a name: the actor can be collected before the line is written)
FLOAT GFeelerTime;
INT GFeelerIndex;

// event log: while the camera hides the pawn it looks at, once a second: where both are, how far the feelers pulled it in and
// what they met. a hidden pawn with the camera far outside its cylinder would be another fault than a camera pulled in
void NoteHiddenViewTarget(AWarPlayerCamera* camera, AWarPawn* pawn, const FVector& location, const FVector& worst, FLOAT deltaTime)
{
    bool hidden = false;
    for (INT i = 0; i < camera->HiddenActors.Num() && !hidden; i++)
        hidden = camera->HiddenActors(i) == pawn;
    static DOUBLE nextAt;
    if (appSeconds() < nextAt)
        return;
    // dev aid (EDAY_AIM_TRACE): every second of an aim, where the camera is against the pawn and what the pawn's flags say
    static const bool trace = std::getenv("EDAY_AIM_TRACE") != nullptr;
    if (trace && (pawn->bIsTargeting || hidden)) {
        FLOAT radius, height;
        pawn->GetCameraNoRenderCylinder(radius, height, 1, hidden);
        const FLOAT x = location.X - pawn->Location.X, y = location.Y - pawn->Location.Y;
        GLog->Logf(TEXT("aim trace: targeting %d, hidden by the camera %d (%d hidden in all), camera %d beside %d above the pawn (cylinder %d x %d), pulled in to %.2f, pawn hidden %d, "
                        "mesh hidden %d owner no see %d, mesh drawn %d ms ago, pawn %d ms ago, mode %s"),
                   static_cast<INT>(pawn->bIsTargeting), static_cast<INT>(hidden), camera->HiddenActors.Num(), static_cast<INT>(std::sqrt(x * x + y * y)),
                   static_cast<INT>(location.Z - pawn->Location.Z), static_cast<INT>(radius), static_cast<INT>(height), camera->PenetrationBlockedPct,
                   static_cast<INT>(pawn->bHidden), pawn->Mesh ? static_cast<INT>(pawn->Mesh->HiddenGame) : -1, pawn->Mesh ? static_cast<INT>(pawn->Mesh->bOwnerNoSee) : -1,
                   pawn->Mesh ? static_cast<INT>((GWorld->GetTimeSeconds() - pawn->Mesh->LastRenderTime) * 1000.f) : -1,
                   static_cast<INT>((GWorld->GetTimeSeconds() - pawn->LastRenderTime) * 1000.f), camera->CurrentCamMode ? *camera->CurrentCamMode->GetName() : TEXT("none"));
        nextAt = appSeconds() + 1.;
        return;
    }
    // (the other fault: aiming, not hidden by the camera, and still not drawn for half a second)
    if (!hidden && pawn->bIsTargeting && pawn->Mesh && GWorld->GetTimeSeconds() - pawn->Mesh->LastRenderTime > 0.5f) {
        nextAt = appSeconds() + 1.;
        GLog->Logf(TEXT("aiming pawn not drawn though the camera does not hide it: mesh last drawn %d ms ago, the pawn %d ms ago, camera %d units from it, hidden flags %d %d"),
                   static_cast<INT>((GWorld->GetTimeSeconds() - pawn->Mesh->LastRenderTime) * 1000.f),
                   static_cast<INT>((GWorld->GetTimeSeconds() - pawn->LastRenderTime) * 1000.f), static_cast<INT>(Size(location - pawn->Location)),
                   static_cast<INT>(pawn->bHidden), static_cast<INT>(pawn->Mesh->HiddenGame));
        return;
    }
    if (!hidden)
        return;
    nextAt = appSeconds() + 1.;
    FLOAT radius, height;
    pawn->GetCameraNoRenderCylinder(radius, height, 1, 1);
    const FLOAT x = location.X - pawn->Location.X, y = location.Y - pawn->Location.Y;
    GLog->Logf(TEXT("camera hides its pawn: camera %d units beside and %d above it (cylinder %d x %d), %d from the safe place, pulled in to %.2f (safe place %.2f), "
                    "frame %.0f ms, aiming %d, mode %s; feeler %d last met %s at %.2f"),
               static_cast<INT>(std::sqrt(x * x + y * y)), static_cast<INT>(location.Z - pawn->Location.Z), static_cast<INT>(radius), static_cast<INT>(height),
               static_cast<INT>(Size(location - worst)), camera->PenetrationBlockedPct, camera->WorstLocBlockedPct, deltaTime * 1000.f,
               static_cast<INT>(pawn->bIsTargeting), camera->CurrentCamMode ? *camera->CurrentCamMode->GetName() : TEXT("none"), GFeelerIndex,
               GFeelerActor != FName() ? *GFeelerActor.ToString() : TEXT("nothing"), GFeelerTime);
}

void ShowActor(AWarPlayerCamera* camera, const AActor* actor)
{
    for (INT i = camera->HiddenActors.Num() - 1; i >= 0; i--)
        if (camera->HiddenActors(i) == actor)
            camera->HiddenActors.Remove(i);
}

// pawns the camera is inside of are not drawn
void HidePawnsAtCamera(AWarPlayerCamera* camera, const APawn* visiblePawn, const FVector& location)
{
    for (APawn* pawn = GWorld->GetWorldInfo()->PawnList; pawn; pawn = pawn->NextPawn) {
        AWarPawn* const other = Cast<AWarPawn>(pawn);
        if (!other)
            continue;
        UBOOL bInside = 0;
        if (other->Health > 0 && !other->bHidden && !other->bDeleteMe && !other->bInStateReviving) {
            UBOOL bIsHidden = 0;
            for (INT i = 0; i < camera->HiddenActors.Num() && !bIsHidden; i++)
                bIsHidden = camera->HiddenActors(i) == other;
            FLOAT radius, height;
            other->GetCameraNoRenderCylinder(radius, height, visiblePawn == other, bIsHidden);
            FVector middle = other->Location;
            if (other->CoverAction >= CA_LeanLeft && other->CoverAction <= CA_StepRight) {
                const FVector neck = other->Mesh->GetBoneLocation(other->NeckBoneName);
                middle.X = neck.X;
                middle.Y = neck.Y;
            }
            const FLOAT x = location.X - middle.X, y = location.Y - middle.Y;
            bInside = y * y + x * x < radius * radius && location.Z < middle.Z + height && middle.Z - height < location.Z;
        }
        if (bInside)
            camera->HiddenActors.AddUniqueItem(other);
        else
            ShowActor(camera, other);
    }
}

}

// 821b1608
UBOOL UWarCameraMode::LockedToViewTarget(APawn* cameraTarget) { return bLockedToViewTarget; }
// 821b1688
UBOOL UWarCameraMode::UseDirectLookMode(APawn* cameraTarget) { return bDirectLook; }
// 821b1708
UBOOL UWarCameraMode::ShouldFollowTarget(APawn* cameraTarget, FLOAT& pitchInterpSpeed, FLOAT& yawInterpSpeed, FLOAT& rollInterpSpeed)
{
    return !bLockedToViewTarget && bFollowTarget;
}

// 821b1618
UBOOL UWarCam_Vehicle::LockedToViewTarget(APawn* cameraTarget) { return IsAssessing(cameraTarget) || bLockedToViewTarget; }
// 821b1698
UBOOL UWarCam_Vehicle::UseDirectLookMode(APawn* cameraTarget) { return !IsAssessing(cameraTarget) && bDirectLook; }
// 821b1728
UBOOL UWarCam_Vehicle::ShouldFollowTarget(APawn* cameraTarget, FLOAT& pitchInterpSpeed, FLOAT& yawInterpSpeed, FLOAT& rollInterpSpeed)
{
    if (LockedToViewTarget(cameraTarget) || IsAssessing(cameraTarget) || !bFollowTarget)
        return 0;
    pitchInterpSpeed = FollowingInterpSpeed_Pitch;
    yawInterpSpeed = FollowingInterpSpeed_Yaw;
    rollInterpSpeed = FollowingInterpSpeed_Roll;
    return 1;
}

// 821b17c0
void UWarCameraMode::GetBaseViewOffsets(APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High)
{
    FVector strafe = MakeVector(0.f, 0.f, 0.f);
    FVector run = strafe;
    const FLOAT speed = Size(viewedPawn->Velocity);
    if (speed > 0.f) {
        const FMatrix frame = MakeRotationMatrix(viewedPawn->Rotation);
        const FVector direction = viewedPawn->Velocity * (1.f / speed);
        strafe = GetMovementOffset(Dot(direction, AxisY(frame)), speed, StrafeOffsetScalingThreshold, StrafeRightAdjustment, StrafeLeftAdjustment);
        run = GetMovementOffset(Dot(direction, AxisX(frame)), speed, RunOffsetScalingThreshold, RunFwdAdjustment, RunBackAdjustment);
    }
    LastStrafeOffset = VInterpTo(LastStrafeOffset, strafe, deltaTime, IsZero(strafe) ? StrafeOffsetInterpSpeedOut : StrafeOffsetInterpSpeedIn);
    LastRunOffset = VInterpTo(LastRunOffset, run, deltaTime, IsZero(run) ? RunOffsetInterpSpeedOut : RunOffsetInterpSpeedIn);

    FRotator viewRotation = viewedPawn->Rotation;
    if (viewedPawn->Controller) {
        FVector viewLocation = {};
        viewedPawn->Controller->eventGetPlayerViewPoint(viewLocation, viewRotation);
    }
    const FVector offset = Rotate(Unrotate(LastRunOffset + LastStrafeOffset, viewedPawn->Rotation), viewRotation);

    CopyOffsets(ViewOffset, out_Low, out_Mid, out_High);
    const AWarPawn* const pawn = Cast<AWarPawn>(viewedPawn);
    if (pawn && pawn->bIsMirrored) {
        out_Low.Y = -out_Low.Y;
        out_Mid.Y = -out_Mid.Y;
        out_High.Y = -out_High.Y;
    }
    out_Low = out_Low + offset;
    out_Mid = out_Mid + offset;
    out_High = out_High + offset;
}

// 821b1cc0
void UWarCam_Turret::GetBaseViewOffsets(APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High)
{
    CopyOffsets(ViewOffset, out_Low, out_Mid, out_High);
    if (const AWarTurret* const turret = Cast<AWarTurret>(viewedPawn)) {
        out_Low = turret->CameraViewOffsetLow;
        out_Mid = turret->CameraViewOffsetMid;
        out_High = turret->CameraViewOffsetHigh;
    }
}

// 821b1e40
void UWarCam_TurretTargeting::GetBaseViewOffsets(APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High)
{
    const AWarTurret* const turret = Cast<AWarTurret>(viewedPawn);
    if (!turret) {
        UWarCam_Turret::GetBaseViewOffsets(viewedPawn, viewportConfig, deltaTime, out_Low, out_Mid, out_High);
        return;
    }
    out_Low = turret->CameraTargetingViewOffsetLow;
    out_Mid = turret->CameraTargetingViewOffsetMid;
    out_High = turret->CameraTargetingViewOffsetHigh;
}

// 821b1d58: the driver sits on the first seat
void UWarCam_Vehicle::GetBaseViewOffsets(APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High)
{
    if (const AWarVehicle* const vehicle = Cast<AWarVehicle>(viewedPawn))
        CopyOffsets(vehicle->Seats(0), out_Low, out_Mid, out_High);
    else
        CopyOffsets(ViewOffset, out_Low, out_Mid, out_High);
}

// 821b1f08: and the gunner on the second, whatever the seat of the pawn is
void UWarCam_VehicleTurret::GetBaseViewOffsets(APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High)
{
    const AWarWeaponPawn* const gunner = Cast<AWarWeaponPawn>(viewedPawn);
    if (gunner && gunner->MyVehicle)
        CopyOffsets(gunner->MyVehicle->Seats(1), out_Low, out_Mid, out_High);
    else
        CopyOffsets(ViewOffset, out_Low, out_Mid, out_High);
}

// 821b2000
void UWarCam_VehicleTurretTargeting::GetBaseViewOffsets(APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High)
{
    CopyOffsets(ViewOffset, out_Low, out_Mid, out_High);
}

// 821b2058
FVector UWarCam_CoverTargeting::GetCameraOriginOffset(APawn* targetPawn)
{
    const AWarPawn* const pawn = Cast<AWarPawn>(targetPawn);
    if (!pawn || (pawn->CoverAction != CA_LeanRight && pawn->CoverAction != CA_LeanLeft))
        return MakeVector(0.f, 0.f, 0.f);
    FVector offset = pawn->CoverType == CT_MidLevel ? LeanOriginOffsetLow : LeanOriginOffset;
    if (pawn->bIsMirrored)
        offset.Y = -offset.Y;
    return offset;
}

// 821ae3f8: looking up or down goes from the middle offset towards the low or the high one
FVector UWarCameraMode::GetViewOffset(APawn* viewedPawn, FLOAT deltaTime, FRotator& viewRotation)
{
    const BYTE config = GetViewportConfig(viewedPawn);
    FVector low = {}, mid = {}, high = {};
    GetBaseViewOffsets(viewedPawn, config, deltaTime, low, mid, high);
    low = low + ViewOffset_ViewportAdjustments[config].OffsetLow;
    mid = mid + ViewOffset_ViewportAdjustments[config].OffsetMid;
    high = high + ViewOffset_ViewportAdjustments[config].OffsetHigh;

    const FLOAT pitch = static_cast<FLOAT>(NormalizeAxis(viewRotation.Pitch));
    const APawn* const defaults = static_cast<APawn*>(viewedPawn->Class->GetDefaultObject());
    const FVector offset = pitch < 0.f ? (high - mid) * (pitch / defaults->ViewPitchMin) + mid : (low - mid) * (pitch / defaults->ViewPitchMax) + mid;

    struct {
        APawn* P;
        FVector ReturnValue;
    } parms = { viewedPawn, {} };
    SendEvent(this, TEXT("GetPawnRelativeOffset"), &parms);
    return offset + parms.ReturnValue;
}

// 821ae708
FRotator UWarCamMod_CameraBone::CalcDeltaRot(FRotator cameraRootRot, FRotator cameraBoneRot, FRotator pawnRot)
{
    // the bones look along their y axis
    const auto toView = [](const FRotator& rotation) {
        FMatrix m = MakeRotationMatrix(rotation);
        const FPlane x = m.XPlane;
        m.XPlane.X = m.YPlane.X;
        m.XPlane.Y = m.YPlane.Y;
        m.XPlane.Z = m.YPlane.Z;
        m.YPlane.X = -x.X;
        m.YPlane.Y = -x.Y;
        m.YPlane.Z = -x.Z;
        return MatrixRotator(m);
    };
    const FRotator root = toView(cameraRootRot);
    const FRotator bone = toView(cameraBoneRot);
    FRotator delta = {};
    delta.Pitch = NormalizeAxis(bone.Pitch - root.Pitch);
    delta.Yaw = NormalizeAxis(bone.Yaw - root.Yaw);
    delta.Roll = NormalizeAxis(bone.Roll - root.Roll);
    return delta;
}

// 821af000: a sum of one sine for each axis that fades out at the end
void UWarCamMod_ScreenShake::UpdateScreenShake(FLOAT deltaTime, FScreenShakeStruct& shake, FTPOV& outPOV)
{
    shake.TimeToGo -= deltaTime;
    if (!(0.f < shake.TimeToGo))
        return;
    const FLOAT left = Clamp01(shake.TimeToGo / shake.TimeDuration);
    FLOAT alpha = TargetingAlpha;
    if (shake.bOverrideTargetingDampening && CameraOwner && CameraOwner->PCOwner) {
        const AWarPawn* const pawn = Cast<AWarPawn>(CameraOwner->PCOwner->Pawn);
        if (pawn && pawn->bIsTargeting)
            alpha = shake.TargetingDampening;
    }
    const FLOAT scale = (3.f - left * 2.f) * alpha * left * left;
    if (!(0.f < scale))
        return;

    const auto swing = [deltaTime](FLOAT amplitude, FLOAT frequency, FLOAT& phase) {
        if (amplitude == 0.f)
            return 0.f;
        phase += frequency * deltaTime;
        return std::sin(phase) * amplitude;
    };
    if (!IsZero(shake.LocAmplitude)) {
        const FLOAT x = swing(shake.LocAmplitude.X, shake.LocFrequency.X, shake.LocSinOffset.X) * scale;
        const FLOAT y = swing(shake.LocAmplitude.Y, shake.LocFrequency.Y, shake.LocSinOffset.Y) * scale;
        const FLOAT z = swing(shake.LocAmplitude.Z, shake.LocFrequency.Z, shake.LocSinOffset.Z) * scale;
        outPOV.Location = outPOV.Location + Rotate(MakeVector(x, y, z), outPOV.Rotation);
    }
    if (!IsZero(shake.RotAmplitude)) {
        const FLOAT pitch = swing(shake.RotAmplitude.X, shake.RotFrequency.X, shake.RotSinOffset.X) * scale;
        const FLOAT yaw = swing(shake.RotAmplitude.Y, shake.RotFrequency.Y, shake.RotSinOffset.Y) * scale;
        const FLOAT roll = swing(shake.RotAmplitude.Z, shake.RotFrequency.Z, shake.RotSinOffset.Z) * scale;
        outPOV.Rotation.Pitch = static_cast<INT>(static_cast<FLOAT>(outPOV.Rotation.Pitch) + pitch);
        outPOV.Rotation.Yaw = static_cast<INT>(static_cast<FLOAT>(outPOV.Rotation.Yaw) + yaw);
        outPOV.Rotation.Roll = static_cast<INT>(static_cast<FLOAT>(outPOV.Rotation.Roll) + roll);
    }
    if (shake.FOVAmplitude != 0.f)
        outPOV.FOV += swing(shake.FOVAmplitude, shake.FOVFrequency, shake.FOVSinOffset) * scale;
}

// 821ae828: feelers from the safe place to the wanted one. the first pulls the camera in at once, the others
// slowly before it gets to a wall.
void AWarPlayerCamera::PreventCameraPenetration(APawn* p, FVector& worstLocation, FVector& desiredLocation, FLOAT deltaTime, FLOAT& distBlockedPct,
    FLOAT cameraExtentScale, UBOOL bSingleRayOnly)
{
    const FVector ray = desiredLocation - worstLocation;
    const FMatrix frame = MakeRotationMatrix(VectorRotation(ray));
    FLOAT hardBlocked = distBlockedPct;
    FLOAT softBlocked = distBlockedPct;
    FLOAT blocked = 1.f;
    const INT numRays = bSingleRayOnly && PenetrationAvoidanceFeelers.Num() > 1 ? 1 : PenetrationAvoidanceFeelers.Num();
    for (INT i = 0; i < numRays; i++) {
        const FPenetrationAvoidanceFeeler& feeler = PenetrationAvoidanceFeelers(i);
        const FVector turned = RotateAroundAxis(RotateAroundAxis(ray, feeler.AdjustmentRot.Yaw, AxisZ(frame)), feeler.AdjustmentRot.Pitch, AxisY(frame));
        const FVector end = worstLocation + turned;
        const FVector extent = feeler.Extent * cameraExtentScale;
        const DWORD flags = feeler.PawnWeight > 0.f ? TraceWorldAndPawns : TraceWorld;

        const auto checkHit = [&](const FCheckResult& hit) {
            if (!hit.Actor)
                return;
            APawn* const hitPawn = hit.Actor->GetAPawn();
            if (IsHitIgnored(p, hit, hitPawn))
                return;
            const FLOAT weight = hitPawn ? feeler.PawnWeight : feeler.WorldWeight;
            const FLOAT hitBlocked = (1.f - hit.Time) * (1.f - weight) + hit.Time;
            if (hitBlocked - blocked < 0.f) {
                blocked = hitBlocked;
                GFeelerActor = hit.Actor ? hit.Actor->GetFName() : FName();
                GFeelerTime = hit.Time;
                GFeelerIndex = i;
            }
        };
        FMemMark mark(GMem);
        if (feeler.PawnWeight >= 1.f || feeler.WorldWeight >= 1.f) {
            for (const FCheckResult* hit = GWorld->MultiLineCheck(GMem, end, worstLocation, extent, flags, p); hit; hit = hit->Next)
                checkHit(*hit);
        } else {
            FCheckResult hit;
            GWorld->SingleLineCheck(hit, p, end, worstLocation, flags, extent);
            checkHit(hit);
        }
        mark.Pop();
        if (i == 0)
            hardBlocked = blocked;
        else
            softBlocked = blocked;
    }

    // a frame longer than a blend's time would step past where the blend ends: the camera then jumps through the place the
    // feelers ask for, into its pawn, and the pawn is hidden. the disc's frames are shorter than both times.
    // EDAY_CAMERA_BLEND_AS_DISC=1: no limit
    static const bool asDisc = std::getenv("EDAY_CAMERA_BLEND_AS_DISC") != nullptr;
    const auto partOf = [&](FLOAT time) { return asDisc ? deltaTime / time : std::min(deltaTime / time, 1.f); };
    if (distBlockedPct < blocked)
        distBlockedPct += (blocked - distBlockedPct) * partOf(PenetrationBlendOutTime);
    else if (hardBlocked < distBlockedPct)
        distBlockedPct = hardBlocked;
    else if (softBlocked < distBlockedPct)
        distBlockedPct -= (distBlockedPct - softBlocked) * partOf(PenetrationBlendInTime);
    if (distBlockedPct < 1.f)
        desiredLocation = worstLocation + (desiredLocation - worstLocation) * distBlockedPct;
}

// 821aecc0: the camera sits beside the point it turns around, so it has to aim beside the point too
FVector AWarPlayerCamera::GetEffectiveFocusLoc(FVector& camLoc, FVector& focusLoc, FVector& viewOffset)
{
    const FVector toFocus = focusLoc - camLoc;
    const FLOAT distance = Size(toFocus);
    FLOAT yaw, pitch, yawDistance, pitchDistance;
    GetFocusTurn(viewOffset.X, viewOffset.Y, distance, yaw, yawDistance);
    GetFocusTurn(viewOffset.X, viewOffset.Z, distance, pitch, pitchDistance);
    const FMatrix frame = MakeRotationMatrix(VectorRotation(toFocus));
    const FVector turned = RotateAroundAxis(RotateAroundAxis(toFocus, static_cast<INT>(yaw), AxisZ(frame)), static_cast<INT>(-pitch), AxisY(frame));
    return camLoc + SafeNormal(turned) * (distance + yawDistance + pitchDistance);
}

// 821af3a8: with two players side by side the same angle would show too much
FLOAT AWarPlayerCamera::AdjustFOVForViewport(FLOAT inHorizFOV, APawn* cameraTargetPawn)
{
    const ULocalPlayer* const player = GetLocalPlayer(cameraTargetPawn);
    UGameViewportClient* const viewport = player ? player->ViewportClient : nullptr;
    if (!viewport || viewport->SplitscreenType != eSST_2P_VERTICAL)
        return inHorizFOV;
    FVector2D size = {};
    viewport->GetViewportSize(size);
    const FLOAT aspect = player->Size.X * size.X / (player->Size.Y * size.Y);
    return std::atan(aspect / (size.X / size.Y) * std::tan(inHorizFOV * 0.5f * (Pi / 180.f))) * 360.f / Pi;
}

// 821b1568
FLOAT AWarPlayerCamera::GetWarCamFOV(APawn* cameraTargetPawn)
{
    if (bUseForcedCamFOV)
        return AdjustFOVForViewport(ForcedCamFOV, cameraTargetPawn);
    struct {
        APawn* ViewedPawn;
        FLOAT ReturnValue;
    } parms = { cameraTargetPawn, 0.f };
    SendEvent(CurrentCamMode, TEXT("GetDesiredFOV"), &parms);
    return AdjustFOVForViewport(parms.ReturnValue, cameraTargetPawn);
}

// 821b14f8
void AWarPlayerCamera::EndTurn()
{
    bDoingACameraTurn = 0;
    if (!bTurnAlignTargetWhenFinished || !PCOwner)
        return;
    FRotator rotation = PCOwner->Rotation;
    rotation.Yaw = LastPostCamTurnYaw;
    PCOwner->SetRotation(rotation);
}

// 821b07d8: moves up and back until the point can be seen, then turns to it
void AWarPlayerCamera::AdjustToFocusPoint(APawn* p, FLOAT deltaTime, FVector& camLoc, FRotator& camRot)
{
    if (FocusPoint.bAdjustCamera) {
        // the rest of a turn that the limits of the player's view did not let through
        if (0.f < LeftoverPitchAdjustment)
            camRot.Pitch = static_cast<INT>(static_cast<FLOAT>(camRot.Pitch) + LeftoverPitchAdjustment);
        LeftoverPitchAdjustment = 0.f;
        return;
    }

    const FLOAT speed = GetFocusSpeed(this, FocusPoint.FocusLoc);
    FLOAT height = 0.f;
    if (!ShouldFocus(this, FocusPoint.FocusLoc, camLoc, camRot) || !FindFocusHeight(this, p, camLoc, camRot, height)) {
        if (LastHeightAdjustment != 0.f) {
            LastHeightAdjustment = FInterpTo(LastHeightAdjustment, 0.f, deltaTime, speed);
            camLoc = camLoc + GetBackOff(this, LastHeightAdjustment, camRot);
        }
        if (LastPitchAdjustment != 0.f) {
            LastPitchAdjustment = FInterpTo(LastPitchAdjustment, 0.f, deltaTime, speed);
            camRot.Pitch = static_cast<INT>(static_cast<FLOAT>(camRot.Pitch) + LastPitchAdjustment);
        }
        if (LastYawAdjustment != 0.f) {
            LastYawAdjustment = FInterpTo(LastYawAdjustment, 0.f, deltaTime, speed);
            camRot.Yaw = static_cast<INT>(static_cast<FLOAT>(camRot.Yaw) + LastYawAdjustment);
        }
        return;
    }

    LastHeightAdjustment = FInterpTo(LastHeightAdjustment, height, deltaTime, speed);
    camLoc = camLoc + GetBackOff(this, LastHeightAdjustment, camRot);

    const FVector toFocus = FocusPoint.FocusLoc - camLoc;
    const FLOAT yaw = static_cast<FLOAT>(GetYawBetween(RotatorVector(camRot), toFocus));
    if (FocusPoint.InFocusFOV.X * UnitsPerDegree < std::fabs(yaw))
        LastYawAdjustment = FInterpTo(LastYawAdjustment, GetAngleOutsideFocus(yaw, FocusPoint.InFocusFOV.X * UnitsPerDegree), deltaTime, speed);
    camRot.Yaw = static_cast<INT>(LastYawAdjustment + static_cast<FLOAT>(camRot.Yaw));
    const FLOAT pitch = static_cast<FLOAT>(NormalizeAxis(VectorRotation(toFocus).Pitch - camRot.Pitch));
    if (FocusPoint.InFocusFOV.Y * UnitsPerDegree < std::fabs(pitch))
        LastPitchAdjustment = FInterpTo(LastPitchAdjustment, GetAngleOutsideFocus(pitch, FocusPoint.InFocusFOV.Y * UnitsPerDegree), deltaTime, speed);
    camRot.Pitch = static_cast<INT>(LastPitchAdjustment + static_cast<FLOAT>(camRot.Pitch));
}

// 821b0ee8: the same for points that turn the player's own view, before the offset of the camera is added
void AWarPlayerCamera::AdjustToFocusPointKeepingTargetInView(APawn* p, FLOAT deltaTime, FVector& camLoc, FRotator& camRot, FVector& viewOffset)
{
    if (!p || !FocusPoint.bAdjustCamera)
        return;
    APlayerController* const player = Cast<APlayerController>(p->Controller);
    NormalizeInPlace(camRot);
    const FRotator start = camRot;
    const FLOAT startPitch = static_cast<FLOAT>(start.Pitch);
    const FVector focus = bFocusPointSet ? GetEffectiveFocusLoc(camLoc, FocusPoint.FocusLoc, viewOffset) : FVector{};
    const FLOAT speed = GetFocusSpeed(this, focus);

    if (!ShouldFocus(this, focus, camLoc, camRot)) {
        if (LastPitchAdjustment != 0.f) {
            LastPitchAdjustment = FInterpTo(LastPitchAdjustment, 0.f, deltaTime, speed);
            camRot.Pitch = static_cast<INT>(static_cast<FLOAT>(camRot.Pitch) + LastPitchAdjustment);
            LimitPitch(p, player, startPitch, camRot);
            LeftoverPitchAdjustment = LastPitchAdjustment - static_cast<FLOAT>(camRot.Pitch - start.Pitch);
        }
        if (LastYawAdjustment != 0.f) {
            LastYawAdjustment = FInterpTo(LastYawAdjustment, 0.f, deltaTime, speed);
            camRot.Yaw = static_cast<INT>(static_cast<FLOAT>(camRot.Yaw) + LastYawAdjustment);
        }
        return;
    }

    const FLOAT yaw = static_cast<FLOAT>(GetYawBetween(RotatorVector(camRot), focus - camLoc));
    if (!(std::fabs(yaw) <= FocusPoint.InFocusFOV.X * UnitsPerDegree)) {
        const FLOAT target = GetAngleOutsideFocus(yaw, FocusPoint.InFocusFOV.X * UnitsPerDegree);
        // the shorter way round
        if (LastYawAdjustment - target > 32768.f)
            LastYawAdjustment -= 65536.f;
        else if (LastYawAdjustment - target < -32768.f)
            LastYawAdjustment += 65536.f;
        LastYawAdjustment = FInterpTo(LastYawAdjustment, target, deltaTime, speed);
    }
    camRot.Yaw = static_cast<INT>(static_cast<FLOAT>(camRot.Yaw) + LastYawAdjustment);
    const FLOAT pitch = static_cast<FLOAT>(NormalizeAxis(VectorRotation(focus - camLoc).Pitch - camRot.Pitch));
    if (FocusPoint.InFocusFOV.Y * UnitsPerDegree < std::fabs(pitch))
        LastPitchAdjustment = FInterpTo(LastPitchAdjustment, GetAngleOutsideFocus(pitch, FocusPoint.InFocusFOV.Y * UnitsPerDegree), deltaTime, speed);
    camRot.Pitch = static_cast<INT>(static_cast<FLOAT>(camRot.Pitch) + LastPitchAdjustment);
    LimitPitch(p, player, startPitch, camRot);
    LeftoverPitchAdjustment = LastPitchAdjustment - static_cast<FLOAT>(camRot.Pitch - start.Pitch);
    LastYawAdjustment = static_cast<FLOAT>(camRot.Yaw - start.Yaw);
}

namespace {

// the place the camera turns around and the way it looks before anything is added
void GetIdealOrigin(AWarPlayerCamera* camera, APawn* pawn, AWarPawn* warPawn, FVector& origin, FRotator& rotation)
{
    UWarCameraMode* const mode = camera->CurrentCamMode;
    const UBOOL bLocked = mode->LockedToViewTarget(pawn);
    if (bLocked) {
        struct {
            FVector Location;
            FRotator Rotation;
        } parms = { origin, rotation };
        SendEvent(pawn, TEXT("GetActorEyesViewPoint"), &parms);
        origin = parms.Location;
        rotation = parms.Rotation;
        if (!warPawn)
            return;
    } else {
        rotation = camera->Rotation;
        if (!warPawn) {
            origin = pawn->eventGetPawnViewLocation();
            return;
        }
    }
    if (warPawn->SpecialMove == SM_MidLvlJumpOver) {
        if (UWarSpecialMove_MidLvlJumpOver* const move = Cast<UWarSpecialMove_MidLvlJumpOver>(warPawn->SpecialMoves(SM_MidLvlJumpOver)))
            origin = move->GetIdealCameraOrigin();
        return;
    }
    if (bLocked && mode == camera->WarCamDeath) {
        rotation = warPawn->PCRotationWhenKilled;
        return;
    }
    origin = pawn->Location;
    origin.Z += pawn->BaseEyeHeight;
    if (bLocked)
        origin = origin + Rotate(mode->GetCameraOriginOffset(warPawn), warPawn->Rotation);
}

// a turn that a script asked for, slow at both ends
void UpdateCameraTurn(AWarPlayerCamera* camera, FLOAT deltaTime, FRotator& rotation)
{
    if (!camera->bDoingACameraTurn)
        return;
    camera->TurnCurTime += deltaTime;
    const FLOAT done = Clamp01((camera->TurnCurTime - camera->TurnDelay) / camera->TurnTotalTime);
    if (done >= 1.f)
        camera->EndTurn();
    const FLOAT half = done < 0.5f ? done * 2.f : (done - 1.f) * 2.f;
    const FLOAT alpha = done < 0.5f ? half * half * 0.5f : 1.f - half * half * 0.5f;
    rotation.Yaw += static_cast<INT>(static_cast<FLOAT>(camera->TurnEndAngle - camera->TurnStartAngle) * alpha + static_cast<FLOAT>(camera->TurnStartAngle));
    camera->LastPostCamTurnYaw = rotation.Yaw;
}

// looking to the side from a vehicle, and back again
void UpdateDirectLook(AWarPlayerCamera* camera, APawn* pawn, FLOAT deltaTime, FRotator& rotation)
{
    if (!camera->CurrentCamMode->UseDirectLookMode(pawn))
        return;
    const UBOOL bStanding = SizeSquared(pawn->Velocity) <= MovingSpeedSquared;
    FRotator target = bStanding ? pawn->Rotation : VectorRotation(pawn->Velocity);
    if (camera->DirectLookYaw == 0 && !camera->bDoingDirectLook)
        return;
    target.Yaw = NormalizeAxis(camera->DirectLookYaw + target.Yaw);
    rotation = RInterpTo(rotation, target, deltaTime, camera->DirectLookInterpSpeed);
    if (camera->DirectLookYaw != 0) {
        camera->bDoingDirectLook = 1;
    } else {
        const INT difference = rotation.Yaw - target.Yaw;
        if ((difference < 0 ? -difference : difference) < (bStanding ? LookToleranceStanding : LookToleranceMoving))
            camera->bDoingDirectLook = 0;
    }
}

void FollowMovement(UWarCameraMode* mode, APawn* pawn, FLOAT deltaTime, FRotator& rotation)
{
    if (mode->LockedToViewTarget(pawn) || !(MovingSpeedSquared < SizeSquared(pawn->Velocity)))
        return;
    FLOAT pitchSpeed = 0.f, yawSpeed = 0.f, rollSpeed = 0.f;
    if (!mode->ShouldFollowTarget(pawn, pitchSpeed, yawSpeed, rollSpeed))
        return;
    FLOAT scale = 1.f;
    if (0.f < mode->FollowingCameraVelThreshold) {
        scale = Size(pawn->Velocity) / mode->FollowingCameraVelThreshold;
        if (1.f - scale < 0.f)
            scale = 1.f;
    }
    rotation = InterpolateRotation(rotation, VectorRotation(pawn->Velocity), deltaTime, scale * pitchSpeed, scale * yawSpeed, scale * rollSpeed);
}

// a place in or at the pawn that is never inside of a wall
FVector UpdateWorstLocation(AWarPlayerCamera* camera, APawn* pawn, FLOAT deltaTime)
{
    struct {
        APawn* TargetPawn;
        FVector ReturnValue;
    } parms = { pawn, {} };
    SendEvent(camera->CurrentCamMode, TEXT("GetCameraWorstCaseLoc"), &parms);
    FVector local = Unrotate(parms.ReturnValue - pawn->Location, pawn->Rotation);
    if (!camera->bResetCameraInterpolation)
        local = VInterpTo(camera->LastWorstLocationLocal, local, deltaTime, camera->WorstLocInterpSpeed);
    camera->LastWorstLocationLocal = local;
    return Rotate(local, pawn->Rotation) + pawn->Location;
}

}

// 821af800
void AWarPlayerCamera::PlayerUpdateCameraNative(APawn* p, FLOAT deltaTime, FTViewTarget& outVT)
{
    AWarPawn* const warPawn = Cast<AWarPawn>(p);
    APawn* visiblePawn = warPawn;
    if (!warPawn)
        if (const AVehicle* const vehicle = Cast<AVehicle>(p))
            visiblePawn = Cast<AWarPawn>(vehicle->Driver);

    FVector hijackedLocation = {};
    FRotator hijackedRotation = {};
    const UBOOL bHijacked = CurrentCamMode->bCanHijackCamera && HijackCamera(CurrentCamMode, deltaTime, p, hijackedLocation, hijackedRotation, this);

    FVector idealOrigin = {};
    FRotator idealRotation = {};
    GetIdealOrigin(this, p, warPawn, idealOrigin, idealRotation);
    FVector origin = bResetCameraInterpolation ? idealOrigin : VInterpTo(LastActualCameraOrigin, idealOrigin, deltaTime, CurrentCamMode->LazyCamSpeed);
    LastActualCameraOrigin = origin;
    FRotator rotation = idealRotation;
    const AWarPC* const player = Cast<AWarPC>(PCOwner);
    if (player && player->bIsSpectating && !bResetCameraInterpolation)
        rotation = RInterpTo(LastActualCameraOriginRot, idealRotation, deltaTime, SpectatorCameraRotInterpSpeed);
    LastActualCameraOriginRot = rotation;

    APawn* focusPawn = p;
    SendEvent(this, TEXT("UpdateFocusPoint"), &focusPawn);
    AdjustToFocusPointKeepingTargetInView(p, deltaTime, origin, rotation, LastViewOffset);
    FVector viewOffset = CurrentCamMode->GetViewOffset(p, deltaTime, rotation);
    outVT.POV.FOV = GetWarCamFOV(p);
    outVT.POV.Rotation = rotation;
    UpdateCameraTurn(this, deltaTime, outVT.POV.Rotation);

    if (!bResetCameraInterpolation && 0.f < CurrentCamMode->BlendTime) {
        const FLOAT speed = 1.f / CurrentCamMode->BlendTime;
        outVT.POV.FOV = FInterpTo(LastCamFOV, outVT.POV.FOV, deltaTime, speed);
        viewOffset = VInterpTo(LastViewOffset, viewOffset, deltaTime, speed);
    }
    LastCamFOV = outVT.POV.FOV;
    LastViewOffset = viewOffset;

    if (!bDoingACameraTurn) {
        UpdateDirectLook(this, p, deltaTime, outVT.POV.Rotation);
        FollowMovement(CurrentCamMode, p, deltaTime, outVT.POV.Rotation);
    }
    FVector location = Rotate(viewOffset, outVT.POV.Rotation) + origin;
    AdjustToFocusPoint(p, deltaTime, location, outVT.POV.Rotation);
    outVT.POV.Location = location;
    LastPreModifierCameraRot = outVT.POV.Rotation;
    struct {
        FLOAT DeltaTime;
        FTPOV OutPOV;
    } parms = { deltaTime, outVT.POV };
    SendEvent(this, TEXT("ApplyCameraModifiers"), &parms);
    outVT.POV = parms.OutPOV;

    if (bHijacked) {
        outVT.POV.Location = hijackedLocation;
        outVT.POV.Rotation = hijackedRotation;
        const APawn* hiddenPawn = nullptr;
        if (warPawn && !PCOwner->Pawn && Role == ROLE_Authority) {
            HiddenActors.AddUniqueItem(warPawn);
            hiddenPawn = warPawn;
        }
        if (PCOwner->LocalPlayerController())
            for (APawn* pawn = GWorld->GetWorldInfo()->PawnList; pawn; pawn = pawn->NextPawn)
                if (pawn != hiddenPawn && Cast<AWarPawn>(pawn))
                    ShowActor(this, pawn);
        return;
    }

    FVector worstLocation = UpdateWorstLocation(this, p, deltaTime);
    if (CurrentCamMode->bValidateWorstLoc)
        PreventCameraPenetration(p, idealOrigin, worstLocation, deltaTime, WorstLocBlockedPct, WorstLocPenetrationExtentScale, 1);
    else
        WorstLocBlockedPct = 0.f;
    const UBOOL bSingleRay = !CurrentCamMode->bDoPredictiveAvoidance
        || (warPawn && warPawn->CustomCameraAnimProperties.bSingleRayPenetrationOnly && IsPlayingCustomCameraAnim(warPawn));
    PreventCameraPenetration(p, worstLocation, outVT.POV.Location, deltaTime, PenetrationBlockedPct, PenetrationExtentScale, bSingleRay);
    if (PCOwner->LocalPlayerController()) {
        HidePawnsAtCamera(this, visiblePawn, outVT.POV.Location);
        if (warPawn)
            NoteHiddenViewTarget(this, warPawn, outVT.POV.Location, worstLocation, deltaTime);
    }
}
