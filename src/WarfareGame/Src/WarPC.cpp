// the player controller: what it does each tick, the enemies near the player, aiming help, the menus'
// answers to lost connections, and the functions for tests.
#include <cmath>

#include "EngineNames.h"
#include "UnClass.h"
#include "UnClient.h"
#include "UnConfig.h"
#include "UnFile.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnOutputDevices.h"
#include "UnScript.h"
#include "UnUI.h"
#include "UnWorld.h"
#include "WarContent.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"
#include "WarfareGameNames.h"

extern UBOOL GUseBackupLoadingMovie; // 82bed088

namespace {

constexpr DWORD TraceCamera = 0x2086;
constexpr DWORD TraceTarget = 0x2286;
constexpr FLOAT CameraTestExtent = 12.f;
constexpr FLOAT RecentlyDrawnTime = 0.2f;
constexpr FLOAT NearFrictionBonus = 0.65f;
constexpr FLOAT CoveredTargetScale = 1.33f;
constexpr FLOAT TargetCornerScale = 0.75f;
constexpr FLOAT MinTargetSize = 0.0001f;
constexpr INT PanoramaShots = 36;
constexpr INT PanoramaTurn = 0x71c;
constexpr FLOAT PanoramaTickTime = 0.05f;
constexpr DWORD ReloadPropagation = 9;

enum { LOGIN_NotLoggedIn, LOGIN_UsingLocalProfile };
enum { CONNECTION_FirstLost = 2, CONNECTION_DuplicateLogin = 7 };

void SendEvent(UObject* object, const TCHAR* name, void* parms = nullptr) { object->ProcessEvent(object->FindFunctionChecked(FName(name)), parms); }

UGameUISceneClient* GetSceneClient()
{
    UUIInteraction* const controller = GetUIController();
    return controller ? controller->SceneClient : nullptr;
}

UUIDataStore_WarfareGameResource* FindResources(UDataStoreClient* stores)
{
    return stores ? Cast<UUIDataStore_WarfareGameResource>(stores->FindDataStore(FName(TEXT("WarfareGameResources")), nullptr)) : nullptr;
}

UUIDataStore_WarfareGameResource* GetResources()
{
    UUIInteraction* const controller = GetUIController();
    return controller ? FindResources(controller->DataStoreManager) : nullptr;
}

UBOOL IsSceneOpen(UGameUISceneClient* client, const TCHAR* tag, ULocalPlayer* player = nullptr)
{
    return client->FindSceneByTag(FName(tag), player) != nullptr;
}

void SetGlobalMessage(UUIDataStore_WarfareGameResource* resources, const FString& title, const FString& message)
{
    resources->GlobalMessage_MessageMarkup = message;
    resources->GlobalMessage_TitleMarkup = title;
    resources->DisplayGlobalMessage = 1;
}

// 821f8150: goes back to a menu, which shows the message
void ReturnToMenu(const FString& menu, const FString& title, const FString& message)
{
    UGameUISceneClient* const client = GetSceneClient();
    UUIDataStore_WarfareGameResource* const resources = GetResources();
    if (!client || !resources)
        return;
    if (message.Len() > 0)
        SetGlobalMessage(resources, title, message);
    if (UUIScene* const scene = client->FindSceneByTag(FName(*menu), nullptr))
        client->CloseScene(scene);
}

// the menu to go back to from an open menu that needs a connection
const TCHAR* FindMenuBehindOnlineMenu(UGameUISceneClient* client)
{
    if (IsSceneOpen(client, TEXT("HostCoop")) || IsSceneOpen(client, TEXT("JoinCoop")))
        return TEXT("CampaignType");
    if (IsSceneOpen(client, TEXT("VersusXboxLiveRankedMatch")) || IsSceneOpen(client, TEXT("VersusXboxLivePlayerMatch"))
        || IsSceneOpen(client, TEXT("Leaderboards")))
        return TEXT("VersusMenu");
    return nullptr;
}

// 821f4c10
UBOOL IsLivingEnemy(APawn* pawn, AWarPawn* other)
{
    if (!pawn || !other || other == pawn || other->Health <= 0 || other->bHidden || other->bDeleteMe || other->bInStateReviving)
        return 0;
    struct {
        APawn* Other;
        BITFIELD ReturnValue;
    } parms = { pawn, 0 };
    SendEvent(other, TEXT("IsSameTeam"), &parms);
    return parms.ReturnValue == 0;
}

// 821f5158: how much the aim should slow down over an enemy. near ones in the middle of the view count most.
FLOAT GetFrictionScore(FLOAT maxDistance, const AWarPC* player, const AWarPawn* enemy, const FRotator& viewRotation)
{
    if (!player->Pawn)
        return 0.f;
    const FVector offset = enemy->Location - player->Pawn->Location;
    const FLOAT distance = Size(offset);
    const FLOAT score = Dot(RotatorVector(viewRotation), offset * (1.f / distance));
    if (score > 0.f && distance < maxDistance)
        return ((1.f - distance / maxDistance) * NearFrictionBonus + 1.f) * score;
    return score;
}

// 821904b8: how far the aim is off a target, measured to the side of it that is nearest to the aim.
// 1, 0 when the aim goes through the target.
void GetTargetDotDistance(FVector2D& dotDistance, FVector& targetLocation, AActor* target, const FVector& origin, const FVector& axisX,
    const FVector& axisY, const FVector& axisZ)
{
    const FVector direction = SafeNormal(target->Location - origin);
    const FMatrix frame = MakeRotationMatrix(VectorRotation(direction));
    FVector2D middle;
    GetDotDistance(middle, direction, axisX, axisY, axisZ);

    FLOAT radius, height;
    target->GetBoundingCylinder(radius, height);
    const FVector side = MakeVector(frame.YPlane.X, frame.YPlane.Y, frame.YPlane.Z) * ((middle.X < 0.f ? 1.f : -1.f) * radius);
    const FVector up = MakeVector(frame.ZPlane.X, frame.ZPlane.Y, frame.ZPlane.Z) * ((middle.Y < 0.f ? 1.f : -1.f) * height);
    FVector2D edge;
    GetDotDistance(edge, SafeNormal(target->Location + side + up - origin), axisX, axisY, axisZ);

    targetLocation = target->Location;
    const UBOOL bCrossesX = (middle.X < 0.f && edge.X > 0.f) || (middle.X > 0.f && edge.X < 0.f);
    const UBOOL bCrossesY = (middle.Y < 0.f && edge.Y > 0.f) || (middle.Y > 0.f && edge.Y < 0.f);
    if (bCrossesX && bCrossesY) {
        dotDistance.X = 1.f;
        dotDistance.Y = 0.f;
        return;
    }
    dotDistance = middle;
    if (std::fabs(middle.X) < std::fabs(edge.X)) {
        dotDistance.X = edge.X;
        targetLocation = targetLocation + side;
    }
    if (std::fabs(edge.Y) < std::fabs(middle.Y)) {
        dotDistance.Y = edge.Y;
        targetLocation = targetLocation + up;
    }
}

UBOOL CanTraceTo(AWarPC* player, AActor* target, const FVector& end, const FVector& start)
{
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, player, end, start, TraceTarget);
    return !hit.Actor || hit.Actor == target;
}

