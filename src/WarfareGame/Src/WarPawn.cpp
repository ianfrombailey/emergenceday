// state, aiming and matinee control of the game's pawns.
#include <cmath>

#include "UnClass.h"
#include "UnNavigation.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"

namespace {

// a yaw of -2 to 2 is a full turn
FLOAT WrapAim(FLOAT aim)
{
    while (aim >= 2.f)
        aim -= 4.f;
    while (aim < -2.f)
        aim += 4.f;
    return aim;
}

// 821eeac8
FLOAT InterpAim(FLOAT speed, const FLOAT& current, const FLOAT& target, const FLOAT& deltaTime)
{
    if (deltaTime == 0.f || current == target)
        return current;
    const FLOAT delta = WrapAim(target - current);
    if (delta * delta < 0.0001)
        return target;
    const FLOAT step = deltaTime * speed;
    return WrapAim((step < 0.f ? 0.f : step >= 1.f ? 1.f : step) * delta + current);
}

}

// 821eeba8
void AWarPawn::UpdateAimOffset(FVector2D newAimOffsetPct, FLOAT deltaTime)
{
    AimOffsetPct.X = InterpAim(16.f, AimOffsetPct.X, newAimOffsetPct.X, deltaTime);
    AimOffsetPct.Y = InterpAim(16.f, AimOffsetPct.Y, newAimOffsetPct.Y, deltaTime);
    if (!bCanDo360AimingInCover)
        return;

    const UBOOL was360Aiming = bDoing360Aiming;
    const UBOOL inTransition = bDoingMirrorTransition;
    const UBOOL wantedMirrored = bWantsToBeMirrored;
    bDoing360Aiming = 0;
    BYTE direction;
    if (Health > 0 && CoverType != CT_None && SpecialMove != SM_CoverRun
        && Simulate360Aiming(was360Aiming, AimOffsetPct, CoverType, direction)) {
        // turns to the other side first
        const bool turns = (direction == CD_Left && !wantedMirrored) || (direction == CD_Right && wantedMirrored);
        if (turns && !inTransition)
            eventSetMirroredSide(direction == CD_Left);
        if (was360Aiming || (!turns && !bDoingMirrorTransition))
            bDoing360Aiming = 1;
    }
    if (static_cast<UBOOL>(bDoing360Aiming) != was360Aiming)
        eventOn360AimingChangeNotify();
}

// 821eed30: whether the pawn aims away from the wall, and over which shoulder
UBOOL AWarPawn::Simulate360Aiming(UBOOL bCurrentlyDoing360Aiming, FVector2D testAimOffsetPct, BYTE testCoverType, BYTE& outCoverDirection)
{
    constexpr FLOAT kBack = 2.35f - 4.f;
    const FLOAT edge = testCoverType == CT_MidLevel ? 0.9f : 0.6f;
    const FLOAT aim = testAimOffsetPct.X;
    const bool inFront = !(aim > edge - 0.1f) && !(aim < -(edge - 0.1f));
    const bool nearFront = !(aim > edge + 0.1f) && !(aim < -(edge + 0.1f));
    if (inFront || (!bCurrentlyDoing360Aiming && nearFront))
        return 0;
    if (!bIsMirrored)
        outCoverDirection = aim > kBack && aim < 0.f ? CD_Left : CD_Right;
    else
        outCoverDirection = aim < -kBack && aim > 0.f ? CD_Right : CD_Left;
    return 1;
}

// 821bdf48: makes the text for the development tools. nothing sends it in this build.
void AWarPawn::GetCoverInfo()
{
    FString text;
    if (CoverType == CT_None || !CurrentLink || CurrentSlotIdx < 0) {
        text = TEXT("UNREAL!CoverInfo:0");
        return;
    }
    const FString link = CurrentLink->GetOutermost()->GetName() + TEXT(".") + CurrentLink->GetName();
    text = Printf(TEXT("UNREAL!CoverInfo:%s|%d"), *link, CurrentSlotIdx);
}

