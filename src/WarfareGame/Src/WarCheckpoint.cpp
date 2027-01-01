// checkpoints: what is kept of the players at one, its saved game, and the way back into the levels around it.
#include "UnParse.h"
#include "EngineNames.h"
#include "UnCallbackDevice.h"
#include "UnClass.h"
#include "UnClient.h"
#include "UnConfig.h"
#include "UnFile.h"
#include "UnFullScreenMovie.h"
#include "UnMemory.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnScript.h"
#include "UnTickable.h"
#include "UnWorld.h"
#include "UnBakeTour.h"
#include "WarContent.h"
#include "WarfareGameClasses.h"
#if defined(__APPLE__)
#include "UnParticleRender.h"
#endif

#include <cstdio>
#include <cstdlib>
#include <string>

#if defined(__vita__)
namespace host {
void ReportMemory(const char* when); // HostVita.h
void ChopMemory();
}
#endif

void FlushRenderingCommands();       // 824453f8
void NotifyStreamingOfLevelChange(); // slot 0xc of 82be81e4
#if defined(__vita__)
void StartBakeTour(AWarCheckpointManager* manager); // WarBakeTour.cpp
void StartWaves(); // the same, dev builds only
void StartStander();
void StartBloodTest();
void StartCheckpointTest();
void StartKillTest();
#endif

DOUBLE GCheckpointWarmupEnd = 0.0; // 82bed098