// 82190850: the middle of the target, or one of four points around it when it is near enough
UBOOL CanSeeTarget(AWarPC* player, AActor* target)
{
    FVector viewLocation = player->Location;
    FRotator viewRotation = player->Rotation;
    player->eventGetPlayerViewPoint(viewLocation, viewRotation);
    const FVector viewDirection = RotatorVector(viewRotation);
    FLOAT radius, height;
    target->GetBoundingCylinder(radius, height);
    if (!(Dot(target->Location + viewDirection * radius - viewLocation, viewDirection) >= 0.f))
        return 0;
    if (CanTraceTo(player, target, target->Location, viewLocation))
        return 1;

    const AWarPawn* const pawn = Cast<AWarPawn>(target);
    if (pawn && pawn->CoverAction >= 3 && pawn->CoverAction <= 6)
        radius *= CoveredTargetScale;
    if (!(MinTargetSize <= radius / SizeSquared(target->Location - viewLocation)))
        return 0;
    const FMatrix frame = MakeRotationMatrix(VectorRotation(viewLocation - target->Location));
    const FVector side = MakeVector(frame.YPlane.X, frame.YPlane.Y, frame.YPlane.Z) * radius;
    const FVector up = MakeVector(frame.ZPlane.X, frame.ZPlane.Y, frame.ZPlane.Z) * (height * TargetCornerScale);
    return CanTraceTo(player, target, target->Location + side + up, viewLocation) || CanTraceTo(player, target, target->Location - side + up, viewLocation)
        || CanTraceTo(player, target, target->Location + side - up, viewLocation) || CanTraceTo(player, target, target->Location - side - up, viewLocation);
}

