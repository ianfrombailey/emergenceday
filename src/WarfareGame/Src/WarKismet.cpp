// the script actions, events and conditions of the game that are small.
#include "EngineNames.h"
#include "UnAudio.h"
#include "UnClass.h"
#include "UnFullScreenMovie.h"
#include "UnMatrix.h"
#include "UnNavigation.h"
#include "UnPaths.h"
#include "UnScript.h"
#include "UnViewportClient.h"
#include "UnWorld.h"
#include "WarContent.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"

USoundNodeWave* FindWave(USoundNode* first); // 82200be0

UBOOL GUseBackupLoadingMovie = 0; // 82bed088

namespace {

constexpr BYTE LINEPRIORITY_Scripted = 3;
constexpr BYTE BUTTONACTION_Any = 2;
constexpr FLOAT PauseAfterLine = 0.2f;
constexpr INT OUTPUT_NoPawnType = 7;

void SendEvent(UObject* object, const TCHAR* name, void* parms = nullptr) { object->ProcessEvent(object->FindFunctionChecked(FName(name)), parms); }

void FireOutput(USequenceOp* op, INT index)
{
    FSeqOpOutputLink& link = op->OutputLinks(index);
    if (!link.bDisabled)
        link.bHasImpulse = 1;
}

AWorldInfo* GetInfo() { return GWorld ? GWorld->GetWorldInfo() : nullptr; }

template <class F>
void ForEachPlayer(F&& function)
{
    for (AController* c = GetInfo()->ControllerList; c; c = c->NextController)
        if (AWarPC* const player = Cast<AWarPC>(c))
            function(player);
}

template <class F>
void ForEachTargetPlayer(USequenceOp* op, F&& function)
{
    TArray<UObject**> targets;
    op->GetObjectVars(targets, TEXT("Target"));
    for (INT i = 0; i < targets.Num(); i++)
        if (AWarPC* const player = Cast<AWarPC>(*targets(i)))
            function(player);
}

// scripts name a pawn or the one that controls it
template <class T>
T* GetPawn(UObject* object)
{
    if (T* const pawn = Cast<T>(object))
        return pawn;
    const AController* const controller = Cast<AController>(object);
    return controller ? Cast<T>(controller->Pawn) : nullptr;
}

template <class T>
T* GetFirstPawn(USequenceOp* op, const TCHAR* name)
{
    TArray<UObject**> objects;
    op->GetObjectVars(objects, name);
    return objects.Num() > 0 ? GetPawn<T>(*objects(0)) : nullptr;
}

AActor* GetFirstActor(USequenceOp* op, const TCHAR* name)
{
    TArray<UObject**> objects;
    op->GetObjectVars(objects, name);
    return objects.Num() > 0 ? Cast<AActor>(*objects(0)) : nullptr;
}

AWarPC* FindLocalPlayer()
{
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++) {
        const ULocalPlayer* const player = GEngine->GamePlayers(i);
        if (player && player->Actor && player->Actor->IsLocalPlayerController())
            if (AWarPC* const controller = Cast<AWarPC>(player->Actor))
                return controller;
    }
    return nullptr;
}

// 82175c70
void ClientStopMovie(AWarPC* player, const FString& name)
{
    struct {
        FString MovieName;
        FLOAT DelayInSeconds;
    } parms = { name, 0.f };
    SendEvent(player, TEXT("ClientStopMovie"), &parms);
}

// 82175d08
void ClientPlayMovie(AWarPC* player, const FString& name)
{
    FString movie = name;
    SendEvent(player, TEXT("ClientPlayMovie"), &movie);
}

// 82205178: with no target the objective is for all players
void ActivateForPlayers(USequenceAction* action)
{
    const UBOOL bAll = action->Targets.Num() == 0;
    if (bAll)
        for (AController* c = GWorld->GetWorldInfo()->ControllerList; c; c = c->NextController)
            if (c->IsPlayerController())
                action->Targets.AddItem(c);
    action->USequenceAction::Activated();
    if (bAll)
        action->Targets.Empty();
}

// 821fd210
void SpeakLine(AWarPawn* speaker, AActor* addressee, USoundCue* sound, UBOOL bNoHeadTrack, UBOOL bSuppressSubtitle)
{
    struct {
        AActor* Addressee;
        USoundCue* Audio;
        FString DebugText;
        FLOAT DelaySeconds;
        BYTE Priority;
        BYTE InterruptPriority;
        BITFIELD bNoHeadTrack;
        BITFIELD BroadcastFilter;
        BITFIELD bSuppressSubtitle;
        BITFIELD ReturnValue;
    } parms = { addressee, sound, FString(), 0.f, LINEPRIORITY_Scripted, LINEPRIORITY_Scripted, bNoHeadTrack ? 1u : 0u, 0, bSuppressSubtitle ? 1u : 0u, 0 };
    SendEvent(speaker, TEXT("SpeakLine"), &parms);
}

// 821ffb28
void SpeakLine(AWarRemoteSpeaker* speaker, AActor* addressee, USoundCue* sound, UBOOL bSuppressSubtitle)
{
    struct {
        AActor* Addressee;
        USoundCue* Audio;
        FString DebugText;
        FLOAT DelaySeconds;
        BITFIELD bSuppressSubtitle;
        BITFIELD ReturnValue;
    } parms = { addressee, sound, FString(), 0.f, bSuppressSubtitle ? 1u : 0u, 0 };
    SendEvent(speaker, TEXT("SpeakLine"), &parms);
}