namespace {

#if defined(__APPLE__)
// dev aid, EDAY_KISMET="<seconds>:<what>|...": "list <text>" prints the script actions whose path or class has the text, "fire <text>"
// starts the first of them, "load" is the pause menu's "load last checkpoint", "functions" prints the bytes of parameters each script function wants. so a chapter's end is run without playing to it.
// "blood" hits the camera with a shotgun's blood, "spray <particle system>" starts one across the view 150 units in front of it. both tell of every emitter for two seconds, "sprays" of all there are for fifteen
class FKismetTest final : public FTickableObject {
public:
    UBOOL IsTickable() override { return 1; }
    void Tick(FLOAT) override
    {
        static std::string rest = std::getenv("EDAY_KISMET");
        static const DOUBLE start = appSeconds();
        TellSprays();
        APlayerController* const player = GEngine && GEngine->GamePlayers.Num() ? GEngine->GamePlayers(0)->Actor : nullptr;
        if (rest.empty() || !player || !player->Pawn || !GWorld || appSeconds() - start < std::atof(rest.c_str()))
            return;
        const size_t end = rest.find('|'), from = rest.find(':') + 1;
        const std::string what = rest.substr(from, end == std::string::npos ? end : end - from);
        rest = end == std::string::npos ? std::string() : rest.substr(end + 1);
        std::fprintf(stderr, "kismet test: %s\n", what.c_str());
        if (const ACamera* const camera = player->PlayerCamera)
            std::fprintf(stderr, "kismet test: the camera fades %d, %.2f of it\n", INT(camera->bEnableFading), static_cast<double>(camera->FadeAmount));
        if (what == "load") {
            player->ProcessEvent(player->FindFunctionChecked(FName(TEXT("RealLoadLastCheckpoint"))), nullptr);
            return;
        }
        if (what == "functions") {
            for (FObjectIterator it(UFunction::StaticClass()); it; ++it) {
                const UFunction* const function = static_cast<UFunction*>(*it);
                std::fprintf(stderr, "function %s %d %d\n", Plain(function->GetPathName()).c_str(), function->ParmsSize, function->NumParms);
            }
            return;
        }
        if (what == "sprays") {
            bAll = true;
            TellUntil = appSeconds() + 15.0;
            return;
        }
        if (what == "blood") {
            UObject* const blood = UObject::StaticFindObject(UClass::StaticClass(), reinterpret_cast<UObject*>(-1), TEXT("Emit_CameraBlood_Shotgun"));
            UFunction* const spawn = player->FindFunctionChecked(FName(TEXT("ClientSpawnCameraBlood")));
            std::fprintf(stderr, "kismet test: blood class %d, %d bytes\n", blood != nullptr, spawn->ParmsSize);
            alignas(16) BYTE parms[64] = {};
            if (!blood || spawn->ParmsSize > static_cast<INT>(sizeof(parms)))
                return;
            *reinterpret_cast<UObject**>(parms) = blood;
            player->ProcessEvent(spawn, parms);
            TellUntil = appSeconds() + 2.0;
            return;
        }
        if (what.compare(0, 6, "spray ") == 0) {
            const std::string name = what.substr(6);
            const std::u16string wide(name.begin(), name.end());
            auto* const system = static_cast<UParticleSystem*>(UObject::StaticFindObject(UParticleSystem::StaticClass(), reinterpret_cast<UObject*>(-1), reinterpret_cast<const TCHAR*>(wide.c_str())));
            std::fprintf(stderr, "kismet test: system found %d\n", system != nullptr);
            if (!system || !player->PlayerCamera)
                return;
            const auto& view = player->PlayerCamera->CameraCache.POV;
            FRotator across = view.Rotation;
            across.Yaw += 16384;
            auto* const emitter = static_cast<AWarEmitter*>(GWorld->SpawnActor(AWarEmitter::StaticClass(), NAME_None, view.Location + RotatorVector(view.Rotation) * 150.f, across, nullptr, 1));
            if (!emitter || !emitter->ParticleSystemComponent)
                return;
            emitter->ParticleSystemComponent->SetTemplate(system);
            Spray = emitter->ParticleSystemComponent;
            TellUntil = appSeconds() + 2.0;
            return;
        }
        const bool fire = what.compare(0, 5, "fire ") == 0;
        const std::string text = what.substr(5);
        for (FObjectIterator it(USequenceOp::StaticClass()); it; ++it) {
            USequenceOp* const op = static_cast<USequenceOp*>(*it);
            if (!op->ParentSequence || !op->InputLinks.Num())
                continue;
            const std::string name = Plain(op->GetPathName()) + " (" + Plain(op->Class->GetName()) + ")";
            if (name.find(text) == std::string::npos)
                continue;
            std::fprintf(stderr, "kismet test: %s %s\n", fire ? "starts" : "has", name.c_str());
            if (!fire)
                continue;
            op->InputLinks(0).bHasImpulse = 1;
            op->ParentSequence->QueueSequenceOp(op, 0);
            break;
        }
    }

private:
    // material, shaders and first particle of each emitter of the blood or the spray, four times a second
    void TellSprays()
    {
        static DOUBLE next = 0.0;
        if (appSeconds() > TellUntil || appSeconds() < next || !GWorld)
            return;
        next = appSeconds() + 0.25;
        for (FObjectIterator it(UParticleSystemComponent::StaticClass()); it; ++it) {
            const auto* const system = static_cast<UParticleSystemComponent*>(*it);
            if (!system->bAttached || (!bAll && system != Spray && !Cast<AEmit_CameraBlood>(system->Owner)))
                continue;
            INT particles = 0;
            for (INT i = 0; i < system->EmitterInstances.Num(); i++)
                if (const auto* const one = static_cast<const FEmitterInstance*>(system->EmitterInstances(i)))
                    particles += one->ActiveParticles;
            if (bAll && !particles)
                continue;
            std::fprintf(stderr, "spray %s: owner %s, active %d group %d drawn %.2f s ago\n", system->Template ? Plain(system->Template->GetName()).c_str() : "none", system->Owner ? Plain(system->Owner->GetName()).c_str() : "none",
                INT(system->bIsActive), INT(system->DepthPriorityGroup), static_cast<double>(GWorld->GetTimeSeconds() - system->LastRenderTime));
            for (INT i = 0; i < system->EmitterInstances.Num(); i++) {
                const auto* const one = static_cast<const FEmitterInstance*>(system->EmitterInstances(i));
                if (!one)
                    continue;
                UMaterialInstance* const used = one->SpriteTemplate ? static_cast<const UParticleSpriteEmitter*>(one->SpriteTemplate)->Material : nullptr;
                const FMaterial* const material = used && used->GetInstance(0) ? used->GetInstance(0)->GetMaterial() : nullptr;
                const FMaterialShaderMap* const map = material ? material->ShaderMap.Reference : nullptr;
                std::fprintf(stderr, "  emitter %d: %d particles, %s, blend %d, light %d, sprite shaders %d, subuv shaders %d, for particles %d\n", i, one->ActiveParticles, used ? Plain(used->GetPathName()).c_str() : "no material",
                    material ? INT(material->GetBlendMode()) : -1, material ? INT(material->GetLightingModel()) : -1, map && map->GetMeshShaderMap(&FParticleVertexFactory::StaticType),
                    map && map->GetMeshShaderMap(&FParticleSubUVVertexFactory::StaticType), material ? INT(material->IsUsedWithParticleSystem()) : -1);
                if (const FBaseParticle* const drop = one->GetLiveParticle(0))
                    std::fprintf(stderr, "    age %.2f size %.1f %.1f %.1f color %.3f %.3f %.3f %.3f at %.0f %.0f %.0f\n", static_cast<double>(drop->RelativeTime), static_cast<double>(drop->Size.X), static_cast<double>(drop->Size.Y),
                        static_cast<double>(drop->Size.Z), static_cast<double>(drop->Color.R), static_cast<double>(drop->Color.G), static_cast<double>(drop->Color.B), static_cast<double>(drop->Color.A),
                        static_cast<double>(drop->Location.X), static_cast<double>(drop->Location.Y), static_cast<double>(drop->Location.Z));
            }
        }
    }
    const UParticleSystemComponent* Spray = nullptr;
    DOUBLE TellUntil = 0.0;
    bool bAll = false;
    static std::string Plain(const FString& text)
    {
        std::string plain;
        for (const TCHAR* at = *text; *at; at++)
            plain += static_cast<char>(*at);
        return plain;
    }
};
#endif

constexpr INT NumPlayers = 2;
constexpr INT NumWeapons = 4;
constexpr BYTE SLOT_None = 4;
constexpr INT StreamingVolumeDelay = 3;
constexpr INT StreamingVolumeDelayBeforeCleanup = 2;
constexpr DWORD CALLBACK_EndOfFrame = 0x30;
constexpr DWORD CALLBACK_LevelsGone = 0x2d;
constexpr DWORD MOVIE_StreamedLoop = 0x81;
constexpr INT LastLinearChapter = 0xf;
constexpr INT LastChapter = 0x20;
constexpr INT OneBasedChapters = 0x25;
constexpr INT FirstChapterWithoutLevel = 0x1f;

// what a checkpoint file holds (0xe4 bytes)
struct FCheckpointHeader {
    INT Version = 0;                            // 0x00
    INT ChapterPoint = -1;                      // 0x04
    FString MapName;                            // 0x08
    FString CheckpointName;                     // 0x14
    FString PersistentLevelName;                // 0x20
    FString PackageName;                        // 0x2c, the level the checkpoint is in
    FString PathName;                           // 0x38
    FString WeaponName[NumPlayers][NumWeapons]; // 0x44
    INT AmmoSpare[NumPlayers][NumWeapons] = {}; // 0xa4
    INT AmmoUsed[NumPlayers][NumWeapons] = {};  // 0xc4
};

// 821b8880
FArchive& operator<<(FArchive& ar, FCheckpointHeader& header)
{
    ar << header.Version;
    if (header.Version < 2)
        header.ChapterPoint = -1;
    else
        ar << header.ChapterPoint;
    ar << header.MapName << header.CheckpointName << header.PersistentLevelName << header.PackageName << header.PathName;
    for (INT player = 0; player < NumPlayers; player++)
        for (INT i = 0; i < NumWeapons; i++)
            ar << header.WeaponName[player][i] << header.AmmoSpare[player][i] << header.AmmoUsed[player][i];
    return ar;
}

void ReadHeader(const TArray<BYTE>& bytes, FCheckpointHeader& header)
{
    FMemoryReader reader(bytes.Num() ? &bytes(0) : nullptr, bytes.Num(), TEXT("Checkpoint"));
    reader.ArForceByteSwapping = SwapConsoleFiles;
    reader << header;
}

struct FShowLoadingMovieParms {
    BITFIELD bShowMovie : 1;
    BITFIELD : 0;
    BITFIELD bPauseAfterHide : 1;
    FLOAT PauseDuration;
};

void SendEvent(UObject* object, const TCHAR* name, void* parms = nullptr) { object->ProcessEvent(object->FindFunctionChecked(FName(name)), parms); }

void ShowLoadingMovie(AWarPC* player, UBOOL bShow, UBOOL bPause, FLOAT duration)
{
    FShowLoadingMovieParms parms = {};
    parms.bShowMovie = bShow;
    parms.bPauseAfterHide = bPause;
    parms.PauseDuration = duration;
    SendEvent(player, TEXT("ClientShowLoadingMovie"), &parms);
}

void SetWarmupPause(UObject* player, UBOOL bPause)
{
    struct {
        BITFIELD bDesiredPauseState : 1;
    } parms = {};
    parms.bDesiredPauseState = bPause;
    SendEvent(player, TEXT("WarmupPause"), &parms);
}

void SendCommitMapChange(APlayerController* player, UBOOL bSkipStartup, UBOOL bSkipBeginning)
{
    struct {
        BITFIELD bShouldSkipLevelStartupEvent : 1;
        BITFIELD : 0;
        BITFIELD bShouldSkipLevelBeginningEvent : 1;
    } parms = {};
    parms.bShouldSkipLevelStartupEvent = bSkipStartup;
    parms.bShouldSkipLevelBeginningEvent = bSkipBeginning;
    SendEvent(player, TEXT("ClientCommitMapChange"), &parms);
}

// 821bc8d8
void SendCheckpointLevels(AWarPC* player, const FString& package, const FString& persistent, const FString& path)
{
    struct {
        FString CheckpointPackageName;
        FString PersistentLevelName;
        FString CheckpointPathname;
    } parms;
    parms.CheckpointPackageName = package;
    parms.PersistentLevelName = persistent;
    parms.CheckpointPathname = path;
    SendEvent(player, TEXT("ClientProcessCheckpointLevels"), &parms);
}

INT GetFirstUser() { return GEngine && GEngine->GamePlayers.Num() > 0 ? GEngine->GamePlayers(0)->ControllerId : -1; }

// 821b5e48
UBOOL SaveToDevice(const TArray<BYTE>& bytes, const char* fileName, const FString& friendlyName)
{
    const INT user = GetFirstUser();
    const INT device = FindSaveGames(user)->GetCurrentDeviceID(user);
    return WriteSaveGame(device, user, fileName, *friendlyName, bytes.Num(), bytes.Num() ? &bytes(0) : nullptr);
}

// 821b5f30
UBOOL LoadFromDevice(const char* fileName, TArray<BYTE>& bytes)
{
    const INT user = GetFirstUser();
    const INT device = FindSaveGames(user)->GetCurrentDeviceID(user);
    if (!device)
        return 0;
    FContentData content = {};
    content.DeviceId = device;
    content.ContentType = CONTENTTYPE_SavedGame;
    strncpy(content.FileName, fileName, sizeof(content.FileName) - 1);
    void* data = nullptr;
    DWORD size = 0;
    if (LoadSaveGame(content, user, data, size))
        return 0;
    bytes.Empty();
    bytes.AddZeroed(size);
    if (size)
        memcpy(&bytes(0), data, size);
    appFree(data);
    return 1;
}

// 821b8768
FString GetCheckpointPath(const FString& name)
{
    const FString folder = Printf(TEXT("..\\%sGame\\"), GGameName) + TEXT("Checkpoints");
    GFileManager->MakeDirectory(*folder, 1);
    return folder + TEXT("\\") + (name.Len() ? *name : TEXT("default_checkpoint.sav"));
}

struct FPlayerPawns {
    APawn* Pawn[NumPlayers] = {}; // Marcus and Dom
};

// 821b8610
FPlayerPawns FindPlayerPawns()
{
    const FName names[NumPlayers] = {FName(TEXT("Pawn_COGMarcus")), FName(TEXT("Pawn_COGDom"))};
    FPlayerPawns pawns;
    for (FActorIterator it; it; ++it) {
        const FName name = (*it)->Class->GetFName();
        for (INT i = 0; i < NumPlayers; i++) {
            if (name == names[i]) {
                pawns.Pawn[i] = static_cast<APawn*>(*it);
                break;
            }
        }
    }
    return pawns;
}

// chapters 11 to 15 of the story and those after 19 stand one place further on in the list of the menus
INT GetChapterFromLinear(INT order, UBOOL bZeroBased)
{
    if (order == LastLinearChapter)
        order = LastChapter;
    else if ((order >= 10 && order < 15) || order > 18)
        order++;
    return bZeroBased ? order : order + OneBasedChapters;
}

// lets the game run again and takes the loading movie away, each after its own time. deletes itself. (0x14 bytes)
class FDelayedUnpause : public FTickableObject {
public:
    // 821b82f8
    FDelayedUnpause(FLOAT unpauseTime, FLOAT movieTime) : UnpauseTime(unpauseTime), bIsUnpaused(0), MovieTime(movieTime), bIsMovieStopped(0) {}
    void Tick(FLOAT deltaTime) override; // 82170000
    UBOOL IsTickable() override { return 1; }
    UBOOL IsTickableWhenPaused() override { return 1; }

private:
    FLOAT UnpauseTime;     // 0x4
    UBOOL bIsUnpaused;     // 0x8
    FLOAT MovieTime;       // 0xc
    UBOOL bIsMovieStopped; // 0x10
};

// 82170000
void FDelayedUnpause::Tick(FLOAT deltaTime)
{
    MovieTime -= deltaTime;
    UnpauseTime -= deltaTime;
    if (!bIsUnpaused && UnpauseTime <= 0.f) {
        if (GEngine->GamePlayers(0) && GEngine->GamePlayers(0)->Actor)
            SetWarmupPause(GEngine->GamePlayers(0)->Actor, 0);
        for (INT i = 0; i < GEngine->GamePlayers.Num(); i++)
            if (GEngine->GamePlayers(i) && GEngine->GamePlayers(i)->Actor && GEngine->GamePlayers(i)->Actor->ForceFeedbackManager)
                GEngine->GamePlayers(i)->Actor->ForceFeedbackManager->bIsPaused = 0;
        bIsUnpaused = 1;
    }
    if (!bIsMovieStopped && MovieTime <= 0.f) {
        GFullScreenMovie->GameThreadStopMovie(0.f);
        bIsMovieStopped = 1;
    }
    if (bIsUnpaused && bIsMovieStopped)
        delete this;
}

// runs the game for a moment and holds it again, so that the level is drawn once before the pause (0x1c bytes)
class FDelayedPauseUnpause : public FDelayedUnpause {
public:
    FDelayedPauseUnpause(FLOAT unpauseTime, FLOAT movieTime, FLOAT pauseTime) : FDelayedUnpause(unpauseTime, movieTime), PauseTime(pauseTime), bIsPaused(0) {}