UBOOL IsAimTarget(const AWarPC* player, AActor* target)
{
    if (!target || !target->bCollideActors || !target->bProjTarget || target->bDeleteMe || target->bHidden || Cast<AVehicle>(target))
        return 0;
    const APawn* const pawn = Cast<APawn>(target);
    if (!pawn || pawn == player->Pawn || pawn->Health <= 0)
        return 0;
    const APlayerReplicationInfo* const own = player->Pawn->PlayerReplicationInfo;
    const APlayerReplicationInfo* const other = pawn->PlayerReplicationInfo;
    return !own || !other || !GWorld->GetWorldInfo()->Game->bTeamGame || own->Team != other->Team;
}

// 821bcf08: puts the ini file of a difficulty in the place of the normal one, for all objects that use it
void ReloadDifficultyIni(const FName& configName, const FString& difficulty)
{
    GIsUnattended = 1;
    const FString directory = appGameConfigDir() + GGameName;
    const FString normal = directory + *Printf(TEXT("%s.ini"), *configName.ToString());
    const FString changed = directory + *Printf(TEXT("%s%s.ini"), *configName.ToString(), *difficulty);
    if (const FConfigFile* const file = GConfig->FindConfigFile(*changed))
        GConfig->SetFile(*normal, *file);
    for (FObjectIterator it; it; ++it) {
        if (!(it->Class->ClassConfigName == configName))
            continue;
        it->LoadConfig(nullptr, nullptr, ReloadPropagation);
        it->LoadLocalized(*it, 1);
    }
}

// 821bd518
void SetDifficulty(const TCHAR* difficulty)
{
    ReloadDifficultyIni(FName(TEXT("AI")), difficulty);
    ReloadDifficultyIni(FName(TEXT("Pawn")), difficulty);
    ReloadDifficultyIni(FName(TEXT("Weapon")), difficulty);
}

// calls the touch events of an actor as if the player had walked into it
void TouchActors(ULevel* level, const FString& actorName, AActor* player)
{
    for (INT i = 0; i < level->Actors.Num(); i++) {
        AActor* const actor = level->Actors(i);
        if (!actor || appStricmp(*actor->GetName(), *actorName) != 0)
            continue;
        for (INT j = 0; j < actor->GeneratedEvents.Num(); j++)
            if (USeqEvent_Touch* const event = Cast<USeqEvent_Touch>(actor->GeneratedEvents(j)))
                event->DebugActivateEvent(actor, player);
    }
}

}

// 821f24c8
UBOOL AWarPC::Tick(FLOAT deltaSeconds, INT tickType)
{
    const UBOOL result = APlayerController::Tick(deltaSeconds, tickType);
    if (Role == ROLE_Authority)
        SendEvent(this, TEXT("CheckForInteractionEvents"));
    FName stateName = StateFrame && StateFrame->StateNode ? StateFrame->StateNode->GetFName() : FName(NAME_None);
    if (bRequestClientVerifyState) {
        if (Role == ROLE_Authority && !IsLocalPlayerController())
            SendEvent(this, TEXT("ClientVerifyState"), &stateName);
        bRequestClientVerifyState = 0;
    }
    if (bRequestServerVerifyState) {
        if (Role != ROLE_Authority)
            SendEvent(this, TEXT("ServerVerifyState"), &stateName);
        bRequestServerVerifyState = 0;
    }
    return result;
}

