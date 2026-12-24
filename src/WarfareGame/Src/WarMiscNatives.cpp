// script natives that do their work themselves.
#include "UnClass.h"
#include "UnFullScreenMovie.h"
#include "UnNetwork.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"

#include <cmath>

// the found tags are bits, three in each profile setting
constexpr INT PSI_FirstCogTagGroup = 0x50;
constexpr INT NumCogTagGroups = 12;
constexpr INT TagsPerGroup = 3;
constexpr INT AllTagsOfGroup = 7;

// 821d9178
void UWarGameSettings::execSaveInvertLook(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bInvert);
    P_FINISH;
    InvertLook.bValue = bInvert;
    SaveConfig();
}

// 821ca470
void AWarPC::execGetCurrentMovie(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR_REF(movieName);
    P_FINISH;
    if (GFullScreenMovie->GameThreadIsMoviePlaying(TEXT("")))
        *movieName = GFullScreenMovie->GameThreadGetLastMovieName();
    else
        *movieName = FString(TEXT(""));
}

// 821c9dc8
void AWarPC::execMaskMacAddress(FFrame& Stack, RESULT_DECL)
{
    BYTE address[256] = {};
    Stack.Step(Stack.Object, address);
    P_FINISH;
    *static_cast<FString*>(Result) = MakeMaskedMacAddress(address);
}

// 821c9d28
void AWarPC::execGetMacAddress(FFrame& Stack, RESULT_DECL)
{
    BYTE address[256] = {};
    Stack.Step(Stack.Object, address);
    P_FINISH;
    GetByteMacAddress(address);
}

// 821c7850
void UWarProfileSettings::execGetNumCogTagsCollected(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    INT count = 0;
    for (INT id = PSI_FirstCogTagGroup; id < PSI_FirstCogTagGroup + NumCogTagGroups; id++) {
        INT tags = 0;
        GetProfileSettingValueInt(id, tags);
        for (INT i = 0; i < TagsPerGroup; i++)
            count += (tags >> i) & 1;
    }
    *static_cast<INT*>(Result) = count;
}

// 821c7740
void UWarProfileSettings::execGiveCogTag(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(tagType);
    P_FINISH;
    const INT id = PSI_FirstCogTagGroup + tagType / TagsPerGroup;
    INT tags = 0;
    GetProfileSettingValueInt(id, tags);
    SetProfileSettingValueInt(id, tags | 1 << tagType % TagsPerGroup);
}

// 821c7658
void UWarProfileSettings::execHasAllCogTagsInGroup(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(tagType);
    P_FINISH;
    INT tags = 0;
    GetProfileSettingValueInt(PSI_FirstCogTagGroup + tagType / TagsPerGroup, tags);
    *static_cast<UBOOL*>(Result) = (tags & AllTagsOfGroup) == AllTagsOfGroup;
}

// 821c7560
void UWarProfileSettings::execHasCogTag(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(tagType);
    P_FINISH;
    INT tags = 0;
    GetProfileSettingValueInt(PSI_FirstCogTagGroup + tagType / TagsPerGroup, tags);
    *static_cast<UBOOL*>(Result) = tags & 1 << tagType % TagsPerGroup;
}

// 821db238
void USeqAct_AIMove::execReachedGoal(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AWarAI_Drone, ai);
    P_FINISH;
    for (INT i = 0; i < AITargets.Num(); i++)
        if (AITargets(i) == ai)
            AITargets.Remove(i--, 1);
}

// 821e3220
void UWarSpecialMove::execSetFacePreciseRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, rotationToFace);
    P_GET_FLOAT(interpolationTime);
    P_FINISH;
    PreciseRotationInterpolationTime = interpolationTime;
    PreciseRotation = rotationToFace;
    bReachPreciseRotation = 1;
    bReachedPreciseRotation = 0;
}

// 821e3168
void UWarSpecialMove::execSetReachPreciseDestination(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, destinationToReach);
    P_FINISH;
    PreciseDestination = destinationToReach;
    bReachPreciseDestination = 1;
    bReachedPreciseDestination = 0;
}

// 821ca348
void AWarPC::execClientStopMovie(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(movieName);
    P_GET_UBOOL(bDelayStopUntilGameHasRendered);
    P_FINISH;
    GFullScreenMovie->GameThreadStopMovie(0.f);
}

// 821ca1f8
void AWarPC::execClientPlayMovie(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(movieName);
    P_FINISH;
    if (GFullScreenMovie->GameThreadIsMoviePlaying(TEXT("Startup.sfd")) == 1)
        GFullScreenMovie->GameThreadStopMovie(0.f);
    GFullScreenMovie->GameThreadPlayMovie(0, *movieName, 0);
}

// 821cd8e0: closes the channel of the actor, so that the clients get it anew with the next update
void AWarGameSP::execResetActorChannel(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, actor);
    P_FINISH;
    if (!actor || !GWorld->NetDriver)
        return;
    GWorld->NetDriver->NotifyActorDestroyed(actor);
    actor->NetUpdateTime = WorldInfo->TimeSeconds - 1.f;
    actor->bNetDirty = 1;
}

// 821fb8e0: a pushed actor never gets faster than its limit
void AInterpActor_Pushable::physRigidBody(FLOAT deltaTime)
{
    Super::physRigidBody(deltaTime);
    if (!CollisionComponent || !(MaxSpeed < std::sqrt(Velocity.X * Velocity.X + Velocity.Y * Velocity.Y + Velocity.Z * Velocity.Z)))
        return;
    Velocity = SafeNormal(Velocity) * MaxSpeed;
    CollisionComponent->SetRBLinearVelocity(Velocity, 0);
}

// 821fbb10: the server sends where a dropped weapon lies, the client moves it there
void AWarDroppedPickup::physRigidBody(FLOAT deltaTime)
{
    if (GWorld->GetWorldInfo()->NetMode != NM_Standalone) {
        if (Role == ROLE_Authority) {
            if (GetCurrentRBState(RBState))
                RBState.bNewData = 1;
        } else if (RBState.bNewData == 1) {
            if (Physics == PHYS_RigidBody)
                ApplyNewRBState(RBState);
            RBState.bNewData = 0;
        }
    }
    Super::physRigidBody(deltaTime);
}