    // 82170190
    void Tick(FLOAT deltaTime) override
    {
        PauseTime -= deltaTime;
        if (!bIsPaused && PauseTime <= 0.f) {
            if (GEngine && GEngine->GamePlayers(0) && GEngine->GamePlayers(0)->Actor)
                SetWarmupPause(GEngine->GamePlayers(0)->Actor, 1);
            bIsPaused = 1;
        }
        FDelayedUnpause::Tick(deltaTime);
    }

private:
    FLOAT PauseTime; // 0x14
    UBOOL bIsPaused; // 0x18
};

void ProcessCheckpointLevels(AWarCheckpointManager* manager, const FString& packageName, const FString& persistentName, const FString& pathName);
void LoadCheckpoint(AWarCheckpointManager* manager, UBOOL bIsFirstLoad);
void StartGameFromOptions();

// what is asked for while the game ticks is done when the frame is over
class FCheckpointDevice : public FCallbackEventDevice {
public:
    using FCallbackEventDevice::Send;
    void Send(DWORD type) override; // 821b43f8

    // 821b4370
    void Register()
    {
        if (bIsRegistered)
            return;
        GCallbackEvent->Register(CALLBACK_EndOfFrame, this);
        GCallbackEvent->Register(CALLBACK_LevelsGone, this);
        bIsRegistered = 1;
    }