// 821f5028
AWarPawn* AWarPC::GetFrictionTarget(FLOAT maxDistance)
{
    FVector viewLocation = Location;
    FRotator viewRotation = Rotation;
    eventGetPlayerViewPoint(viewLocation, viewRotation);
    AWarPawn* best = nullptr;
    FLOAT bestScore = 0.f;
    for (INT i = 0; i < LocalEnemies.Num(); i++) {
        AWarPawn* const enemy = LocalEnemies(i).Enemy;
        if (!enemy || !LocalEnemies(i).bVisible || (enemy->Health <= 0 && !enemy->bInStateReviving) || enemy->bNotAValidFrictionTarget
            || enemy->bHidden || enemy->bDeleteMe)
            continue;
        const FLOAT score = GetFrictionScore(maxDistance, this, enemy, viewRotation);
        if (bestScore < score) {
            bestScore = score;
            best = enemy;
        }
    }
    return best;
}

// 821f4cd8: one enemy of the list is looked for at each call
void AWarPC::MaintainEnemyList()
{
    for (INT i = 0; i < LocalEnemies.Num(); i++) {
        if (IsLivingEnemy(Pawn, LocalEnemies(i).Enemy))
            continue;
        LocalEnemies.Remove(i);
        if (i < NextLocalEnemyToCheckLOS)
            NextLocalEnemyToCheckLOS--;
        i--;
    }
    for (APawn* pawn = GWorld->GetWorldInfo()->PawnList; pawn; pawn = pawn->NextPawn) {
        AWarPawn* const enemy = Cast<AWarPawn>(pawn);
        if (!enemy || !IsLivingEnemy(Pawn, enemy))
            continue;
        UBOOL bKnown = 0;
        for (INT i = 0; i < LocalEnemies.Num() && !bKnown; i++)
            bKnown = LocalEnemies(i).Enemy == enemy;
        if (bKnown)
            continue;
        if (NextLocalEnemyToCheckLOS < 0 || NextLocalEnemyToCheckLOS >= LocalEnemies.Num())
            NextLocalEnemyToCheckLOS = 0;
        FLocalEnemy added = {};
        added.Enemy = enemy;
        LocalEnemies.InsertItem(added, NextLocalEnemyToCheckLOS);
    }
    if (LocalEnemies.Num() < 1)
        return;
    if (NextLocalEnemyToCheckLOS >= LocalEnemies.Num())
        NextLocalEnemyToCheckLOS = 0;

    FVector viewLocation = {};
    FRotator viewRotation = {};
    eventGetPlayerViewPoint(viewLocation, viewRotation);
    FLocalEnemy& next = LocalEnemies(NextLocalEnemyToCheckLOS);
    const UBOOL bHasLOS = GWorld->GetTimeSeconds() - next.Enemy->LastRenderTime < RecentlyDrawnTime && LineOfSightTo(next.Enemy, 0, &viewLocation);
    next.bHasLOS = bHasLOS ? 1 : 0;
    if (!bHasLOS) {
        next.bVisible = 0;
    } else {
        if (!next.bSeen && 0.f < Dot(RotatorVector(viewRotation), next.Enemy->Location - viewLocation) && Role == ROLE_Authority) {
            struct {
                APawn* Noticer;
                AWarPawn* Enemy;
            } parms = { Pawn, next.Enemy };
            SendEvent(this, TEXT("NoticeEnemy"), &parms);
        }
        next.bVisible = 1;
        next.bSeen = 1;
    }
    if (++NextLocalEnemyToCheckLOS >= LocalEnemies.Num())
        NextLocalEnemyToCheckLOS = 0;
}