// 821be5b0: one text per streamed level in the wanted state (Visible, Loaded, UnLoaded, NotLoaded or All). nothing sends them in this build.
void AWarPawn::GetStreamingInfo(const FString& levelStatus)
{
    FString text;
    const TArray<ULevelStreaming*>& streaming = GWorld->GetWorldInfo()->StreamingLevels;
    for (INT i = 0; i < streaming.Num(); i++) {
        const ULevelStreaming* level = streaming(i);
        if (!level || level->PackageName == FName() || level->PackageName == GWorld->GetOutermost()->GetFName())
            continue;
        const FString name = level->PackageName.ToString();
        const TCHAR* status;
        if (!level->LoadedLevel || level->bHasUnloadRequestPending) {
            status = UObject::StaticFindObject(UPackage::StaticClass(), ANY_PACKAGE, *name) ? TEXT("UnLoaded") : TEXT("NotLoaded");
        } else {
            status = TEXT("Loaded");
            for (INT n = 0; n < GWorld->Levels.Num(); n++) {
                if (GWorld->Levels(n) == level->LoadedLevel) {
                    status = TEXT("Visible");
                    break;
                }
            }
        }
        if (appStricmp(*levelStatus, status) == 0)
            text = Printf(TEXT("UNREAL!StreamInfo:%s"), *name);
        else if (appStricmp(*levelStatus, TEXT("All")) == 0)
            text = Printf(TEXT("UNREAL!StreamAll:%s,%s"), *name, status);
    }
}

// 821f1d48
void AWarPawn::ReduceConstraintLimits() { ScaleLimitTimeToGo = TimeToScaleLimits; }

// 821f18c8
void AWarPawn::MAT_BeginAnimControl(const TArray<UAnimSet*>& inAnimSets)
{
    if (!Mesh)
        return;
    for (INT i = 0; i < inAnimSets.Num(); i++)
        Mesh->AnimSets.AddItem(inAnimSets(i));
    MATAnimSets = inAnimSets;
}

// 821f19f0
void AWarPawn::MAT_SetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition, UBOOL bFireNotifies)
{
    for (INT i = 0; i < BodyStanceNodes.Num(); i++) {
        if (BodyStanceNodes(i) && BodyStanceNodes(i)->NodeName == slotName)
            BodyStanceNodes(i)->MAT_SetAnimPosition(channelIndex, inAnimSeqName, inPosition, bFireNotifies);
    }
}

// 821f1aa0
void AWarPawn::MAT_SetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos)
{
    for (INT i = 0; i < slotInfos.Num(); i++) {
        for (INT j = 0; j < BodyStanceNodes.Num(); j++) {
            if (BodyStanceNodes(j) && BodyStanceNodes(j)->NodeName == slotInfos(i).SlotName)
                BodyStanceNodes(j)->MAT_SetAnimWeights(slotInfos(i));
        }
    }
}

// 821f1b58: takes the sets of the matinee off the mesh again. the original also reads one entry past the end of its list
void AWarPawn::MAT_FinishAnimControl()
{
    for (INT i = Mesh->AnimSets.Num() - 1; i >= 0; i--) {
        for (INT j = MATAnimSets.Num() - 1; j >= 0; j--) {
            if (Mesh->AnimSets(i) == MATAnimSets(j)) {
                Mesh->AnimSets.Remove(i);
                break;
            }
        }
    }
    MATAnimSets.Empty();
}

// 821fad70: the space around the pawn where the camera does not draw it
void AWarPawn::GetCameraNoRenderCylinder(FLOAT& radius, FLOAT& height, UBOOL bViewTarget, UBOOL bHiddenLocally)
{
    const bool low = CoverType == CT_MidLevel && (CoverAction != CA_PopUp || bDoing360Aiming);
    const auto& cylinder = low ? (bViewTarget ? CameraNoRenderCylinder_Low_ViewTarget : CameraNoRenderCylinder_Low)
                               : (bViewTarget ? CameraNoRenderCylinder_High_ViewTarget : CameraNoRenderCylinder_High);
    radius = cylinder.Radius;
    height = cylinder.Height;
    if (bHiddenLocally) {
        radius = CameraNoRenderCylinder_FlickerBuffer.Radius + radius;
        height = CameraNoRenderCylinder_FlickerBuffer.Height + height;
    }
}