    UBOOL bIsRegistered = 0;                         // 82bbd2d0
    AWarCheckpointManager* LevelsManager = nullptr;  // 82bfad10
    FString PackageName;                             // 82bfad14
    FString PersistentName;                          // 82bfad20
    FString PathName;                                // 82bfad2c
    UBOOL bProcessLevels = 0;                        // 82bfad38
    UBOOL bStartGame = 0;                            // 82bfad3c
    AWarPC* Caller = nullptr;                        // 82bfad40
    AWarCheckpointManager* LoadManager = nullptr;    // 82bfad44
    UBOOL bLoadCheckpoint = 0;                       // 82bfad48
};

FCheckpointDevice CheckpointDevice;  // 82bbd2cc
TArray<BYTE> LastCheckpointData;     // 82bfb36c
UBOOL bStreamNextChapter = 0;        // 82beced4
INT StreamedChapter = 0;             // 82beced8

// 821b43f8
void FCheckpointDevice::Send(DWORD type)
{
    if (type == CALLBACK_EndOfFrame) {
        if (bProcessLevels) {
            ProcessCheckpointLevels(LevelsManager, PackageName, PersistentName, PathName);
            LevelsManager = nullptr;
            bProcessLevels = 0;
        }
        if (bStartGame) {
            StartGameFromOptions();
            bStartGame = 0;
        }
        if (bLoadCheckpoint) {
            LoadCheckpoint(LoadManager, 0);
            SendEvent(Caller, TEXT("PostLoadCheckpoint"));
            bLoadCheckpoint = 0;
            Caller = nullptr;
            LoadManager = nullptr;
        }
    } else if (type == CALLBACK_LevelsGone) {
        bProcessLevels = 0;
        bStartGame = 0;
        bLoadCheckpoint = 0;
    }
}

// a machine that is a server for this player, and the player is not the second one of another machine
UNetConnection* GetOwnConnection(const APlayerController* player)
{
    UNetConnection* const connection = Cast<UNetConnection>(player->Player);
    return connection && !connection->GetUChildConnection() ? connection : nullptr;
}

USequence* GetRootSequence()
{
    const ULevel* const level = GWorld->PersistentLevel;
    return level->GameSequences.Num() ? level->GameSequences(0) : nullptr;
}

void CopyLoadout(FCheckpointLoadout& loadout, const FCheckpointHeader& header, INT player)
{
    for (INT i = 0; i < NumWeapons; i++) {
        loadout.WeaponName[i] = header.WeaponName[player][i];
        loadout.WeaponAmmoSpare[i] = header.AmmoSpare[player][i];
        loadout.WeaponAmmoUsed[i] = header.AmmoUsed[player][i];
    }
    loadout.bIsValid = 1;
}

// 821b9ca8: hides all levels, then brings back those the checkpoint wants
void ProcessCheckpointLevels(AWarCheckpointManager* manager, const FString& packageName, const FString& persistentName, const FString& pathName)
{
    const DOUBLE start = static_cast<DOUBLE>(appCycles()) * GSecondsPerCycle;
    TArray<AWarPC*> players;
    for (AController* controller = manager->WorldInfo->ControllerList; controller; controller = controller->NextController)
        if (AWarPC* const player = Cast<AWarPC>(controller))
            players.AddItem(player);
    TArray<ULevelStreamingKismet*> levels;
    for (INT i = 0; i < manager->WorldInfo->StreamingLevels.Num(); i++) {
        ULevelStreamingKismet* const level = Cast<ULevelStreamingKismet>(manager->WorldInfo->StreamingLevels(i));
        if (level && !(level->PackageName == NAME_None))
            levels.AddItem(level);
    }

    if (GEngine->Client) {
        if (UAudioDevice* const audio = GEngine->Client->GetAudioDevice())
            audio->StopAllSounds(0);
        GEngine->Client->ForceClearForceFeedback();
    }
    GWorld->StreamingVolumeUpdateDelay = 0;

    for (INT i = 0; i < levels.Num(); i++) {
        ULevelStreamingKismet* const level = levels(i);
        if (level->bIsFullyStatic)
            continue;
        level->bShouldBeLoaded = 0;
        level->bShouldBeVisible = 0;
        for (INT p = 0; p < players.Num(); p++)
            if (UNetConnection* const connection = Cast<UNetConnection>(players(p)->Player))
                RemoveItem(connection->ClientVisibleLevelNames, level->PackageName);
    }
    GWorld->FlushLevelStreaming(nullptr, 0);
    static_cast<UGameEngine*>(GEngine)->CancelPendingMapChange();

    // actions that wait for levels would wait for ever
    TArray<USequenceObject*> actions;
    if (USequence* const root = GetRootSequence()) {
        root->FindSeqObjectsByClass(USeqAct_PrepareMapChange::StaticClass(), actions, 1);
        root->FindSeqObjectsByClass(USeqAct_WaitForLevelsVisible::StaticClass(), actions, 1);
        root->FindSeqObjectsByClass(USeqAct_LevelVisibility::StaticClass(), actions, 1);
        root->FindSeqObjectsByClass(USeqAct_MultiLevelStreaming::StaticClass(), actions, 1);
        root->FindSeqObjectsByClass(USeqAct_LevelStreaming::StaticClass(), actions, 1);
    }
    for (INT i = 0; i < actions.Num(); i++) {
        USequenceOp* const action = static_cast<USequenceOp*>(actions(i));
        action->bActive = 0;
        RemoveItem(action->ParentSequence->ActiveSequenceOps, action);
        for (INT l = 0; l < action->InputLinks.Num(); l++)
            action->InputLinks(l).bHasImpulse = 0;
    }
    UObject::CollectGarbage(RF_Native, 1);
    FlushRenderingCommands();
#if defined(__vita__)
    // (the piece kept back for a load is taken again here, while the free memory lies in large pieces)
    host::ChopMemory();
    host::ReportMemory("old checkpoint unloaded");
#endif

    INT checkpointLevel = -1;
    if (!(packageName == persistentName)) {
        const FName name(*packageName);
        for (INT i = 0; i < levels.Num(); i++) {
            if (levels(i)->PackageName == name) {
                levels(i)->bShouldBeLoaded = 1;
                levels(i)->bShouldBeVisible = 1;
                checkpointLevel = i;
                break;
            }
        }
        GWorld->FlushLevelStreaming(nullptr, 0);
    }
    manager->CurrCheckpoint = static_cast<AWarCheckpoint*>(UObject::StaticFindObject(AWarCheckpoint::StaticClass(), nullptr, *pathName));
    for (INT i = 0; i < levels.Num(); i++) {
        if (levels(i)->bIsFullyStatic && i != checkpointLevel) {
            levels(i)->bShouldBeLoaded = 0;
            levels(i)->bShouldBeVisible = 0;
        }
    }

    const TArray<FCheckpointOverride>& overrides = manager->CurrCheckpoint->Overrides;
    for (INT i = 0; i < overrides.Num(); i++) {
        const FCheckpointOverride& item = overrides(i);
        for (INT l = 0; l < levels.Num(); l++)
            if (levels(l)->PackageName == item.LevelName && item.StreamingVolumeOverride)
                for (INT v = 0; v < levels(l)->EditorStreamingVolumes.Num(); v++)
                    levels(l)->EditorStreamingVolumes(v)->bDisabled = item.StreamingVolumeOverride == 2;
    }
    GWorld->UpdateStreamingVolumes(&manager->CurrCheckpoint->Location);
    for (INT i = 0; i < overrides.Num(); i++) {
        const FCheckpointOverride& item = overrides(i);
        for (INT l = 0; l < levels.Num(); l++) {
            if (!(levels(l)->PackageName == item.LevelName))
                continue;
            if (item.LevelLoadOverride)
                levels(l)->bShouldBeLoaded = item.LevelLoadOverride == 1;
            if (item.LevelVisibilityOverride)
                levels(l)->bShouldBeVisible = item.LevelVisibilityOverride == 1;
        }
    }

    for (INT p = 0; p < players.Num(); p++) {
        if (!GetOwnConnection(players(p)))
            continue;
        for (INT l = 0; l < levels.Num(); l++)
            players(p)->eventLevelStreamingStatusChanged(levels(l), levels(l)->bShouldBeLoaded, levels(l)->bShouldBeVisible, levels(l)->bShouldBlockOnLoad);
        SendEvent(players(p), TEXT("ClientFlushLevelStreaming"));
    }
    UWorld::CleanUpForLevelTransition();
    UObject::CollectGarbage(RF_Native, 1);
    FlushRenderingCommands();
    GWorld->FlushLevelStreaming(nullptr, 0);

    // the time this took is no reason to drop a connection
    const DOUBLE elapsed = static_cast<DOUBLE>(appCycles()) * GSecondsPerCycle - start;
    if (UNetDriver* const driver = GWorld->NetDriver) {
        if (driver->ServerConnection)
            driver->ServerConnection->LastReceiveTime += elapsed;
        for (INT i = 0; i < driver->ClientConnections.Num(); i++)
            driver->ClientConnections(i)->LastReceiveTime += elapsed;
    }
    for (INT p = 0; p < players.Num(); p++)
        SendEvent(players(p), TEXT("ServerNotifyClientLoadedCheckpoint"));
    NotifyStreamingOfLevelChange();
}

// 821b9608: puts the players back to the checkpoint of the data
void LoadCheckpoint(AWarCheckpointManager* manager, UBOOL bIsFirstLoad)
{
    GFullScreenMovie->GameThreadPlayMovie(MOVIE_StreamedLoop, TEXT("Startup.sfd"), 0);
    FCheckpointHeader header;
    ReadHeader(manager->CheckpointData, header);
    std::fprintf(stderr, "checkpoint: %s, %d bytes of it\n", bIsFirstLoad ? "the chapter begins" : "the last one is loaded again", static_cast<int>(manager->CheckpointData.Num()));
    AWorldInfo* const info = manager->WorldInfo;

    for (AController* controller = info->ControllerList; controller; controller = controller->NextController) {
        AWarPC* const player = Cast<AWarPC>(controller);
        UNetConnection* const connection = player ? GetOwnConnection(player) : nullptr;
        if (!connection)
            continue;
        ShowLoadingMovie(player, 1, 0, 0.f);
        SendCheckpointLevels(player, header.PackageName, header.PersistentLevelName, header.PathName);
        connection->FlushNet();
    }
    ProcessCheckpointLevels(manager, header.PackageName, header.PersistentLevelName, header.PathName);
    GWorld->StreamingVolumeUpdateDelay = StreamingVolumeDelay;
    if (bIsFirstLoad)
        GWorld->GetWorldInfo()->NotifyMatchStarted(1, manager->CurrCheckpoint->bIsLevelBeginning, 1);

    const FPlayerPawns pawns = FindPlayerPawns();
    for (AController* controller = info->ControllerList; controller; controller = controller->NextController)
        if (Cast<AWarPC>(controller))
            SendEvent(info->GRI, TEXT("SetCurrentChapterPoint"), &header.ChapterPoint);

    APawn* const marcus = pawns.Pawn[0];
    for (INT i = 0; i < NumPlayers; i++) {
        APawn* const pawn = pawns.Pawn[i];
        if (AWarPC* const player = pawn ? Cast<AWarPC>(pawn->Controller) : nullptr) {
            struct {
                APawn* WP;
                AWarPC* WPC;
            } teleport = {pawn, player};
            SendEvent(manager->CurrCheckpoint, TEXT("HandlePawnTeleport"), &teleport);
            if (static_cast<AWarPawn*>(pawn)->SpecialMove) {
                BYTE none = 0;
                SendEvent(player, TEXT("ServerDictateSpecialMove"), &none);
            }
            CopyLoadout(player->CKP_Loadout, header, i);
            player->bShouldCheckPointTeleport = 1;
            SendEvent(Cast<AWarGame>(GWorld->GetWorldInfo()->Game), TEXT("RestartFromCheckpoint"), const_cast<AWarPC**>(&teleport.WPC));
        }
        // a second player that joins later gets the weapons of Dom from here
        if (i == 1)
            if (AWarPC* const player = marcus ? Cast<AWarPC>(marcus->Controller) : nullptr)
                CopyLoadout(player->DomTempLoadout, header, i);
    }

    AWarCheckpoint* const checkpoint = manager->CurrCheckpoint;
    if (checkpoint)
        for (INT i = 0; i < checkpoint->GeneratedEvents.Num(); i++)
            if (USeqEvt_CheckpointActivated* const event = Cast<USeqEvt_CheckpointActivated>(checkpoint->GeneratedEvents(i)))
                event->CheckActivate(manager, marcus, 0, nullptr);

    FLOAT pause = 1.f;
    if (!bIsFirstLoad) {
        if (checkpoint)
            pause = checkpoint->CheckpointLoadTextureWarmupPause;
        if (GEngine && GEngine->GamePlayers(0) && GEngine->GamePlayers(0)->Actor)
            SetWarmupPause(GEngine->GamePlayers(0)->Actor, 1);
    } else if (checkpoint) {
        pause = checkpoint->ChapterLoadTextureWarmupPause;
    }
    new FDelayedUnpause(pause, pause + 0.1f);

    for (AController* controller = info->ControllerList; controller; controller = controller->NextController) {
        AWarPC* const player = Cast<AWarPC>(controller);
        if (player && Cast<UNetConnection>(player->Player) && !Cast<UChildConnection>(player->Player))
            ShowLoadingMovie(player, 0, 1, pause);
    }
}

// a saved game that is missing or damaged names no level to go to
void ReturnToMenu()
{
    std::fprintf(stderr, "checkpoint: no level to start, back to the menu\n");
    bStreamNextChapter = 0;
    GWorld->bDelaySequenceStart = 0;
    GFullScreenMovie->GameThreadStopMovie(0.f);
    static_cast<UGameEngine*>(GEngine)->SetClientTravel(TEXT("?closed"), TRAVEL_Absolute);
}

// 821b4620: starts at the chapter or the saved game that the address asks for
void StartGameFromOptions()
{
    UGameEngine* const engine = static_cast<UGameEngine*>(GEngine);
    AWorldInfo* const info = GWorld->GetWorldInfo();
    INT chapter;
    if (!bStreamNextChapter) {
        chapter = appAtoi(GetURLOption(engine->LastURL, TEXT("LoadChapter="), TEXT("-1")));
    } else {
        GWorld->FlushLevelStreaming(nullptr, 0);
        for (AController* controller = info->ControllerList; controller; controller = controller->NextController) {
            if (APlayerController* const player = controller->GetAPlayerController()) {
                player->eventClientPrepareMapChange(FName(TEXT("SP_EBA_Cin_P")), 1, 1);
                SendCommitMapChange(player, 0, 0);
            }
        }
        while (!engine->CommitMapChange(0, 0))
            UObject::FlushAsyncLoading();
        chapter = GetChapterFromLinear(StreamedChapter, 0);
    }
    const UBOOL hasChapter = chapter != -1;
    const FString fileName = hasChapter ? Printf(TEXT("chapter%d.sav"), chapter) : FString();

    AWarCheckpointManager* manager = nullptr;
    TArray<FName> levelNames;
    if (HasURLOption(engine->LastURL, TEXT("LoadSaveGame")) || hasChapter) {
        for (AController* controller = info->ControllerList; controller && !manager; controller = controller->NextController)
            if (const AWarPC* const player = Cast<AWarPC>(controller))
                manager = player->WCM;
        if (!manager)
            return ReturnToMenu();
        if (!manager->LoadCheckpointData(fileName))
            manager->CheckpointData = LastCheckpointData;
        if (!manager->CheckpointData.Num())
            return ReturnToMenu();
        if (hasChapter)
            manager->SaveCheckpointData(FString());
        LastCheckpointData = manager->CheckpointData;
        FCheckpointHeader header;
        ReadHeader(manager->CheckpointData, header);
        if (!header.PersistentLevelName.Len())
            return ReturnToMenu();
        levelNames.AddItem(FName(*header.PersistentLevelName));
        GWorld->bDelaySequenceStart = 1;
    }

    if (!levelNames.Num())
        return ReturnToMenu();

    // the events of the level start wait until the checkpoint is in place
    const UBOOL isLoading = levelNames.Num() > 0;
    if (!bStreamNextChapter) {
        engine->PrepareMapChange(levelNames);
    } else {
        for (AController* controller = info->ControllerList; controller; controller = controller->NextController) {
            if (APlayerController* const player = controller->GetAPlayerController()) {
                player->eventClientPrepareMapChange(levelNames(0), 1, 1);
                SendCommitMapChange(player, isLoading, isLoading);
            }
        }
    }
    while (!engine->CommitMapChange(isLoading, isLoading)) {
        if (engine->LevelsToLoadForPendingMapChange.Num() < 1)
            return ReturnToMenu();
        UObject::FlushAsyncLoading();
    }
    bStreamNextChapter = 0;
    GWorld->StreamingVolumeUpdateDelay = 0;
    if (isLoading) {
        LoadCheckpoint(manager, 1);
        GWorld->bDelaySequenceStart = 0;
#if defined(__APPLE__)
        static FKismetTest* const test = std::getenv("EDAY_KISMET") ? new FKismetTest : nullptr;
        (void)test;
#endif
#if defined(__vita__)
        if (BakeTourOn())
            StartBakeTour(manager);
#if defined(EDAY_CENSUS)
        if (std::getenv("EDAY_START_WAVES"))
            StartWaves();
        if (std::getenv("EDAY_STAND_AT"))
            StartStander();
        if (std::getenv("EDAY_CAMERA_BLOOD"))
            StartBloodTest();
        if (std::getenv("EDAY_LOAD_CHECKPOINT"))
            StartCheckpointTest();
        if (std::getenv("EDAY_KILL_ENEMIES"))
            StartKillTest();
#endif
#endif
        GCheckpointWarmupEnd = static_cast<DOUBLE>(appCycles()) * GSecondsPerCycle + manager->CurrCheckpoint->ChapterLoadTextureWarmupPause + 10.0;
    }
}

} // namespace