// 82190248
AActor* AWarPC::PickBestTargetByDot(FVector2D& outTargetDotDist, FLOAT& outBestDist, const FVector2D& FOVLimits, const FRotator& orientation,
    const FVector& origin, FLOAT maxRange)
{
    const FMatrix frame = MakeRotationMatrix(orientation);
    const FVector axisX = MakeVector(frame.XPlane.X, frame.XPlane.Y, frame.XPlane.Z);
    const FVector axisY = MakeVector(frame.YPlane.X, frame.YPlane.Y, frame.YPlane.Z);
    const FVector axisZ = MakeVector(frame.ZPlane.X, frame.ZPlane.Y, frame.ZPlane.Z);
    AActor* best = nullptr;
    FLOAT bestScore = 0.f;
    for (AController* controller = WorldInfo->ControllerList; controller; controller = controller->NextController) {
        AActor* const target = controller->Pawn;
        if (!IsAimTarget(this, target))
            continue;
        FVector2D dotDistance;
        FVector targetLocation;
        GetTargetDotDistance(dotDistance, targetLocation, target, origin, axisX, axisY, axisZ);
        dotDistance.X = std::fabs(dotDistance.X);
        dotDistance.Y = 1.f - std::fabs(dotDistance.Y);
        const FLOAT distance = Size(targetLocation - origin);
        const FLOAT score = dotDistance.X + dotDistance.Y;
        if (0.f <= dotDistance.X && FOVLimits.X <= dotDistance.X && 0.f <= dotDistance.Y && FOVLimits.Y <= dotDistance.Y && distance <= maxRange
            && bestScore < score && CanSeeTarget(this, target)) {
            outTargetDotDist = dotDistance;
            outBestDist = distance;
            bestScore = score;
            best = target;
        }
    }
    return best;
}

// 821fb6b0: one of the camera moves whose end the camera can get to
INT AWarPC::ChooseCameraAnim(TArray<FCameraAnimation>& anims)
{
    FVector viewLocation = {};
    FRotator viewRotation = {};
    eventGetPlayerViewPoint(viewLocation, viewRotation);
    TArray<INT> usable;
    if (Pawn) {
        for (INT i = 0; i < anims.Num(); i++) {
            const FVector end = Pawn->Location + TransformNormal(MakeRotationMatrix(Rotation), anims(i).CollisionTestVector);
            FCheckResult hit;
            GWorld->SingleLineCheck(hit, Pawn, end, viewLocation, TraceCamera, MakeVector(CameraTestExtent, CameraTestExtent, CameraTestExtent));
            if (!hit.Actor)
                usable.AddItem(i);
        }
    }
    return usable.Num() > 0 ? usable(appRand() % usable.Num()) : -1;
}

// 821f9520, 821bde48, 821bddd8, 821f9698: these only made text for a debugger or did not use their result
void AWarPC::ConeHurt(AWarPawn* targetPawn, FVector camLoc, FVector hitNormal, FLOAT aimError) {}
void AWarPC::GetFPS(const FString& pingpong) {}
void AWarPC::GetPlayerLoc() {}
void AWarPC::DumpChapterpoint() {}

// 821f2218: a full turn in pictures
void AWarPC::Shot_360()
{
    AWarPlayerCamera* const camera = Cast<AWarPlayerCamera>(PlayerCamera);
    if (!camera)
        return;
    camera->CameraStyle = FName(TEXT("FreeCam"));
    FLOAT deltaTime = PanoramaTickTime;
    SendEvent(camera, TEXT("UpdateCamera"), &deltaTime);
    for (INT i = 0; i < PanoramaShots; i++) {
        GEngine->GameViewport->Exec(TEXT("SHOT"), *GLog);
        static_cast<UGameEngine*>(GEngine)->RedrawForTransition();
        FRotator rotation = Rotation;
        rotation.Yaw += PanoramaTurn;
        SetRotation(rotation);
        deltaTime = PanoramaTickTime;
        SendEvent(camera, TEXT("UpdateCamera"), &deltaTime);
    }
}

// 821be158
void AWarPC::AutomatedTesting_TouchActor(const FString& actorName, const FString& mapName)
{
    AActor* const player = GEngine->GamePlayers(0)->Actor->Pawn;
    if (appStricmp(*mapName, *GWorld->PersistentLevel->GetOutermost()->GetName()) == 0) {
        TouchActors(GWorld->PersistentLevel, actorName, player);
        return;
    }
    for (INT i = 0; i < GWorld->Levels.Num(); i++)
        if (GWorld->Levels(i) && appStricmp(*mapName, *GWorld->Levels(i)->GetOutermost()->GetName()) == 0)
            TouchActors(GWorld->Levels(i), actorName, player);
}