void StopLine(AActor* speaker, const USoundCue* sound, FLOAT fadeOutTime)
{
    TArray<UAudioComponent*> playing;
    for (INT i = 0; i < speaker->Components.Num(); i++) {
        UAudioComponent* const audio = Cast<UAudioComponent>(speaker->Components(i));
        if (audio && audio->SoundCue == sound)
            playing.AddUniqueItem(audio);
    }
    for (INT i = 0; i < playing.Num(); i++) {
        UAudioComponent* const audio = playing(i);
        if (fadeOutTime <= 0.f) {
            audio->Stop();
            continue;
        }
        audio->FadeOutStartTime = audio->PlaybackTime;
        audio->FadeOutTargetVolume = 0.f;
        audio->FadeOutStopTime = audio->PlaybackTime + fadeOutTime;
    }
    SendEvent(speaker, TEXT("SpeakLineFinished"));
}

void SetConversing(AWarPawn* pawn, UBOOL bConversing, UBOOL bUseCommLink)
{
    struct {
        BITFIELD bNewConversing;
        BITFIELD bCommLink;
    } parms = { bConversing ? 1u : 0u, bUseCommLink ? 1u : 0u };
    SendEvent(pawn, TEXT("SetConversing"), &parms);
}

// 821fd380
void StopFiring(AWarWeapon* weapon, BYTE firingMode) { SendEvent(weapon, TEXT("WeaponStoppedFiring"), &firingMode); }

UBOOL IsAnyClass(const AActor* actor, const TArray<UClass*>& classes)
{
    for (INT i = 0; i < classes.Num(); i++)
        if (actor->IsA(classes(i)))
            return 1;
    return 0;
}

UBOOL IsStartupMovie(const FString& name) { return appStricmp(*name, TEXT("Startup")) == 0; }

INT ClampRating(INT rating) { return rating < -2 ? -2 : rating > 2 ? 2 : rating; }

UBOOL HasAnyInventory(APawn* pawn, const TArray<UClass*>& types)
{
    for (INT i = 0; i < types.Num(); i++) {
        struct {
            UClass* DesiredClass;
            BITFIELD bAllowSubclass;
            AInventory* ReturnValue;
        } parms = { types(i), 0, nullptr };
        SendEvent(pawn->InvManager, TEXT("FindInventoryType"), &parms);
        if (parms.ReturnValue)
            return 1;
    }
    return 0;
}

UBOOL HasTag(USeqCond_HasCOGTag* condition)
{
    TArray<UObject**> tags;
    condition->GetObjectVars(tags, TEXT("COGTag"));
    const AWarCrimsonOmenPickupFactory* const tag = tags.Num() > 0 ? Cast<AWarCrimsonOmenPickupFactory>(*tags(0)) : nullptr;
    if (!tag)
        return 0;
    TArray<UObject**> players;
    condition->GetObjectVars(players, TEXT("Player(s)"));
    for (INT i = 0; i < players.Num(); i++) {
        AWarPC* player = Cast<AWarPC>(*players(i));
        if (!player)
            if (const APawn* const pawn = Cast<APawn>(*players(i)))
                player = Cast<AWarPC>(pawn->Controller);
        if (!player)
            continue;
        struct {
            BYTE TagID;
            BITFIELD ReturnValue;
        } parms = { static_cast<BYTE>(tag->TagID), 0 };
        SendEvent(player, TEXT("ClientHasCollectedCOGTag"), &parms);
        if (parms.ReturnValue)
            return 1;
    }
    return 0;
}

const FDestructibleSubobject* FindSubObject(const AWarDestructibleObject* object, const FName& name)
{
    for (INT i = 0; i < object->SubObjects.Num(); i++)
        if (object->SubObjects(i).SubObjName == name)
            return &object->SubObjects(i);
    return nullptr;
}

UBOOL HasDamageMod(const FDestructibleSubobject* object, const FName& name)
{
    if (object && !(name == FName()))
        for (INT i = 0; i < object->DamageMods.Num(); i++)
            if (object->DamageMods(i).DamageModName == name)
                return 1;
    return 0;
}

}

void USeqAct_AddObjective::Activated() { ActivateForPlayers(this); }
void USeqAct_ClearObjectives::Activated() { ActivateForPlayers(this); }
void USeqAct_CompleteObjective::Activated() { ActivateForPlayers(this); }
void USeqAct_CompleteWave::Activated() { ActivateForPlayers(this); }
void USeqAct_FailObjective::Activated() { ActivateForPlayers(this); }
void USeqAct_VinceTag::Activated() { ActivateForPlayers(this); }

// 82200060
void USeqAct_GetPlayerTeam::Activated()
{
    TArray<UObject**> targets;
    GetObjectVars(targets, TEXT("Target"));
    for (INT i = 0; i < targets.Num(); i++) {
        AActor* const actor = Cast<AActor>(*targets(i));
        if (!actor)
            continue;
        BYTE team = 0;
        SendEvent(actor, TEXT("GetTeamNum"), &team);
        TArray<INT*> teams;
        GetIntVars(teams, TEXT("Team"));
        for (INT j = 0; j < teams.Num(); j++)
            *teams(j) = team;
        return;
    }
}

// 82200218
void USeqAct_TravelMap::Activated() { GEngine->SetClientTravel(*(MapName + TEXT("?") + *Parameters), 0); }

// 82200a70
void USeqAct_PrecacheResources::Activated()
{
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++)
        if (const ULocalPlayer* const player = GEngine->GamePlayers(i))
            if (UGameViewportClient* const viewport = player->ViewportClient)
                viewport->Precache();
}

// 82200af0
void USeqAct_PlayCinematic::Activated()
{
    ForEachTargetPlayer(this, [](AWarPC* player) { SendEvent(player, TEXT("ShowCinematic")); });
}