#if defined(__vita__)
// for the tour (WarBakeTour.cpp): the levels as a checkpoint wants them, without its players and events, and the game held
void SetCheckpointLevels(AWarCheckpointManager* manager, const FString& package, const FString& persistent, const FString& path)
{
    ProcessCheckpointLevels(manager, package, persistent, path);
}
void HoldGame(UBOOL bHold)
{
    if (GEngine && GEngine->GamePlayers.Num() && GEngine->GamePlayers(0)->Actor)
        SetWarmupPause(GEngine->GamePlayers(0)->Actor, bHold);
}
#endif

// 821b8a18
UBOOL AWarCheckpointManager::GenerateCheckpointData()
{
    CheckpointData.Empty();
    FMemoryWriter writer(CheckpointData);
    writer.ArForceByteSwapping = SwapConsoleFiles;
    FCheckpointHeader header;
    header.Version = CheckpointVersion;
    header.MapName = CurrCheckpoint->MapName;
    header.CheckpointName = CurrCheckpoint->CheckpointName;
    for (AController* controller = WorldInfo->ControllerList; controller; controller = controller->NextController) {
        if (Cast<AWarPC>(controller)) {
            header.ChapterPoint = static_cast<AWarGRI*>(WorldInfo->GRI)->TheChapterPointToStartAt;
            break;
        }
    }
    // the map that only holds the others does not count
    const ULevel* level = GWorld->PersistentLevel;
    if (!appStricmp(*level->GetOutermost()->GetName(), TEXT("wargame_p")))
        level = GWorld->Levels(1);
    header.PersistentLevelName = level->GetOutermost()->GetName();
    header.PackageName = CurrCheckpoint->GetOutermost()->GetName();
    header.PathName = CurrCheckpoint->GetPathName();

    const FPlayerPawns pawns = FindPlayerPawns();
    APawn* const marcus = pawns.Pawn[0];
    for (INT player = 0; player < NumPlayers; player++) {
        const APawn* pawn = pawns.Pawn[player];
        if (!pawn && marcus) {
            const AWarPC* const pc = Cast<AWarPC>(marcus->Controller);
            if (pc && pc->DomTempLoadout.bIsValid) {
                for (INT i = 0; i < NumWeapons; i++) {
                    header.WeaponName[player][i] = pc->DomTempLoadout.WeaponName[i];
                    header.AmmoSpare[player][i] = pc->DomTempLoadout.WeaponAmmoSpare[i];
                    header.AmmoUsed[player][i] = pc->DomTempLoadout.WeaponAmmoUsed[i];
                }
                continue;
            }
            pawn = marcus;
        }
        if (!pawn || !pawn->InvManager)
            continue;
        INT count = 0;
        for (AInventory* item = pawn->InvManager->InventoryChain; item && count < NumWeapons; item = item->Inventory) {
            const AWarWeapon* const weapon = Cast<AWarWeapon>(item);
            if (!weapon || weapon->CharacterSlot == SLOT_None)
                continue;
            const INT slot = NumWeapons - 1 - weapon->CharacterSlot;
            header.WeaponName[player][slot] = weapon->Class->GetPathName();
            header.AmmoSpare[player][slot] = weapon->SpareAmmoCount;
            header.AmmoUsed[player][slot] = weapon->AmmoUsedCount;
            count++;
        }
    }
    writer << header;
    return 1;
}