// 821f8dd8
FString AWarPC::GetCurrMapName() { return GWorld->CurrentLevel ? GWorld->CurrentLevel->GetOutermost()->GetName() : FString(TEXT("None")); }

// 821f8da0
void AWarPC::ZoomToMap(const FString& mapName) { static_cast<UGameEngine*>(GEngine)->SetClientTravel(*mapName, 0); }

// 821f8e88: a factory must not report its creatures as dead when the level goes away
void AWarPC::CleanupBeforeCheckpointOrTransitionNative()
{
    TArray<USequenceObject*> factories;
    if (GWorld->PersistentLevel->GameSequences.Num() > 0)
        GWorld->PersistentLevel->GameSequences(0)->FindSeqObjectsByClass(USeqAct_AIFactory::StaticClass(), factories, 1);
    for (INT i = 0; i < factories.Num(); i++)
        static_cast<USeqAct_AIFactory*>(factories(i))->bSuppressAllDead = 1;
    GWorld->StreamingVolumeUpdateDelay = 2;
    GUseBackupLoadingMovie = 0;
}

// 821f23b0
void AWarPC::InitializeSplitscreen()
{
    UGameUISceneClient* const client = GetSceneClient();
    UUIDataStore_WarfareGameResource* const resources = client ? FindResources(client->DataStoreManager) : nullptr;
    if (resources && appStricmp(*resources->Splitscreen, TEXT("1")) == 0)
        GEngine->Exec(TEXT("debugcreateplayer 1"), *GLog);
}

// 821fbbc0
void AWarPC::SetShowCreditsOnWarstartOpen()
{
    UGameUISceneClient* const client = GetSceneClient();
    if (UUIDataStore_WarfareGameResource* const resources = client ? FindResources(client->DataStoreManager) : nullptr) {
        resources->SkipTitleScreen = 1;
        resources->ShouldShowCreditsScreen = 1;
    }
}

// 821f26f0: the chapters are numbered with gaps between the acts, the list of maps has none
void AWarPC::GetChapterStrings(BYTE eChapter, FString& chapterName, FString& actName)
{
    INT index = eChapter;
    if (index == 0x20)
        index = 0xf;
    else if ((index >= 0xb && index < 0x10) || index > 0x12)
        index--;
    UUIDataStore_WarfareGameResource* const resources = GetResources();
    if (!resources)
        return;
    TArray<UUIResourceDataProvider*> maps;
    resources->ListElementProviders.MultiFind(FName(TEXT("WarfareMaps")), maps);
    if (index < 0 || index >= maps.Num())
        return;
    const UUIDataProvider_WarfareMaps* const map = static_cast<UUIDataProvider_WarfareMaps*>(maps(index));
    chapterName = map->FriendlyName;
    if (map->Filter >= 0 && map->Filter < 5)
        actName = Localize(TEXT("ContinueCampaignMenu"), *Printf(TEXT("Act%d_GameName"), map->Filter + 1), TEXT("warfaregame"));
}

// 821f5240
INT AWarPC::GetUIPlayerIndex()
{
    const ULocalPlayer* const player = Cast<ULocalPlayer>(Player);
    return player ? UUIInteraction::GetPlayerIndex(player) : -1;
}

// 821f52b0
void AWarPC::SetPostProcessValues(BYTE preset)
{
    for (INT i = 0; i < PostProcessPresets.Num(); i++) {
        if (PostProcessPresets(i).Preset != preset)
            continue;
        if (ULocalPlayer* const player = Cast<ULocalPlayer>(Player)) {
            player->PP_MidTonesMultiplier = PostProcessPresets(i).MidTones;
            player->PP_ShadowsMultiplier = PostProcessPresets(i).Shadows;
            player->PP_HighlightsMultiplier = PostProcessPresets(i).HighLights;
            player->PP_DesaturationMultiplier = PostProcessPresets(i).Desaturation;
        }
        return;
    }
}

// 821f5298
void AWarPC::SetGamma(FLOAT gammaValue) { GEngine->Client->DisplayGamma = gammaValue; }