// 821c4258
void AWarPawn::execIsInCover(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CoverType != CT_None && CurrentLink && CurrentSlotIdx >= 0;
}

// 821c49f8
void AWarPawn::execGetCoverInfo(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    GetCoverInfo();
}

// 821c4a78
void AWarPawn::execGetStreamingInfo(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(levelStatus);
    P_FINISH;
    GetStreamingInfo(levelStatus);
}

// 821c4b58
void AWarPawn::execUpdateAimOffset(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector2D, newAimOffsetPct);
    P_GET_FLOAT(deltaTime);
    P_FINISH;
    UpdateAimOffset(newAimOffsetPct, deltaTime);
}

// 821c4c28
void AWarPawn::execSimulate360Aiming(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bCurrentlyDoing360Aiming);
    P_GET_STRUCT(FVector2D, testAimOffsetPct);
    P_GET_BYTE(testCoverType);
    P_GET_BYTE_REF(outCoverDirection);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = Simulate360Aiming(bCurrentlyDoing360Aiming, testAimOffsetPct, testCoverType, *outCoverDirection);
}

// 821c4dc0
void AWarPawn::execReduceConstraintLimits(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ReduceConstraintLimits();
}

// 821c4e40
void AWarPawn::execIsLeaning(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(action);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = action == CA_LeanLeft || action == CA_LeanRight || action == CA_StepLeft || action == CA_StepRight || action == CA_PopUp;
}

// 821c4f08
void AWarPawn::execIsPoppingUp(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CoverAction == CA_PopUp || (CoverAction != CA_BlindUp && CoverDirection == CD_Up);
}

// 821c5158
void AWarPawn::execIsEvading(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SpecialMove == SM_EvadeFwd || SpecialMove == SM_EvadeBwd || SpecialMove == SM_EvadeLt || SpecialMove == SM_EvadeRt;
}

// 821c5208
void AWarPawn::execIsDoingMove2IdleTransition(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SpecialMove == SM_Run2Idle || SpecialMove == SM_Walk2Idle;
}

// 821c53c0
void AWarPawn::execIsReloadingWeapon(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = FiringMode == 1 || FiringMode == 8 || FiringMode == 9 || FiringMode == 10;
}

// 821c5468
void AWarPawn::execMAT_BeginAnimControl(FFrame& Stack, RESULT_DECL)
{
    TArray<UAnimSet*> inAnimSets;
    Stack.Step(Stack.Object, &inAnimSets);
    P_FINISH;
    MAT_BeginAnimControl(inAnimSets);
}

// 821c5520
void AWarPawn::execMAT_SetAnimPosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(slotName);
    P_GET_INT(channelIndex);
    P_GET_NAME(inAnimSeqName);
    P_GET_FLOAT(inPosition);
    P_GET_UBOOL(bFireNotifies);
    P_FINISH;
    MAT_SetAnimPosition(slotName, channelIndex, inAnimSeqName, inPosition, bFireNotifies);
}

// 821c56c0
void AWarPawn::execMAT_SetAnimWeights(FFrame& Stack, RESULT_DECL)
{
    TArray<FAnimSlotInfo> slotInfos;
    Stack.Step(Stack.Object, &slotInfos);
    P_FINISH;
    MAT_SetAnimWeights(slotInfos);
}

// 821c5778
void AWarPawn::execMAT_FinishAnimControl(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    MAT_FinishAnimControl();
}

// 821c57f8
void AWarPawn::execGetCameraNoRenderCylinder(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT_REF(radius);
    P_GET_FLOAT_REF(height);
    P_GET_UBOOL(bViewTarget);
    P_GET_UBOOL(bHiddenLocally);
    P_FINISH;
    GetCameraNoRenderCylinder(*radius, *height, bViewTarget, bHiddenLocally);
}

// 821f7ba8
void APawn_GeistWretch::MarkEndPoints(ANavigationPoint* endAnchor, AActor*, const FVector&)
{
    if (endAnchor)
        endAnchor->bEndPoint = 1;
    bCanClimbCeilings = 1;
}