// 821bce90
void USeqAct_ModifyDifficulty::PostEditChange(UProperty* property)
{
    if (property) {
        AccuracyRating = ClampRating(AccuracyRating);
        AcquisitionTimeRating = ClampRating(AcquisitionTimeRating);
        HealthRating = ClampRating(HealthRating);
    }
    USequenceAction::PostEditChange(property);
}

// 822003d0: waits until an actor of each of the types is inside
UBOOL USeqEvt_CoopTouch::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    if (!bEnabled || !instigator)
        return 0;
    if (ClassProximityTypes.Num() > 0) {
        if (!IsAnyClass(instigator, ClassProximityTypes))
            return 0;
        for (INT i = 0; i < ClassProximityTypes.Num(); i++) {
            UBOOL bIsHere = instigator->IsA(ClassProximityTypes(i));
            for (INT j = 0; j < TouchedList.Num() && !bIsHere; j++)
                bIsHere = TouchedList(j) && TouchedList(j)->IsA(ClassProximityTypes(i));
            if (!bIsHere) {
                TouchedList.AddUniqueItem(instigator);
                return 0;
            }
        }
    }
    return USequenceEvent::CheckActivate(originator, instigator, bTest, outputs);
}

// 82200318
UBOOL USeqEvt_CoopTouch::CheckUnTouchActivate(AActor* originator, AActor* instigator, UBOOL bTest)
{
    if (bUseInstigator)
        if (const AProjectile* const projectile = Cast<AProjectile>(instigator))
            if (projectile->Instigator)
                instigator = projectile->Instigator;
    for (INT i = TouchedList.FindItem(instigator); i != -1; i = TouchedList.FindItem(instigator))
        TouchedList.Remove(i);
    return 0;
}

// 82200568: the offset is not made a unit vector before the angle is checked
UBOOL USeqEvt_Interaction::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    const APawn* const pawn = Cast<APawn>(instigator);
    if (!bEnabled || !pawn || !pawn->Controller)
        return 0;
    const FVector offset = originator->Location - instigator->Location;
    if (bCheckInteractDistance && !(Size(offset) <= InteractDistance))
        return 0;
    const FVector ahead = RotatorVector(pawn->Rotation);
    // (the height does not count)
    if (bCheckInteractFOV && ahead.X * offset.X + ahead.Y * offset.Y < 1.f - InteractFOV)
        return 0;
    return USequenceEvent::CheckActivate(originator, instigator, bTest, outputs);
}

// 822006b8
UBOOL USeqEvt_Input::RegisterEvent()
{
    if (AWarPC* const player = FindLocalPlayer()) {
        Originator = player;
        player->InputEvents.AddUniqueItem(this);
        SendEvent(this, TEXT("RegisterEvent"));
        bRegistered = 1;
    }
    return bRegistered;
}

// 82200888
UBOOL USeqEvt_Input::CheckInputActivate(FName checkButtonName, BYTE checkButtonAction)
{
    if (!(ButtonName == checkButtonName) || (ButtonAction != BUTTONACTION_Any && ButtonAction != checkButtonAction))
        return 0;
    if (!CheckActivate(Originator, Originator))
        return 0;
    TArray<FString*> names;
    GetStringVars(names, TEXT("Button"));
    for (INT i = 0; i < names.Num(); i++)
        *names(i) = ButtonName.ToString();
    return 1;
}

// 822009b0
UBOOL USeqEvt_EnteredRevivalState::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    const UBOOL bActivated = USequenceEvent::CheckActivate(originator, instigator, bTest, outputs);
    if (!bActivated || !bEnabled || bTest)
        return bActivated;
    AWarPawn* const pawn = Cast<AWarPawn>(instigator);
    if (!pawn)
        return 0;
    TArray<UObject**> pawns;
    GetObjectVars(pawns, TEXT("Pawn"));
    for (INT i = 0; i < pawns.Num(); i++)
        *pawns(i) = pawn;
    return 1;
}

// 82200d60
void USeqAct_Speak::Activated()
{
    bStopped = 0;
    if (PlaySound) {
        TArray<UObject**> speakers;
        GetObjectVars(speakers, TEXT("Speaker"));
        if (speakers.Num() < 1)
            return;
        AWarPawn* const pawn = GetPawn<AWarPawn>(*speakers(0));
        AWarRemoteSpeaker* const remote = pawn ? nullptr : Cast<AWarRemoteSpeaker>(*speakers(0));
        if (!pawn && !remote)
            return;
        TArray<UObject**> addressees;
        GetObjectVars(addressees, TEXT("SpeakingTo"));
        AActor* addressee = addressees.Num() > 0 ? Cast<AActor>(*addressees(0)) : nullptr;
        if (addressee)
            if (const AController* const controller = Cast<AController>(addressee))
                addressee = controller->Pawn;

        if (InputLinks(0).bHasImpulse) {
            if (pawn)
                SpeakLine(pawn, addressee, PlaySound, !bTurnHeadTowardsAddressee, bSuppressSubtitles);
            else
                SpeakLine(remote, addressee, PlaySound, bSuppressSubtitles);
            const USoundNodeWave* const wave = FindWave(PlaySound->FirstNode);
            SoundDuration = wave ? wave->Duration + ExtraDelay : 0.f;
            InputLinks(0).bHasImpulse = 0;
        } else if (InputLinks(1).bHasImpulse) {
            StopLine(pawn ? static_cast<AActor*>(pawn) : remote, PlaySound, FadeOutTime);
        }
    }
    FireOutput(this, 0);
}