// 821b8998: the name is not used, there is one file for each player
UBOOL AWarCheckpointManager::SaveCheckpointData(const FString&) { return SaveToDevice(CheckpointData, DefaultCheckpointFile, SaveGameFriendlyName); }

// 821b94d8: without a name it is the saved game, with one a file of the disc
UBOOL AWarCheckpointManager::LoadCheckpointData(const FString& overrideFilename)
{
    if (!overrideFilename.Len())
        return LoadFromDevice(DefaultCheckpointFile, CheckpointData);
    FArchive* const reader = GFileManager->CreateFileReader(*GetCheckpointPath(overrideFilename));
    return reader ? appLoadFileToArray(CheckpointData, reader) : 0;
}

// 821b95b0
void AWarCheckpointManager::DelayedLoadCheckpoint(AWarPC* caller)
{
    CheckpointDevice.Register();
    CheckpointDevice.Caller = caller;
    CheckpointDevice.LoadManager = this;
    CheckpointDevice.bLoadCheckpoint = 1;
}

// 821ba838
UBOOL AWarCheckpointManager::IsCheckpointInCurrentPMap()
{
    if (!CheckpointData.Num())
        return 0;
    FCheckpointHeader header;
    ReadHeader(CheckpointData, header);
    for (INT i = 0; i < WorldInfo->StreamingLevels.Num(); i++)
        if (const ULevelStreamingPersistent* const level = Cast<ULevelStreamingPersistent>(WorldInfo->StreamingLevels(i)))
            return level->PackageName.ToString() == header.PersistentLevelName;
    return 1;
}