// 821bd5d8, 821bd640, 821bd6a8, 821bd710
void AWarPC::SetDifficultyLevelCasual_Worker() { SetDifficulty(TEXT("Casual")); }
void AWarPC::SetDifficultyLevelHardcore_Worker() { SetDifficulty(TEXT("Hardcore")); }
void AWarPC::SetDifficultyLevelInsane_Worker() { SetDifficulty(TEXT("Insane")); }
void AWarPC::TestIniReload() { SetDifficulty(TEXT("Easy")); }

// 821bdda0
FString AWarPC::GetMaskedMacAddress() { return MaskedMacAddress; }

// 821bdb60
void AWarPC::InitWaterMark()
{
    GetByteMacAddress(ByteMacAddress);
    MaskedMacAddress = MakeMaskedMacAddress(ByteMacAddress);
}

// 821bdc00: an address made up of letters when the console has none
void AWarPC::GetByteMacAddress(BYTE* address)
{
    constexpr DWORD AddressNone = 0x1;
    constexpr DWORD AddressTroubleshoot = 0x8000;
    static const BYTE NoAddress[6] = { 'A', 'G', 'E', 'I', 'A', 0 };
    FTitleNetAddress title = {};
    const DWORD state = XNetGetTitleXnAddr(title);
    const BYTE* const source = state & (AddressNone | AddressTroubleshoot) ? NoAddress : title.Ethernet;
    for (INT i = 0; i < 6; i++)
        address[i] = source[i];
}

// 821bdce8
FString AWarPC::MakeMaskedMacAddress(const BYTE* address)
{
    return Printf(TEXT("%x%x%x%x%x%x"), address[5], address[4], address[3], address[2], address[1], address[0]);
}

// 821f82b8
void AWarPC::OnLoginChanged(BYTE newStatus)
{
    const TCHAR* const profileTitle = TEXT("<Strings:WarfareGame.ErrorMessages.NeedProfileForMultiplayer_Title>");
    const TCHAR* const profileMessage = TEXT("<Strings:WarfareGame.ErrorMessages.NeedProfileForMultiplayer_Message>");
    const TCHAR* const goldTitle = TEXT("<Strings:WarfareGame.ErrorMessages.NeedGoldTier_Title>");
    const TCHAR* const goldMessage = TEXT("<Strings:WarfareGame.ErrorMessages.NeedGoldTier_Message>");

    if (appStricmp(*GetCurrMapName(), TEXT("warstart")) != 0) {
        const AWarGRI* const gri = Cast<AWarGRI>(GWorld->GetWorldInfo()->GRI);
        if ((WorldInfo->NetMode != NM_Standalone || newStatus == LOGIN_NotLoggedIn) && gri && (!gri->bIsCoop || newStatus == LOGIN_NotLoggedIn)) {
            if (!gri->bIsCoop)
                if (UUIDataStore_WarfareGameResource* const resources = GetResources())
                    SetGlobalMessage(resources, profileTitle, profileMessage);
            UObject* action = nullptr; // no menu action behind it
            SendEvent(this, TEXT("OnQuitToMainMenu"), &action);
        }
        return;
    }

    UGameUISceneClient* const client = GetSceneClient();
    ULocalPlayer* const player = Cast<ULocalPlayer>(Player);
    if (!client || !player || client->ActiveScenes.Num() == 0)
        return;
    const INT playerIndex = UUIInteraction::GetPlayerIndex(player);
    if (playerIndex == -1)
        return;
    for (INT i = 0; i < client->ActiveScenes.Num(); i++) {
        UUIScene* const scene = client->ActiveScenes(i);
        if (i == client->ActiveScenes.Num() - 1 || scene->bAlwaysRenderScene)
            scene->ActivateEventByClass(playerIndex, UUIEvent_LoginChanged::StaticClass(), nullptr, 0, TArray<INT>(), nullptr);
    }
    if (client->ActiveScenes.Num() == 0 || !client->ActiveScenes(client->ActiveScenes.Num() - 1))
        return;

    FString menu, title, message;
    if (newStatus == LOGIN_NotLoggedIn) {
        if (IsSceneOpen(client, TEXT("HostCoop")) || IsSceneOpen(client, TEXT("JoinCoop")))
            menu = TEXT("CampaignType");
        else if (IsSceneOpen(client, TEXT("VersusMenu")))
            menu = TEXT("VersusMenu");
        if (menu.Len() > 0) {
            title = profileTitle;
            message = profileMessage;
        }
    } else if (newStatus == LOGIN_UsingLocalProfile) {
        if (IsSceneOpen(client, TEXT("VersusXboxLivePlayerMatch"), player) || IsSceneOpen(client, TEXT("VersusXboxLiveRankedMatch"), player))
            menu = TEXT("VersusMenu");
        const UUIDataStore_WarfareGameResource* const resources = GetResources();
        if (resources && appAtoi(*resources->ConnectionType) == 2 && IsSceneOpen(client, TEXT("CampaignMenu"), player))
            menu = TEXT("CampaignType");
        if (menu.Len() > 0) {
            title = goldTitle;
            message = goldMessage;
        }
    }
    if (playerIndex == 0 && menu.Len() == 0) {
        if (IsSceneOpen(client, TEXT("Leaderboards"), player))
            menu = TEXT("Leaderboards");
        if (IsSceneOpen(client, TEXT("CampaignMenu"), player))
            menu = TEXT("CampaignMenu");
    }
    if (menu.Len() > 0)
        ReturnToMenu(menu, title, message);
}