// 82201168
UBOOL USeqAct_Speak::UpdateOp(FLOAT deltaTime)
{
    if (InputLinks(0).bHasImpulse) {
        if (!bActive)
            Activated();
    } else if (InputLinks(1).bHasImpulse) {
        AWarPawn* const pawn = GetFirstPawn<AWarPawn>(this, TEXT("Speaker"));
        if (!pawn)
            return 1;
        StopLine(pawn, PlaySound, FadeOutTime);
        SoundDuration = 0.f;
        InputLinks(1).bHasImpulse = 0;
        bStopped = 1;
    } else {
        SoundDuration -= deltaTime;
    }
    return SoundDuration <= 0.f && IsSpeechOver(PlaySound, SoundDuration, ExtraDelay);
}

// 82201438
UObject** USeqVar_Anya::GetObjectRef(INT index)
{
    if (!ObjValue || !ObjValue->IsA(ARemoteSpeaker_COGAnya::StaticClass())) {
        ObjValue = nullptr;
        if (const AWarGameSP* const game = Cast<AWarGameSP>(GWorld->GetWorldInfo()->Game))
            ObjValue = game->Anya;
    }
    return index ? nullptr : &ObjValue;
}

// 82201500
UObject** USeqVar_GenericRemoteSpeaker::GetObjectRef(INT index)
{
    if (!ObjValue || !ObjValue->IsA(ARemoteSpeaker_Generic::StaticClass())) {
        ObjValue = nullptr;
        if (const AWarGame* const game = Cast<AWarGame>(GWorld->GetWorldInfo()->Game))
            ObjValue = game->GenericRemoteSpeaker;
    }
    return index ? nullptr : &ObjValue;
}

// 822015c8
void USeqAct_WarUseCommLink::Activated()
{
    USeqAct_Latent::Activated();
    USeqAct_WarUseCommLink::bStopped = 0;
    bStarted = 0;
    bFinished = 1;
    if (AWarPawn* const pawn = GetFirstPawn<AWarPawn>(this, TEXT("Target"))) {
        if (InputLinks(0).bHasImpulse) {
            SetConversing(pawn, 1, bUseCommLink);
        } else if (InputLinks(1).bHasImpulse) {
            SetConversing(pawn, 0, 0);
            InputLinks(1).bHasImpulse = 0;
            bStopped = 1;
        }
    }
    FireOutput(this, 0);
}

// 82201790
UBOOL USeqAct_WarUseCommLink::UpdateOp(FLOAT deltaTime)
{
    if (bStopped)
        return 1;
    if (InputLinks(0).bHasImpulse) {
        if (!bActive)
            Activated();
        return 0;
    }
    AWarPawn* const pawn = GetFirstPawn<AWarPawn>(this, TEXT("Target"));
    if (!pawn)
        return 0;
    if (InputLinks(1).bHasImpulse) {
        SetConversing(pawn, 0, 0);
        InputLinks(1).bHasImpulse = 0;
        bStopped = 1;
        return 1;
    }
    if (!pawn->bIsConversing)
        return 0;
    if (!SingleLineSound) {
        bStarted = 1;
        return 1;
    }
    if (bUseCommLink && !pawn->bInCommLinkStance)
        return 0;
    if (!bStarted) {
        bStarted = 1;
        SpeakLine(pawn, nullptr, SingleLineSound, 1, 0);
        const USoundNodeWave* const wave = FindWave(SingleLineSound->FirstNode);
        SoundDuration = wave ? wave->Duration + PauseAfterLine : 0.f;
        return 0;
    }
    SoundDuration -= deltaTime;
    if (!(SoundDuration < 0.f))
        return 0;
    SetConversing(pawn, 0, 0);
    bStopped = 0;
    bStarted = 0;
    bFinished = 1;
    return 1;
}

// 82201a90
void USeqAct_WarUseCommLink::DeActivated()
{
    if (bStopped)
        FireOutput(this, 2);
    else if (bStarted)
        FireOutput(this, 1);
    else if (bFinished)
        FireOutput(this, 3);
}

// 82205238
UBOOL USeqAct_Tutorial::UpdateOp(FLOAT deltaTime)
{
    if (!bIsCompleted)
        return 0;
    FireOutput(this, 0);
    return 1;
}

// 82205278
void USeqAct_TutorialManual::Activated()
{
    const TCHAR* const event = InputLinks(0).bHasImpulse ? TEXT("StartTutorial") : TEXT("StopTutorial");
    ForEachTargetPlayer(this, [&](AWarPC* player) {
        USeqAct_Tutorial* tutorial = this;
        SendEvent(player, event, &tutorial);
    });
    FireOutput(this, 0);
}

// 822053b8
void USeqCond_IsCoop::Activated()
{
    UBOOL bMarcus = 0, bDom = 0;
    for (APawn* pawn = GWorld->GetWorldInfo()->PawnList; pawn && !(bMarcus && bDom); pawn = pawn->NextPawn) {
        if (!pawn->IsControlledByPlayer())
            continue;
        if (pawn->IsA(APawn_COGMarcus::StaticClass()))
            bMarcus = 1;
        else if (pawn->IsA(APawn_COGDom::StaticClass()))
            bDom = 1;
    }
    FireOutput(this, bMarcus && bDom ? 0 : 1);
}

// 822054d0
void USeqCond_IsStunned::Activated()
{
    TArray<UObject**> targets;
    GetObjectVars(targets, TEXT("Target"));
    for (INT i = 0; i < targets.Num(); i++) {
        const AWarPawn* const pawn = GetPawn<AWarPawn>(*targets(i));
        if (pawn && pawn->SpecialMove == SM_Berzerker_Stunned) {
            OutputLinks(0).bHasImpulse = 1;
            return;
        }
    }
    OutputLinks(1).bHasImpulse = 1;
}