// 821bab98
UBOOL AWarCheckpointManager::MEMDEBUG_StreamNextChapter()
{
    if (StreamedChapter != LastLinearChapter && GetChapterFromLinear(StreamedChapter, 1) == FirstChapterWithoutLevel)
        return 0;
    StreamedChapter++;
    bStreamNextChapter = 1;
    GEngine->GamePlayers(0)->Actor->ConsoleCommand(FString(TEXT("ce StreamNextChapter")), 1);
    return 1;
}

// 821ba960
void AWarCheckpointManager::execGetLinearOrderFromChapterNumber(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(chapter);
    P_GET_UBOOL(bZeroBased);
    P_FINISH;
    if (!bZeroBased)
        chapter -= OneBasedChapters;
    if (chapter == LastChapter)
        chapter = LastLinearChapter;
    else if ((chapter >= 11 && chapter < 16) || chapter > 18)
        chapter--;
    *static_cast<INT*>(Result) = chapter;
}

// 821baa80
void AWarCheckpointManager::execGetChapterNumberFromLinearOrder(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(order);
    P_GET_UBOOL(bZeroBased);
    P_FINISH;
    *static_cast<INT*>(Result) = GetChapterFromLinear(order, bZeroBased);
}

// 821cf868
void AWarCheckpointManager::execLoadCheckpointData(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(overrideFilename);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = LoadCheckpointData(overrideFilename);
}

// 821cf768
void AWarCheckpointManager::execSaveCheckpointData(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(overrideFilename);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SaveCheckpointData(overrideFilename);
}

// 821fb3f8: a client throws away the pawns that the server let go of
void AWarPC::ClientProcessCheckpointLevels(const FString& checkpointPackageName, const FString& persistentLevelName, const FString& checkpointPathname)
{
    if (WorldInfo->NetMode == NM_Client)
        for (FActorIterator it; it; ++it)
            if ((*it)->bTearOff && !(*it)->bDeleteMe && Cast<AWarPawn>(*it))
                GWorld->DestroyActor(*it);
    CheckpointDevice.Register();
    CheckpointDevice.LevelsManager = WCM;
    CheckpointDevice.PackageName = checkpointPackageName;
    CheckpointDevice.PersistentName = persistentLevelName;
    CheckpointDevice.PathName = checkpointPathname;
    CheckpointDevice.bProcessLevels = 1;
}

// 821b50b8: two checkpoints of a level do not have the same name
void AWarCheckpoint::PostEditChange(UProperty* property)
{
    if (property && property->GetFName() == FName(TEXT("CheckpointName"))) {
        const ULevel* const level = GWorld->CurrentLevel;
        for (INT i = 0; i < level->Actors.Num(); i++) {
            const AWarCheckpoint* const other = Cast<AWarCheckpoint>(level->Actors(i));
            if (other && other != this && CheckpointName == other->CheckpointName)
                CheckpointName = TEXT("");
        }
        MapName = level ? level->GetOutermost()->GetName() : FString(TEXT("None"));
    }
    AActor::PostEditChange(property);
}

// 821b52d0
FString USeqVar_WarCheckpoint::GetValueStr()
{
    if (!Checkpoint)
        return TEXT("No Checkpoint!");
    return Printf(TEXT("%s%s"), bToggleSequence ? TEXT("[TOGGLE]") : TEXT(""), *Checkpoint->GetName());
}