// 821f8930
void AWarPC::OnMenuConnectionStatusChanged(BYTE connectionStatus)
{
    UGameUISceneClient* const client = GetSceneClient();
    if (!client || client->ActiveScenes.Num() == 0 || connectionStatus < CONNECTION_FirstLost || connectionStatus > CONNECTION_DuplicateLogin)
        return;
    const TCHAR* const menu = FindMenuBehindOnlineMenu(client);
    if (!menu)
        return;
    if (connectionStatus == CONNECTION_DuplicateLogin)
        ReturnToMenu(menu, TEXT("<Strings:WarfareGame.ErrorMessages.DuplicateSignin_Title>"), TEXT("<Strings:WarfareGame.ErrorMessages.DuplicateSignin_Message>"));
    else
        ReturnToMenu(menu, TEXT("<Strings:WarfareGame.ErrorMessages.LostLiveConnection_Title>"), TEXT("<Strings:WarfareGame.ErrorMessages.LostLiveConnection_Message>"));
}

// 821f8b78
void AWarPC::OnMenuLinkStatusChanged(UBOOL bHasLinkConnection)
{
    UGameUISceneClient* const client = GetSceneClient();
    if (bHasLinkConnection || !client)
        return;
    const TCHAR* menu = FindMenuBehindOnlineMenu(client);
    if (!menu && IsSceneOpen(client, TEXT("VersusSystemLink")))
        menu = TEXT("VersusMenu");
    if (menu)
        ReturnToMenu(menu, TEXT("<Strings:WarfareGame.ErrorMessages.LostLink_Title>"), TEXT("<Strings:WarfareGame.ErrorMessages.LostLink_Message>"));
}

// 821bd778: the settings of a type of match take the place of the normal ones
void AWarGame::LoadMultiPlayerSettings(const FString& gameTypeExtension)
{
    ReloadDifficultyIni(FName(TEXT("Weapon")), gameTypeExtension);
    ReloadDifficultyIni(FName(TEXT("Pawn")), gameTypeExtension);
}

// 821f2168
AActor* AWarPC::GetViewTarget()
{
    Super::GetViewTarget();
    if (bForceNoFreeCam && WorldInfo->TimeSeconds - LastForceViewTargetTime < 0.1f && (!ViewTarget || ViewTarget->bDeleteMe || ViewTarget == this)) {
        LastForceViewTargetTime = WorldInfo->TimeSeconds;
        ProcessEvent(FindFunctionChecked(FName(TEXT("ForceViewTarget"))), nullptr);
    }
    return ViewTarget;
}

// 821f24a8
void AWarPC::HearSound(USoundCue* cue, AActor* soundPlayer, const FVector& soundLocation, UBOOL bStopWhenOwnerDestroyed)
{
    if (!bDedicatedServerSpectator || soundPlayer == this)
        Super::HearSound(cue, soundPlayer, soundLocation, bStopWhenOwnerDestroyed);
}