// 822055e8
void USeqCond_HasInventory::Activated()
{
    UBOOL bHas = 0;
    for (INT i = 0; i < Players.Num(); i++) {
        APawn* const pawn = GetPawn<APawn>(Players(i));
        if (pawn && pawn->InvManager && HasAnyInventory(pawn, InventoryTypes))
            bHas = 1;
    }
    FireOutput(this, bHas ? 1 : 0);
}

// 82205730
void USeqCond_HasCOGTag::Activated() { FireOutput(this, HasTag(this) ? 1 : 0); }

// 82205958
void USeqCond_PawnType::DeActivated()
{
    const APawn* const pawn = Cast<APawn>(CheckPawn);
    UBOOL bFound = 0;
    for (INT i = 0; pawn && i < PawnTypes.Num() && i < OutputLinks.Num(); i++)
        for (INT j = 0; j < PawnTypes(i).PawnTypes.Num(); j++)
            for (const UClass* c = pawn->Class; c; c = c->GetSuperClass())
                if (c->GetFName() == PawnTypes(i).PawnTypes(j)) {
                    bFound = 1;
                    OutputLinks(i).bHasImpulse = 1;
                    break;
                }
    if (!bFound)
        OutputLinks(OUTPUT_NoPawnType).bHasImpulse = 1;
}

// 82208170
void USeqCond_IsInKryllFlock::Activated()
{
    UBOOL bIsMember = 0;
    AKryllFlockBase* const flock = TestObj ? Cast<AKryllFlockBase>(Flock) : nullptr;
    if (flock)
        if (AActor* const actor = Cast<AActor>(TestObj)) {
            struct {
                AActor* TestActor;
                BITFIELD ReturnValue;
            } parms = { actor, 0 };
            SendEvent(flock, TEXT("IsAFlockMember"), &parms);
            bIsMember = parms.ReturnValue != 0;
        }
    FireOutput(this, bIsMember ? 1 : 0);
}

// 82205b80: turns the weapon so that its muzzle is at the one actor and points at the other
void USeqAct_DummyWeaponFire::AlignWeaponMuzzleToActor(AActor* alignTo, AActor* aimAt)
{
    const FRotator aim = VectorRotation(aimAt->Location - alignTo->Location);
    FVector location = alignTo->Location;
    if (SpawnedWeapon && SpawnedWeapon->Mesh && !(SpawnedWeapon->MuzzleSocketName == FName())) {
        USkeletalMeshComponent* const mesh = Cast<USkeletalMeshComponent>(SpawnedWeapon->Mesh);
        if (mesh && mesh->SkeletalMesh && mesh->SkeletalMesh->FindSocket(SpawnedWeapon->MuzzleSocketName)) {
            FVector muzzle = {};
            FRotator muzzleRotation = {};
            mesh->GetSocketWorldLocationAndRotation(SpawnedWeapon->MuzzleSocketName, muzzle, muzzleRotation);
            const FVector offset = muzzle - SpawnedWeapon->Location;
            const FMatrix m = MakeRotationMatrix(SpawnedWeapon->Rotation);
            const FVector local = MakeVector(Dot(offset, MakeVector(m.XPlane.X, m.XPlane.Y, m.XPlane.Z)),
                Dot(offset, MakeVector(m.YPlane.X, m.YPlane.Y, m.YPlane.Z)), Dot(offset, MakeVector(m.ZPlane.X, m.ZPlane.Y, m.ZPlane.Z)));
            location = location - TransformNormal(MakeRotationMatrix(aim), local);
        }
    }
    SpawnedWeapon->SetRotation(aim);
    GWorld->FarMoveActor(SpawnedWeapon, location);
}

// 82205df0
void USeqAct_DummyWeaponFire::SpawnDummyWeapon(AActor* originActor, AActor* targetActor)
{
    SpawnedWeapon = Cast<AWarWeapon>(GWorld->SpawnActor(WeaponClass, FName(), FVector{}, FRotator{}, nullptr, 1));
    if (!SpawnedWeapon)
        return;
    if (SpawnedWeapon->Mesh) {
        SpawnedWeapon->AttachComponent(SpawnedWeapon->Mesh);
        SpawnedWeapon->Mesh->SetHidden(1);
    }
    SpawnedWeapon->bHidden = 0;
    USkeletalMeshComponent* mesh = Cast<USkeletalMeshComponent>(SpawnedWeapon->Mesh);
    SendEvent(SpawnedWeapon, TEXT("AttachMuzzleEffectsComponents"), &mesh);
    AlignWeaponMuzzleToActor(originActor, targetActor);
    SpawnedWeapon->bSuppressMuzzleFlash = bSuppressMuzzleFlash;
    SpawnedWeapon->bSuppressTracers = bSuppressTracers;
    SpawnedWeapon->bSuppressImpactFX = bSuppressImpactFX;
    SpawnedWeapon->bSuppressAudio = bSuppressAudio;
    RemainingFireTime = 0.f;
    ShotsFired = 0;
}

// 82205f88
void USeqAct_DummyWeaponFire::Activated()
{
    USeqAct_Latent::Activated();
    if (InputLinks(0).bHasImpulse) {
        bStopped = 0;
        bFinished = 0;
        AActor* const target = GetFirstActor(this, TEXT("Target"));
        AActor* const origin = GetFirstActor(this, TEXT("Origin"));
        if (target && origin)
            SpawnDummyWeapon(origin, target);
        const BYTE netMode = GWorld->GetWorldInfo()->NetMode;
        if (!ReplicatedActor && (netMode == NM_DedicatedServer || netMode == NM_ListenServer)) {
            ReplicatedActor = static_cast<ADummyWeaponFireActor*>(GWorld->SpawnActor(ADummyWeaponFireActor::StaticClass(), FName(), FVector{}, FRotator{}));
            if (ReplicatedActor)
                ReplicatedActor->FireAction = this;
        }
    } else if (SpawnedWeapon) {
        StopFiring(SpawnedWeapon, FiringMode);
        bStopped = 1;
    }
    FireOutput(this, 0);
}