// 821b53a8
UBOOL USeqVar_WarCheckpoint::SupportsProperty(UProperty* property) { return property->IsA(UObjectProperty::StaticClass()); }

// 821fb228: a pause time of 0 stands for the one of the ini file
void AWarPC::ShowLoadingMovie(UBOOL bShowMovie, UBOOL bPauseAfterHide, FLOAT pauseDuration)
{
    if (bShowMovie) {
        if (!GFullScreenMovie->GameThreadIsMoviePlaying(TEXT("Startup.sfd")))
            GFullScreenMovie->GameThreadPlayMovie(MOVIE_StreamedLoop, TEXT("Startup.sfd"), 0);
        return;
    }
    if (GFullScreenMovie->GameThreadIsMoviePlaying(TEXT("Startup.sfd")) != 1)
        return;
    if (!bPauseAfterHide) {
        GFullScreenMovie->GameThreadStopMovie(0.f);
        return;
    }
    if (pauseDuration <= 0.f)
        GConfig->GetFloat(TEXT("StreamByURL"), TEXT("PostLoadPause"), pauseDuration, GEngineIni);
    if (GEngine && GEngine->GamePlayers(0) && GEngine->GamePlayers(0)->Actor) {
        BITFIELD bDesiredPauseState = 1;
        SendEvent(GEngine->GamePlayers(0)->Actor, TEXT("ConditionalPause"), &bDesiredPauseState);
    }
    new FDelayedPauseUnpause(pauseDuration, pauseDuration + 0.1f, 0.1f);
}

// 82208270: not before the level has been drawn after the last load
UBOOL USeqAct_ChapterComplete::CanFire() { return GCheckpointWarmupEnd < appSeconds(); }

// 82207cc8: the first call puts the movie up and asks for the levels, the second one is done
UBOOL USeqAct_StreamByURL::UpdateOp(FLOAT)
{
    constexpr INT LastStage = 100;
    if (!Cast<UGameEngine>(GEngine)) {
        Stage = LastStage;
    } else {
        if (Stage == 0) {
            if (GFullScreenMovie->GameThreadIsMovieFinished(TEXT("")))
                GFullScreenMovie->GameThreadPlayMovie(MOVIE_StreamedLoop, TEXT("Startup.sfd"), 0);
            for (INT i = 0; i < GEngine->GamePlayers.Num(); i++)
                if (GEngine->GamePlayers(i) && GEngine->GamePlayers(i)->Actor)
                    GEngine->GamePlayers(i)->Actor->ForceFeedbackManager->bIsPaused = 1;
            CheckpointDevice.Register();
            CheckpointDevice.bStartGame = 1;
            Stage = LastStage - 2;
        }
        Stage++;
    }
    if (Stage < LastStage)
        return 0;
    if (OutputLinks.Num() != 0 && !OutputLinks(0).bDisabled)
        OutputLinks(0).bHasImpulse = 1;
    Stage = 0;
    if (GEngine && GEngine->GamePlayers(0) && GEngine->GamePlayers(0)->Actor)
        SetWarmupPause(GEngine->GamePlayers(0)->Actor, 1);
    return 1;
}

// 82207e98: the saved game of a chapter becomes the current one
void UUIAction_SaveCheckpoint::Activated()
{
    UUIAction::Activated();
    const FString prefix(TEXT("LoadChapter="));
    INT chapter = -1;
    if (Parameters.Len() > prefix.Len() && Parameters.Left(prefix.Len()) == prefix)
        chapter = appAtoi(*Parameters.Mid(prefix.Len()));
    if (chapter != -1) {
        AWarCheckpointManager* manager = nullptr;
        for (AController* c = GWorld->GetWorldInfo()->ControllerList; c && !manager; c = c->NextController)
            if (const AWarPC* const player = Cast<AWarPC>(c))
                manager = player->WCM;
        manager->LoadCheckpointData(Printf(TEXT("chapter%d.sav"), chapter));
        manager->SaveCheckpointData(FString());
        LastCheckpointData = manager->CheckpointData;
    }
    if (!OutputLinks(0).bDisabled)
        OutputLinks(0).bHasImpulse = 1;
}

IMPLEMENT_CLASS(UCheckpointEditCommandlet)

// 821bae30, with 821bac68, 821bad10 and 821bada0: changes what a saved checkpoint holds.
// M stands for the first player, D for the second, S for spare ammunition and U for used
INT UCheckpointEditCommandlet::Main(const FString& params)
{
    if (ParseParam(*params, TEXT("help")))
        return 0;
    UWorld::CreateNew();
    AWarCheckpointManager* const manager =
        static_cast<AWarCheckpointManager*>(GWorld->SpawnActor(AWarCheckpointManager::StaticClass(), FName(), FVector{0.f, 0.f, 0.f}, FRotator{0, 0, 0}));
    FString file;
    Parse(*params, TEXT("FILE="), file);
    manager->LoadCheckpointData(file);
    FCheckpointHeader header;
    ReadHeader(manager->CheckpointData, header);

    UBOOL bIsChanged = 0;
    if (header.Version != manager->CheckpointVersion) {
        header.Version = manager->CheckpointVersion;
        bIsChanged = 1;
    }
    INT chapterPoint = -1;
    if (Parse(*params, TEXT("CHAPTERPOINT="), chapterPoint) && header.ChapterPoint != chapterPoint) {
        header.ChapterPoint = chapterPoint;
        bIsChanged = 1;
    }
    for (INT player = 0; player < NumPlayers; player++) {
        const TCHAR* const letter = player ? TEXT("D") : TEXT("M");
        for (INT i = 0; i < NumWeapons; i++) {
            const auto key = [&](const TCHAR* name) { return Printf(TEXT("%s%s%i="), letter, name, i); };
            bIsChanged |= Parse(*params, *key(TEXT("WEAPON")), header.WeaponName[player][i]);
            bIsChanged |= Parse(*params, *key(TEXT("AMMOS")), header.AmmoSpare[player][i]);
            bIsChanged |= Parse(*params, *key(TEXT("AMMOU")), header.AmmoUsed[player][i]);
        }
    }
    if (bIsChanged) {
        FMemoryWriter writer(manager->CheckpointData);
        writer.ArForceByteSwapping = SwapConsoleFiles;
        writer << header;
        manager->SaveCheckpointData(file);
    }
    return 0;
}
void UCheckpointEditCommandlet::InitializeIntrinsicPropertyValues() // 821bc0b0
{
    IsServer = 1;
    IsClient = 1;
    IsEditor = 1;
    LogToConsole = 0;
    ShowErrorCount = 1;
}