// 82206198
UBOOL USeqAct_DummyWeaponFire::UpdateOp(FLOAT deltaTime)
{
    if (bStopped)
        return 1;
    if (InputLinks(0).bHasImpulse) {
        if (!bActive)
            Activated();
        return 0;
    }
    if (InputLinks(1).bHasImpulse) {
        if (SpawnedWeapon) {
            StopFiring(SpawnedWeapon, FiringMode);
            bStopped = 1;
        }
        return 1;
    }
    AActor* const target = GetFirstActor(this, TEXT("Target"));
    AActor* const origin = GetFirstActor(this, TEXT("Origin"));
    if (!origin || !target)
        return 1;
    if (!SpawnedWeapon)
        return 1;
    AlignWeaponMuzzleToActor(origin, target);
    RemainingFireTime -= deltaTime;
    if (0.f < RemainingFireTime)
        return 0;
    if (ShotsToFire <= ShotsFired && !bShootUntilStopped) {
        StopFiring(SpawnedWeapon, FiringMode);
        bFinished = 1;
        return 1;
    }
    struct {
        BYTE FireModeNum;
        FVector TargetLoc;
        AActor* AttachedTo;
        FLOAT AimErrorDeg;
    } fire = { FiringMode, target->Location, origin, InaccuracyDegrees };
    SendEvent(SpawnedWeapon, TEXT("DummyFire"), &fire);
    ShotsFired++;
    // (what the tick went past the shot's time counts for the next one: the rate is the weapon's at any frame rate)
    const FLOAT between = 60.f / SpawnedWeapon->PRM_RateOfFire.Value(0);
    RemainingFireTime = between + std::max(RemainingFireTime, -between);
    if (ReplicatedActor) {
        struct {
            AActor* InOriginActor;
            AActor* InTargetActor;
        } shot = { origin, target };
        SendEvent(ReplicatedActor, TEXT("NotifyShotFired"), &shot);
    }
    return 0;
}

// 82206518
void USeqAct_DummyWeaponFire::CleanUp()
{
    if (SpawnedWeapon)
        GWorld->DestroyActor(SpawnedWeapon);
    if (ReplicatedActor)
        GWorld->DestroyActor(ReplicatedActor);
}

// 82206460
void USeqAct_DummyWeaponFire::DeActivated()
{
    CleanUp();
    if (bStopped)
        FireOutput(this, 2);
    else if (bFinished)
        FireOutput(this, 1);
}

// 82206588
void USeqAct_ControlGearsMovie::Activated()
{
    const UBOOL bPlay = InputLinks(0).bHasImpulse;
    UBOOL bHasLocalPlayer = 0;
    ForEachPlayer([&](AWarPC* player) {
        bHasLocalPlayer = bHasLocalPlayer || player->IsLocalPlayerController();
        if (bPlay)
            ClientPlayMovie(player, MovieName);
        else
            ClientStopMovie(player, MovieName);
    });
    if (bHasLocalPlayer)
        return;
    if (bPlay)
        GFullScreenMovie->GameThreadPlayMovie(0, *MovieName, 0);
    else
        GFullScreenMovie->GameThreadStopMovie(0.f);
}

// 82206728
UBOOL USeqAct_WaitForGearsMovieComplete::UpdateOp(FLOAT deltaTime)
{
    const FString last = GFullScreenMovie->GameThreadGetLastMovieName();
    MovieName = BaseNameOf(MovieName, 1);
    // the loading loop or another movie as the last one: the movie waited for is over, or never ran
    const UBOOL bIsOther = IsStartupMovie(last) || (MovieName.Len() > 0 && appStricmp(*BaseNameOf(MovieName, 1), *last) != 0);
    if (!bIsOther && !GFullScreenMovie->GameThreadIsMovieFinished(*MovieName))
        return 0;
    FireOutput(this, 0);
    ForEachPlayer([&](AWarPC* player) {
        if (!player->IsLocalPlayerController())
            ClientStopMovie(player, MovieName);
    });
    return 1;
}

// 82206a38
void USeqAct_ControlBackupLoadingMovie::Activated()
{
    GUseBackupLoadingMovie = InputLinks(0).bHasImpulse;
    if (GUseBackupLoadingMovie || !IsStartupMovie(GFullScreenMovie->GameThreadGetLastMovieName()) || !GFullScreenMovie->GameThreadIsMoviePlaying(TEXT("")))
        return;
    ForEachPlayer([&](AWarPC* player) {
        struct {
            BITFIELD bShowMovie;
            BITFIELD bPauseAfterHide;
            FLOAT PauseDuration;
            FLOAT KeepPlayingDuration;
        } parms = { 0, bPauseAfterDisable, 0.f, 0.f };
        SendEvent(player, TEXT("ClientShowLoadingMovie"), &parms);
    });
}

// 82206bc8
void USeqAct_TriggerGUDSEvent::Activated()
{
    AWarGame* const game = Cast<AWarGame>(GetInfo()->Game);
    if (!game)
        return;
    struct {
        BYTE EventID;
        APawn* EventInstigator;
        APawn* Recipient;
        FLOAT DelaySeconds;
    } parms = { EventID, GetFirstPawn<APawn>(this, TEXT("Instigator")), GetFirstPawn<APawn>(this, TEXT("Recipient")), DelaySeconds };
    SendEvent(game, TEXT("TriggerGUDEvent"), &parms);
}

// 82206d58
void USeqAct_SetGUDSFrequency::Activated()
{
    const AWarGame* const game = Cast<AWarGame>(GetInfo()->Game);
    if (game && 0.f <= GlobalFrequencyMultiplier)
        game->UnscriptedDialogueManager->GlobalChanceToPlayMultiplier = GlobalFrequencyMultiplier;
}

// 82206dd0
void USeqAct_WarChoosePath::Activated()
{
    USequenceAction::Activated();
    ForEachTargetPlayer(this, [&](AWarPC* player) {
        SendEvent(player, TEXT("ChooseAPath"));
        struct {
            UUIScene* Scene;
            FLOAT YOffset;
            UBOOL bFadeScreen;
            UUIScene* ReturnValue;
        } parms = { ChoosePathUIScene, 0.f, 0, nullptr };
        SendEvent(player, TEXT("OpenScene"), &parms);
        InputLinks(0).bHasImpulse = 0;
    });
}

// 82206f38
UBOOL USeqAct_WarChoosePath::UpdateOp(FLOAT deltaTime)
{
    TArray<UObject**> targets;
    GetObjectVars(targets, TEXT("Target"));
    for (INT i = 0; i < targets.Num(); i++) {
        const AWarPC* const player = Cast<AWarPC>(*targets(i));
        if (!player)
            continue;
        if (player->bChooseLeftPath) {
            bChooseLeftPath = 1;
            return 1;
        }
        if (player->bChooseRightPath) {
            bChooseRightPath = 1;
            return 1;
        }
    }
    return 0;
}

// 822072d0
void USeqAct_WarChoosePath::DeActivated()
{
    USequenceAction::DeActivated();
    if (bChooseLeftPath)
        OutputLinks(0).bHasImpulse = 1;
    else if (bChooseRightPath)
        OutputLinks(1).bHasImpulse = 1;
    ForEachTargetPlayer(this, [&](AWarPC* player) {
        struct {
            UUIScene* Scene;
            UBOOL bFadeScreen;
        } parms = { ChoosePathUIScene, 0 };
        SendEvent(player, TEXT("CloseScene"), &parms);
    });
}

// 82208128
UBOOL USeqAct_DisplayPathChoice::UpdateOp(FLOAT deltaTime)
{
    if (bIsDone)
        FireOutput(this, bIsLeftChoiceResult ? 0 : 1);
    return bIsDone;
}

// 82207060
void USeqAct_ToggleCountdown::Activated()
{
    AWarGRI* const info = Cast<AWarGRI>(GetInfo()->GRI);
    if (!info)
        return;
    if (InputLinks(0).bHasImpulse) {
        struct {
            FLOAT TotalSeconds;
            BITFIELD bKillPlayers;
            AWarCountdownObj* CountdownObj;
        } parms = { TotalCountdownInSeconds, bKillPlayersAtExpiration, CountdownObj };
        SendEvent(info, TEXT("StartDeathCountdown"), &parms);
    } else {
        BITFIELD bExpired = 0;
        SendEvent(info, TEXT("StopDeathCountdown"), &bExpired);
    }
}

// 82207158
void USeqAct_KillPlayers::Activated()
{
    AWarGRI* const info = Cast<AWarGRI>(GetInfo()->GRI);
    if (!info)
        return;
    BITFIELD bGib = bShouldGib;
    if (bKillPlayers)
        SendEvent(info, TEXT("KillPlayers"), &bGib);
    if (bKillEnemies)
        SendEvent(info, TEXT("KillEnemies"), &bGib);
    if (bKillFriends)
        SendEvent(info, TEXT("KillFriends"), &bGib);
}

// 82207708
void USeqAct_NotifyCoopSplit::Activated()
{
    if (AWarGame* const game = Cast<AWarGame>(GetInfo()->Game))
        game->bInCoopSplit = InputLinks(0).bHasImpulse;
}

// 822075b0
void USeqAct_ToggleHammerOfDawn::Activated()
{
    AWarGRI* const info = Cast<AWarGRI>(GetInfo()->GRI);
    if (!info)
        return;
    if (!info->HODBeamManager) {
        UClass* const managerClass = static_cast<UClass*>(
            StaticFindObject(UClass::StaticClass(), reinterpret_cast<UObject*>(-1), TEXT("HammerOfDawnBeamManager")));
        if (!managerClass)
            return;
        info->HODBeamManager = Cast<AHammerOfDawnBeamManagerBase>(GWorld->SpawnActor(managerClass, FName(), FVector{}, FRotator{}));
        if (!info->HODBeamManager)
            return;
    }
    struct {
        BITFIELD bEnable;
        BITFIELD bNoAlert;
    } parms = { InputLinks(0).bHasImpulse, bSuppressAlert };
    SendEvent(info->HODBeamManager, TEXT("SetEnabled"), &parms);
}

// 821fd818
void USeqAct_AIMove::DeActivated() { FireOutput(this, 0); }

// 82207428
void USeqAct_AIMove::PreActorHandle(AActor* actor)
{
    if (AWarAI_Drone* const drone = Cast<AWarAI_Drone>(actor)) {
        AITargets.AddUniqueItem(drone);
        FireOutput(this, 1);
    }
}

// 82207508: over when none of them is on its way any more
UBOOL USeqAct_AIMove::UpdateOp(FLOAT deltaTime)
{
    for (INT i = 0; i < AITargets.Num(); i++) {
        const AWarAI_Drone* const drone = AITargets(i);
        if (!drone || drone->MoveAction != this || !drone->Pawn || drone->Pawn->Health < 1)
            AITargets.Remove(i--);
    }
    return AITargets.Num() == 0;
}

// 821fd900
void USeqAct_AISetTetherDist::DeActivated()
{
    for (INT i = 0; i < OutputLinks.Num(); i++)
        if (InputLinks(i).bHasImpulse) {
            FireOutput(this, i);
            return;
        }
}

// 82207778: names that the object does not have are taken out, and the event is named after what is left
void USeqEvt_WDODamageModApplied::PostEditChange(UProperty* property)
{
    if (const AWarDestructibleObject* const object = Cast<AWarDestructibleObject>(Originator)) {
        const FDestructibleSubobject* const part = SubObjectName == FName() ? nullptr : FindSubObject(object, SubObjectName);
        if (!part)
            SubObjectName = FName();
        const UBOOL bHasMod = HasDamageMod(part, DamageModName);
        if (!bHasMod)
            DamageModName = FName();
        const FString& defaultName = static_cast<USequenceObject*>(Class->GetDefaultObject())->ObjName;
        if (bHasMod)
            ObjName = Printf(TEXT("%s (%s,%s) %s"), *object->GetName(), *SubObjectName.ToString(), *DamageModName.ToString(), *defaultName);
        else
            ObjName = Printf(TEXT("%s %s"), *object->GetName(), *defaultName);
    }
    UpdateDynamicLinks();
    UObject::PostEditChange(property);
    MarkPackageDirty();
}

// 821ffe30: one output for each difficulty
void USeqCond_GetDifficulty::Activated()
{
    INT index = 0;
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
        if (AWarPC* const player = Cast<AWarPC>(controller)) {
            BYTE level = 0;
            player->ProcessEvent(player->FindFunctionChecked(FName(TEXT("GetCurrentDifficultyLevel"))), &level);
            index = level;
            break;
        }
    if (index >= OutputLinks.Num())
        index = 0;
    if (!OutputLinks(index).bDisabled)
        OutputLinks(index).bHasImpulse = 1;
}

// 821ff288
UBOOL USeqEvent_ReaverGunnerDied::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    const APawn_GeistReaver* const reaver = instigator ? Cast<APawn_GeistReaver>(originator) : nullptr;
    if (!reaver || (reaver->Gunner && reaver->Gunner->Health > 0))
        return 0;
    return Super::CheckActivate(originator, instigator, bTest, outputs);
}

// 821fff08: the controller of the first pawn of the class, or the pawn when it has none
static UObject** FindCharacter(UObject*& value, const UClass* pawnClass)
{
    for (APawn* pawn = GWorld->GetWorldInfo()->PawnList; pawn; pawn = pawn->NextPawn)
        if (pawn->IsA(pawnClass)) {
            value = pawn;
            if (pawn->Controller)
                value = pawn->Controller;
            return &value;
        }
    value = nullptr;
    return nullptr;
}

// 821fff70
UObject** USeqVar_Marcus::GetObjectRef(INT index) { return index ? nullptr : FindCharacter(ObjValue, APawn_COGMarcus::StaticClass()); }
// 821fffe8
UObject** USeqVar_Dom::GetObjectRef(INT index) { return index ? nullptr : FindCharacter(ObjValue, APawn_COGDom::StaticClass()); }

static UUIInteraction* GetUIController()
{
    return GEngine && GEngine->GameViewport ? GEngine->GameViewport->UIController : nullptr;
}

static UUIDataStore_WarfareGameResource* GetGameResources()
{
    const UUIInteraction* const controller = GetUIController();
    if (!controller || !controller->DataStoreManager)
        return nullptr;
    return Cast<UUIDataStore_WarfareGameResource>(controller->DataStoreManager->FindDataStore(FName(TEXT("WarfareGameResources")), nullptr));
}

// 821fa520: the scene asks for a storage device, the action goes on when it is closed
void USeqAct_WarCheckPoint::Activated()
{
    InitializeLinkedVariableValues();
    const UUIInteraction* const controller = GetUIController();
    UGameUISceneClient* const scenes = controller ? controller->SceneClient : nullptr;
    bIsDone = 1;
    if (!scenes || !GEngine->GamePlayers.Num())
        return;
    if (UUIDataStore_WarfareGameResource* const resources = GetGameResources())
        resources->ShouldSave = 1;
    UUIScene* opened = nullptr;
    if (!scenes->OpenScene(CheckDeviceScene, GEngine->GamePlayers(0), &opened))
        return;
    if (UUIScene_CheckDevice* scene = Cast<UUIScene_CheckDevice>(opened)) {
        ProcessEvent(FindFunctionChecked(FName(TEXT("SetupScene"))), &scene);
        bIsDone = 0;
    }
}

// 821fa850
UBOOL USeqAct_WarCheckPoint::UpdateOp(FLOAT deltaTime)
{
    if (!bIsDone)
        return 0;
    bShouldSave = 1;
    if (const UUIDataStore_WarfareGameResource* const resources = GetGameResources())
        bShouldSave = resources->ShouldSave != 0;
    if (bCallHandler) {
        InputLinks(0).bHasImpulse = 1;
        CallHandlers();
    }
    return bIsDone;
}

// 82354e10: any input starts it again
UBOOL USeqAct_AIAssignRoute::UpdateOp(FLOAT deltaTime)
{
    for (INT i = 0; i < InputLinks.Num(); i++)
        if (InputLinks(i).bHasImpulse) {
            USeqAct_Latent::Activated();
            OutputLinks(2).bHasImpulse = 1;
            break;
        }
    return Super::UpdateOp(deltaTime);
}
