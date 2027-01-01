// the engine of the game: start and end, the way from one map to the next, the frame and the console commands.
#include "PortStages.h"
#include "PortCensus.h"
#include "EngineXdk.h"
#include "UnMemStack.h"
#include <algorithm>
#include "Crt.h"
#include "EngineEnums.h"
#include "EngineNames.h"
#include "UnCanvas.h"
#include "UnClass.h"
#include "UnClient.h"
#include "UnConfig.h"
#include "UnInit.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnParse.h"
#include "UnPaths.h"
#include "UnProp.h"
#include "UnRenderingThread.h"
#include "UnScript.h"
#include "UnSystem.h"
#include "UnViewport.h"
#include "UnViewportClient.h"
#include "UnWorld.h"
#include "UnStatChart.h"


FLOAT GetEngineMaxTickRate(UEngine* engine);                         // 824280e8
void NotifyStreamingOfLevelChange();                                 // slot 0x0c of 82be81e4
void TickTextureStreaming(FLOAT deltaTime);                          // slot 0x04 of 82be81e4
void CaptureViewportMouse(void* viewport, UBOOL bCapture);           // slot 0x10 of the viewport
void AllowCloseNotify(APlayerController* player);                    // the flag of the game's controller

extern UBOOL GViewportNeedsRedraw; // 82bfa0d4
extern UBOOL GUseBackupLoadingMovie; // 82bed088
void ClearURLDefaults();
extern FString DefaultLocalMap;    // 82c0cad8

UBOOL GIsBenchmarking = 0;                 // 82bf5268
UBOOL GIsRenderingSuspended = 0;           // 82bfa388
static UBOOL GUseThreadedRendering = 0;    // 82bfa384
static FLOAT DistributionResampleError = 20.f; // 82bb6bc4
static INT DistributionResampleCount = 100;    // 82bb6bc0

namespace {

constexpr DWORD CALLBACK_PreLoadMap = 0x2d;
constexpr DWORD CALLBACK_PostLoadMap = 0x2e;
constexpr DWORD CALLBACK_LevelRemoved = 0x2c;
constexpr FLOAT ErrorSeconds = 6.f;
constexpr FLOAT ConnectionErrorSeconds = 4.f;
constexpr INT EngineVersionNumber = 2451;
constexpr INT ChangelistNumber = 0x240c9;

void CallEvent(UObject* object, const TCHAR* name, void* parms = nullptr)
{
    object->ProcessEvent(object->FindFunctionChecked(FName(name)), parms);
}

UBOOL IsEmpty(const FString& text) { return !appStricmp(*text, TEXT("")); }

APlayerController* FirstPlayer(const UEngine* engine)
{
    return engine->GamePlayers.Num() && engine->GamePlayers(0) ? engine->GamePlayers(0)->Actor : nullptr;
}

UBOOL IsConnectionLossHandled(const UEngine* engine)
{
    APlayerController* const player = FirstPlayer(engine);
    return player && player->eventNotifyConnectionLost();
}

// ends the download and the connection of a driver
void CloseServerConnection(UNetDriver* driver)
{
    if (!driver || !driver->ServerConnection || !driver->ServerConnection->Channels[0])
        return;
    driver->ServerConnection->Channels[0]->Close();
    driver->ServerConnection->FlushNet();
}

UBOOL FindMap(const TCHAR* name)
{
    FString file;
    return GPackageFileCache->FindPackageFile(name, nullptr, file, nullptr);
}

UPackage* FindLoadedPackage(const FString& name)
{
    UObject* outer = nullptr;
    FString rest(name);
    UObject::ResolveName(outer, rest, 1, 0);
    return static_cast<UPackage*>(UObject::StaticFindObject(UPackage::StaticClass(), outer, *rest));
}

void LoadIfThere(const FString& name, DWORD loadFlags)
{
    if (FindMap(*name))
        UObject::LoadPackage(nullptr, *name, loadFlags);
}

struct FSuspendRenderingCommand : FRenderCommand {
    DWORD Execute() override
    {
        GIsRenderingSuspended = 1;
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("SuspendRendering1"); }
};
struct FResumeRenderingCommand : FRenderCommand {
    DWORD Execute() override
    {
        GIsRenderingSuspended = 0;
        AcquireThreadOwnership();
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("ResumeRendering1"); }
};

// the picture stands still from the first call to the second one
void SetRenderingSuspended(UBOOL bSuspended)
{
    if (!GIsThreadedRendering) {
        GIsRenderingSuspended = bSuspended;
        if (!bSuspended)
            AcquireThreadOwnership();
    } else if (bSuspended) {
        EnqueueRenderCommand<FSuspendRenderingCommand>();
    } else {
        EnqueueRenderCommand<FResumeRenderingCommand>();
    }
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
}

void CollectAndFlush()
{
    UObject::CollectGarbage(RF_Native, 1);
    FlushRenderingCommands();
}

// a switch of the console: a word sets it, nothing turns it over
void ParseSwitch(const TCHAR* cmd, UBOOL value, UBOOL& result)
{
    const FString word = ParseToken(&cmd, 0);
    result = value;
    if (!word.Len())
        result = !value;
    else if (!appStricmp(*word, TEXT("1")) || !appStricmp(*word, TEXT("true")))
        result = 1;
    else if (!appStricmp(*word, TEXT("0")) || !appStricmp(*word, TEXT("false")))
        result = 0;
}

} // namespace

// 8237abd0
void UGameViewportClient::SetViewportFrame(void* frame)
{
    ViewportFrame = frame;
    Viewport = frame ? static_cast<FViewportFrame*>(frame)->GetViewport() : nullptr;
    if (UIController)
        UIController->SceneClient->SetRenderViewport(static_cast<FViewport*>(Viewport));
}

// 82286d90
void UEngine::FinishDestroy()
{
    if (!HasAnyFlags(RF_ClassDefaultObject)) {
        Client = nullptr;
        GEngine = nullptr;
        ClearURLDefaults();
        FMemStack::Tick();
        delete GStatChart;
        GStatChart = nullptr;
    }
    Super::FinishDestroy();
}

// 82286f00: ends the players whose window is closed
void UEngine::CleanupGameViewport()
{
    for (INT i = 0; i < GamePlayers.Num(); i++)
        if (GamePlayers(i) && GamePlayers(i)->ViewportClient && !GamePlayers(i)->ViewportClient->Viewport)
            GamePlayers(i)->ViewportClient = nullptr;
    if (GameViewport && !GameViewport->Viewport) {
        CallEvent(GameViewport, TEXT("GameSessionEnded"));
        GameViewport = nullptr;
    }
}

// 82287040
UBOOL UEngine::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    if ((GSys && GSys->Exec(cmd, ar)) || UObject::StaticExec(cmd, ar) || (Client && Client->Exec(cmd, ar))
        || (GStatChart && GStatChart->Exec(cmd, ar)))
        return 1;

    // there is no window for the log here
    if (ParseCommand(&cmd, TEXT("SHOWLOG")))
        return 1;
    if (ParseCommand(&cmd, TEXT("GAMEVER")) || ParseCommand(&cmd, TEXT("GAMEVERSION"))) {
        ar.Logf(TEXT("GEngineVersion:  %d  GBuiltFromChangeList:  %d"), EngineVersionNumber, ChangelistNumber);
    } else if (ParseCommand(&cmd, TEXT("CRACKURL"))) {
        const FURL url = ParseURL(nullptr, cmd, TRAVEL_Absolute);
        if (!url.Valid) {
            ar.Logf(TEXT("BAD URL"));
            return 1;
        }
        ar.Logf(TEXT("     Protocol: %s"), *url.Protocol);
        ar.Logf(TEXT("         Host: %s"), *url.Host);
        ar.Logf(TEXT("         Port: %i"), url.Port);
        ar.Logf(TEXT("          Map: %s"), *url.Map);
        ar.Logf(TEXT("   NumOptions: %i"), url.Op.Num());
        for (INT i = 0; i < url.Op.Num(); i++)
            ar.Logf(TEXT("     Option %i: %s"), i, *url.Op(i));
        ar.Logf(TEXT("       Portal: %s"), *url.Portal);
        ar.Logf(TEXT("       String: '%s'"), *URLToString(url));
    } else if (ParseCommand(&cmd, TEXT("DEFER"))) {
        DeferredCommands.AddItem(FString(cmd));
    } else if (ParseCommand(&cmd, TEXT("ToggleRenderingThread"))) {
        if (GIsThreadedRendering) {
            StopRenderingThread();
            GUseThreadedRendering = 0;
        } else {
            GUseThreadedRendering = 1;
            StartRenderingThread();
        }
    } else if (ParseCommand(&cmd, TEXT("RecompileShaders"))) {
        for (FObjectIterator it(UMaterial::StaticClass()); it; ++it) {
            it->PreEditChange(nullptr);
            it->PostEditChange(nullptr);
        }
    } else if (ParseCommand(&cmd, TEXT("RecompileGlobalShaders")) || ParseCommand(&cmd, TEXT("DUMPSHADERSTATS"))) {
        // only the pc does something here
    } else if (ParseCommand(&cmd, TEXT("rebuilddistro"))) {
        for (FObjectIterator it(UDistributionFloat::StaticClass()); it; ++it)
            static_cast<UDistributionFloat*>(*it)->bIsDirty = 1;
        for (FObjectIterator it(UDistributionVector::StaticClass()); it; ++it)
            static_cast<UDistributionVector*>(*it)->bIsDirty = 1;
        const FLOAT error = static_cast<FLOAT>(CrtWtof(*ParseToken(&cmd, 0)));
        if (error != 0.f)
            DistributionResampleError = error;
        FString count;
        if (ParseToken(&cmd, count, 0) && appAtoi(*count))
            DistributionResampleCount = appAtoi(*count);
    } else if (ParseCommand(&cmd, TEXT("TOGGLEVSM"))) {
        UBOOL value;
        ParseSwitch(cmd, bEnableVSMShadows, value);
        bEnableVSMShadows = value;
    } else if (ParseCommand(&cmd, TEXT("TOGGLEBPCF"))) {
        UBOOL value;
        ParseSwitch(cmd, bEnableBranchingPCFShadows, value);
        bEnableBranchingPCFShadows = value;
    } else if (ParseCommand(&cmd, TEXT("BPCFQUALITY"))) {
        const FString word = ParseToken(&cmd, 0);
        if (word.Len() <= 0)
            ar.Logf(TEXT("Format is 'BPCFQUALTIY [0-3]'"));
        for (INT quality = 0; quality < 4; quality++)
            if (!appStricmp(*word, *Printf(TEXT("%i"), quality)))
                BranchingPCFQuality = quality;
    } else if (ParseCommand(&cmd, TEXT("BPCFRADIUS"))) {
        FLOAT value = 0.f;
        if (Parse(cmd, TEXT("f"), value))
            BranchingPCFRadius = value;
        else
            ar.Logf(TEXT("Format is 'bpcfradius f[float]'"));
    } else if (ParseCommand(&cmd, TEXT("DEPTHBIAS"))) {
        FLOAT value = 0.f;
        if (Parse(cmd, TEXT("f"), value))
            DepthBias = value;
        else
            ar.Logf(TEXT("Format is 'depthbias f[float]'"));
    } else {
        return 0;
    }
    return 1;
}

// 82422048
void UGameEngine::Init()
{
    Super::Init();
    if (GIsClient) {
        UClass* const clientClass = StaticLoadClass(UClient::StaticClass(), nullptr, TEXT("engine-ini:Engine.Engine.Client"));
        Client = static_cast<UClient*>(StaticConstructObject(clientClass, GObjTransientPkg));
        Client->Init(this);
    }
    InitOnlineSubsystem();

    FURL defaults = DefaultURL();
    LoadURLConfig(defaults, TEXT("DefaultPlayer"), GGameIni);
    if (Client) {
        GameViewport = static_cast<UGameViewportClient*>(StaticConstructObject(GameViewportClientClass, this));
        struct {
            FString OutError;
            UBOOL ReturnValue = 0;
        } parms;
        CallEvent(GameViewport, TEXT("Init"), &parms);

        Parse(GCmdLine, TEXT("ResX="), Client->StartupResolutionX);
        Parse(GCmdLine, TEXT("ResY="), Client->StartupResolutionY);
        const UBOOL isFullscreen = Client->StartupFullscreen && !ParseParam(GCmdLine, TEXT("WINDOWED"));
        const FString title = Localize(TEXT("General"), TEXT("Product"), TEXT("Launch"));
        GameViewport->SetViewportFrame(
            Client->CreateViewportFrame(GameViewport, *title, Client->StartupResolutionX, Client->StartupResolutionY, isFullscreen));
    }

    // the first word of the command line is the map
    FString map;
    const TCHAR* commandLine = GCmdLine;
    const FString& localMap = DefaultLocalMap;
    if (!ParseToken(&commandLine, map, 0) || **map == TEXT('-'))
        map = localMap;
    const FURL url = ParseURL(&defaults, *map, TRAVEL_Partial);
    FString error;
    if (Browse(url, error) || !IsEmpty(error) || !appStricmp(*map, *localMap))
        return;
    if (appStricmp(*url.Map, *localMap)
        && !appMsgf(2, *Localize(TEXT("Errors"), TEXT("FailedMapload_NotFound"), TEXT("Engine")), *url.Map)) {
        GIsRequestingExit = 1;
        return;
    }
    Browse(ParseURL(&defaults, *localMap, TRAVEL_Partial), error);
}

// 82423618
void UGameEngine::PreExit()
{
    if (GPendingLevel)
        CancelPending();
    if (GWorld) {
        GWorld->FlushLevelStreaming(nullptr, 1);
        GWorld->TermWorldRBPhys();
        GWorld->CleanupWorld(1);
    }
}

// 824290b8
void UGameEngine::InitOnlineSubsystem()
{
    if (!OnlineSubsystemClass)
        return;
    OnlineSubsystem = static_cast<UOnlineSubsystem*>(StaticConstructObject(OnlineSubsystemClass, GObjTransientPkg));
    if (!OnlineSubsystem)
        return;
    UBOOL isReady = 0;
    CallEvent(OnlineSubsystem, TEXT("Init"), &isReady);
    if (!isReady)
        OnlineSubsystem = nullptr;
}

// 82421ec0: what a client answers to the number the server sends
INT UGameEngine::ChallengeResponse(INT challenge)
{
    const DWORD value = challenge;
    return (value * 0xed) ^ (value >> 16) ^ (value << 16) ^ 0x93fe92ce;
}

// 82421e50: shows the new transition at once
void UGameEngine::RedrawForTransition()
{
    if (!GameViewport)
        return;
    CallEvent(GameViewport, TEXT("LayoutPlayers"));
    if (GameViewport->Viewport)
        static_cast<FViewport*>(GameViewport->Viewport)->Draw();
}

// 82423700: two lines in the middle of the picture of the first player
void UGameEngine::SetProgress(const TCHAR* title, const TCHAR* message, FLOAT seconds)
{
    APlayerController* const player = FirstPlayer(this);
    if (!player)
        return;
    constexpr DWORD White = 0xffffffff;
    INT line = 0;
    for (const TCHAR* const text : {title, message}) {
        struct {
            INT Index;
            FString Text;
            DWORD Color;
        } parms = {line++, FString(text), White};
        CallEvent(player, TEXT("SetProgressMessage"), &parms);
    }
    CallEvent(player, TEXT("SetProgressTime"), &seconds);
}

// 82421ee0
void UGameEngine::UpdateConnectingMessage()
{
    constexpr FLOAT MessageSeconds = 60.f;
    const APlayerController* const player = FirstPlayer(this);
    if (!GPendingLevel || !player || player->ProgressTimeOut >= GWorld->GetWorldInfo()->TimeSeconds)
        return;
    const FString title = Localize(TEXT("Progress"), TEXT("ConnectingText"), TEXT("Engine"));
    const FString message
        = Printf(*Localize(TEXT("Progress"), TEXT("ConnectingURL"), TEXT("Engine")), *GPendingLevel->URL.Host, *GPendingLevel->URL.Map);
    SetProgress(*title, *message, MessageSeconds);
}

// 82424bb8
void UGameEngine::CancelPending()
{
    if (!GPendingLevel)
        return;
    CloseServerConnection(GPendingLevel->NetDriver);
    GPendingLevel = nullptr;
}

// 82429168: "Package.Class Property=Value ..." for every actor of the list
void UGameEngine::SpawnServerActors()
{
    constexpr INT MaxWord = 240;
    for (INT i = 0; i < ServerActors.Num(); i++) {
        TCHAR word[MaxWord];
        const TCHAR* text = *ServerActors(i);
        if (!ParseToken(&text, word, MaxWord, 1))
            continue;
        AActor* const actor
            = GWorld->SpawnActor(StaticLoadClass(AActor::StaticClass(), nullptr, word), NAME_None, FVector{}, FRotator{});
        if (!actor)
            continue;
        while (ParseToken(&text, word, MaxWord, 1)) {
            TCHAR* value = word;
            while (*value && *value != TEXT('='))
                value++;
            if (!*value)
                continue;
            *value++ = 0;
            for (FPropertyIterator it(actor->Class); it; ++it)
                if (!appStricmp(*it->GetName(), word) && (it->PropertyFlags & CPF_Config))
                    it->ImportText(value, reinterpret_cast<BYTE*>(actor) + it->Offset, 0, actor);
        }
    }
}

// 82429990: lets go of the packages that were loaded along with a map
void UGameEngine::CleanupPackagesOfMap(FName mapName)
{
    for (INT i = 0; i < PerMapPackagesToLoad.Num(); i++) {
        if (PerMapPackagesToLoad(i).MapName != mapName)
            continue;
        TArray<UObject*>& objects = PerMapPackagesToLoad(i).LoadedObjects;
        for (INT o = 0; o < objects.Num(); o++)
            objects(o)->ObjectFlags &= ~RF_RootSet;
        objects.Empty();
    }
}

// 824295c0: the packages the settings name for a map stay with all that is in them
void UGameEngine::LoadPackagesOfMap(FName mapName)
{
    for (INT i = 0; i < PerMapPackagesToLoad.Num(); i++) {
        FPerMapPackagesInfo& info = PerMapPackagesToLoad(i);
        if (info.MapName != mapName)
            continue;
        for (INT p = 0; p < info.PackagesToLoad.Num(); p++) {
            FString file;
            if (!GPackageFileCache->FindPackageFile(*info.PackagesToLoad(p).ToString(), nullptr, file, nullptr))
                continue;
            UObject* const package = LoadPackage(nullptr, *file, 0);
            package->ObjectFlags |= RF_RootSet;
            for (FObjectIterator it; it; ++it) {
                for (const UObject* outer = it->Outer; outer; outer = outer->Outer) {
                    if (outer != package)
                        continue;
                    it->ObjectFlags |= RF_RootSet;
                    info.LoadedObjects.AddItem(*it);
                    break;
                }
            }
        }
    }
}

// 82425318
void UGameEngine::ReserveSoundReferencers()
{
    if (ObjectReferencers.Num() < 2)
        ObjectReferencers.AddZeroed(2);
}

namespace {

constexpr INT SoundsForAll = 0;
constexpr INT SoundsOfLanguage = 1;

void KeepReferencer(UObject* package, void* argument, INT index, const FString& name)
{
    UGameEngine* const engine = static_cast<UGameEngine*>(argument);
    engine->ReserveSoundReferencers();
    engine->ObjectReferencers(index) = package
        ? static_cast<UObjectReferencer*>(UObject::StaticFindObject(UObjectReferencer::StaticClass(), package, *name))
        : nullptr;
}

// 82425388
void LocalizedSoundsLoaded(UObject* package, void* argument)
{
    KeepReferencer(package, argument, SoundsOfLanguage, FString(TEXT("MPSoundsObjRef")) + TEXT("_") + GLanguage);
}

// 82425450
void SoundsLoaded(UObject* package, void* argument) { KeepReferencer(package, argument, SoundsForAll, FString(TEXT("MPSoundsObjRef"))); }

void DropSounds(UGameEngine* engine)
{
    if (engine->ObjectReferencers.Num() > 0) {
        engine->ObjectReferencers(SoundsForAll) = nullptr;
        engine->ObjectReferencers(SoundsOfLanguage) = nullptr;
    }
}

} // namespace

// 824254e0: the sounds all multiplayer maps share
void UGameEngine::LoadMultiplayerSounds()
{
    DropSounds(this);
    FString file;
    if (GPackageFileCache->FindPackageFile(*(FString(TEXT("MPSounds")) + TEXT("_LOC") + TEXT("_") + GLanguage), nullptr, file, nullptr))
        LoadPackageAsync(file, LocalizedSoundsLoaded, this);
    if (GPackageFileCache->FindPackageFile(TEXT("MPSounds"), nullptr, file, nullptr))
        LoadPackageAsync(file, SoundsLoaded, this);
}

// 82424c50: goes to an address: a map here, a server, or one of the short words
UBOOL UGameEngine::Browse(FURL url, FString& error)
{
    error = TEXT("");
    const auto fail = [&](const TCHAR* key, const FString& text) {
        error = Printf(*Localize(TEXT("Errors"), key, TEXT("Engine")), *text);
        return 0;
    };

    // a file that only says where to go
    const FString extension(TEXT(".unreal"));
    if (url.Map.Len() >= extension.Len() && !appStricmp(*url.Map.Right(extension.Len()), *extension)) {
        FString link;
        if (!GConfig->GetString(TEXT("Link"), TEXT("Server"), link, *url.Map))
            return fail(TEXT("InvalidLink"), url.Map);
        url = ParseURL(nullptr, *link, TRAVEL_Absolute);
    }
    if (!url.Valid)
        return fail(TEXT("InvalidUrl"), URLToString(url));

    if (HasURLOption(url, TEXT("failed")) || HasURLOption(url, TEXT("closed"))) {
        if (GWorld)
            ResetLoaders(GWorld->Outer);
        LoadMap(ParseURL(&url, *DefaultLocalMap, TRAVEL_Partial), nullptr, error);
        CollectGarbage(RF_Native, 1);
        if (HasURLOption(url, TEXT("failed")) && !GPendingLevel)
            ShowUnableToConnect();
        RemoveURLOption(LastURL, TEXT("failed"));
        RemoveURLOption(LastURL, TEXT("closed"));
        return 1;
    }
    if (HasURLOption(url, TEXT("restart"))) {
        url = LastURL;
    } else if (const TCHAR* const save = GetURLOption(url, TEXT("load="), nullptr)) {
        const FString text = Printf(TEXT("%s\\Save%i.usa?load"), *GSys->SavePath, appAtoi(save));
        FString ignored;
        if (!LoadMap(ParseURL(&LastURL, *text, TRAVEL_Partial), nullptr, ignored))
            return 0;
        LastURL = GWorld->URL;
        return 1;
    }

    if (IsLocalInternalURL(url))
        return LoadMap(url, nullptr, error);
    const UBOOL isGameAddress = url.Protocol == DefaultURL().Protocol;
    if (isGameAddress && GIsClient) {
        CancelPending();
        UNetPendingLevel* const pending
            = static_cast<UNetPendingLevel*>(StaticConstructObject(UNetPendingLevel::StaticClass(), GObjTransientPkg));
        pending->Connect(url);
        GPendingLevel = pending;
        if (!pending->NetDriver) {
            SetProgress(TEXT("Networking Failed"), *pending->Error, ErrorSeconds);
            GPendingLevel = nullptr;
        }
    } else if (isGameAddress) {
        error = Localize(TEXT("Errors"), TEXT("ServerOpen"), TEXT("Engine"));
    }
    // other addresses are for a browser, there is none here
    return 0;
}

namespace {

// the packages of the server, in its order and with its versions
UBOOL MatchServerPackages(UNetConnection* connection, FString& error)
{
    UPackageMap* const map = connection->PackageMap;
    for (INT i = 0; i < map->List.Num(); i++) {
        FPackageInfo& info = map->List(i);
        UPackage* package = static_cast<UPackage*>(info.Parent);
        if (!package) {
            const FString name = info.PackageName.ToString();
            package = FindLoadedPackage(name);
            if (!package && info.FileSize > 0) {
                LoadIfThere(name + TEXT("_LOC"), 0);
                package = static_cast<UPackage*>(UObject::LoadPackage(nullptr, *name, 0));
            }
            // it can be inside of another one here
            if (!package && info.ForcedExportBasePackageName != NAME_None) {
                const FString base = info.ForcedExportBasePackageName.ToString();
                if (FindMap(*base)) {
                    LoadIfThere(base + TEXT("_LOC"), 0);
                    UObject::LoadPackage(nullptr, *base, 0);
                    package = FindLoadedPackage(name);
                }
            }
            if (!package) {
                error = Printf(TEXT("Required package '%s' not found"), *name);
                return 0;
            }
        }
        if (!(info.Guid == package->Guid)) {
            error = Printf(TEXT("Package '%s' version mismatch"), *package->GetName());
            return 0;
        }
        info.Parent = package;
        info.LocalGeneration = package->GenerationNetObjectCount.Num();
        const FString guid = Printf(TEXT("%08X%08X%08X%08X"), info.Guid.A, info.Guid.B, info.Guid.C, info.Guid.D);
        connection->FOutputDevice::Logf(TEXT("HAVE GUID=%s GEN=%i"), *guid, info.LocalGeneration);
    }
    map->Compute();
    return 1;
}

void TearDownWorld(UGameEngine* engine, const FURL& url)
{
    if (!HasURLOption(url, TEXT("quiet"))) {
        engine->TransitionType = TT_Loading;
        engine->TransitionDescription = url.Map;
        engine->RedrawForTransition();
        engine->TransitionType = TT_None;
    }
    GWorld->NetDriver = nullptr;
    GWorld->FlushLevelStreaming(nullptr, 1);
    GWorld->TermWorldRBPhys();
    GWorld->CleanupWorld(1);
    GCallbackEvent->Send(CALLBACK_LevelRemoved, static_cast<UObject*>(nullptr));
    for (INT i = 0; i < engine->GamePlayers.Num(); i++) {
        ULocalPlayer* const player = engine->GamePlayers(i);
        if (!player)
            continue;
        if (player->Actor) {
            if (player->Actor->Pawn)
                GWorld->DestroyActor(player->Actor->Pawn, 1);
            GWorld->DestroyActor(player->Actor, 1);
            player->Actor = nullptr;
        }
        player->CurrentPPInfo.LastVolumeUsed = nullptr;
        player->bSentSplitJoin = 0;
    }
    GWorld->ObjectFlags &= ~RF_RootSet;
    GWorld = nullptr;
}

} // namespace

// 82425780
UBOOL UGameEngine::LoadMap(const FURL& url, UPendingLevel* pending, FString& error)
{
    GUseBackupLoadingMovie = 0;
    GCallbackEvent->Send(CALLBACK_PreLoadMap);
    if (GWorld && GWorld->PersistentLevel)
        CleanupPackagesOfMap(GWorld->PersistentLevel->GetOutermost()->GetFName());
    CancelPendingMapChange();
    CancelSeamlessTravel();
    error = TEXT("");
    if (GWorld)
        TearDownWorld(this, url);
    if (GEngine->Client && GEngine->Client->GetAudioDevice())
        GEngine->Client->GetAudioDevice()->StopAllSounds(0);
    CollectAndFlush();

    UBOOL areSoundsShared = 0;
    GConfig->GetBool(TEXT("Engine.Engine"), TEXT("bCookSeparateSharedMPResources"), areSoundsShared, GEngineIni);
    if (areSoundsShared) {
        if (appStrnicmp(*url.Map, TEXT("MP_"), 3))
            DropSounds(this);
        else
            LoadMultiplayerSounds();
    }

    STAGE_SCOPE("game: map loaded");
    Xdk::BeginLevelLoad(*url.Map);
    constexpr DWORD LOAD_NoWarn = 2;
    LoadIfThere(url.Map + TEXT("_LOC"), LOAD_NoWarn);
    UObject* const package = LoadPackage(nullptr, *url.Map, 0);
    if (!package) {
        error = Printf(TEXT("Failed to load package '%s'"), *url.Map);
        return 0;
    }
    GWorld = static_cast<UWorld*>(StaticFindObject(UWorld::StaticClass(), package, TEXT("TheWorld")));
    GWorld->ObjectFlags |= RF_RootSet;
    GWorld->Init();
    if (pending) {
        if (!MatchServerPackages(pending->GetDriver()->ServerConnection, error))
            return 0;
        GWorld->NetDriver = pending->NetDriver;
        if (GWorld->NetDriver)
            GWorld->NetDriver->Notify = GWorld;
        GNetObjectNotify = GWorld->NetDriver;
        GWorld->GetWorldInfo()->NetMode = NM_Client;
    }
    GViewportNeedsRedraw = 1;
    GWorld->SetGameInfo(url);
    if (!Client || HasURLOption(url, TEXT("Listen"))) {
        GPendingLevel = nullptr;
        FString ignored;
        GWorld->Listen(url, ignored);
    }
    GWorld->BeginPlay(url);
    LastURL = url;
    for (INT i = 0; i < GamePlayers.Num(); i++) {
        FString ignored;
        if (GamePlayers(i))
            GamePlayers(i)->SpawnPlayActor(URLToString(url, 1), ignored);
    }
    if (GIsClient)
        for (const TCHAR* const item :
            {TEXT("Name"), TEXT("Team"), TEXT("Class"), TEXT("Skin"), TEXT("Face"), TEXT("Voice"), TEXT("OverrideClass")})
            SaveURLConfig(url, TEXT("DefaultPlayer"), item, GGameIni);
    NotifyStreamingOfLevelChange();
    GCallbackEvent->Send(CALLBACK_PostLoadMap);
    LoadPackagesOfMap(GWorld->PersistentLevel->GetOutermost()->GetFName());
    Xdk::EndLevelLoad();
    return 1;
}

namespace {

// loads all wanted levels behind a picture that stands still
void BlockOnLevels(UGameEngine* engine)
{
    if (engine->Client)
        engine->Client->ForceClearForceFeedback();
    SetRenderingSuspended(1);
    UObject::FlushAsyncLoading();
    SetRenderingSuspended(0);
    CollectAndFlush();
    SetRenderingSuspended(1);
    GWorld->FlushLevelStreaming(nullptr, 0);
    SetRenderingSuspended(0);
    CollectAndFlush();
}

void TellClientsToBlock()
{
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController) {
        APlayerController* const player = controller->GetAPlayerController();
        UNetConnection* const connection = player ? Cast<UNetConnection>(player->Player) : nullptr;
        if (!connection || connection->GetUChildConnection())
            continue;
        CallEvent(player, TEXT("ClientSetBlockOnAsyncLoading"));
        connection->FlushNet();
    }
}

// whether a frame of that length is slower than the rate, which has to be between 1 and 100
UBOOL IsSlowerThan(FLOAT deltaTime, FLOAT rate) { return deltaTime > 1.f / (rate < 1.f ? 1.f : rate < 100.f ? rate : 100.f) && !GIsBenchmarking; }

void ShowPendingFailure(UGameEngine* engine, const FString& error)
{
    // without a player the load took the old level down: back to the default map with a player for the message.
    if (!engine->GamePlayers(0)->Actor) {
        if (GWorld)
            engine->GamePlayers(0)->Actor = static_cast<APlayerController*>(
                GWorld->SpawnActor(APlayerController::StaticClass(), NAME_None, FVector{}, FRotator{}));
        FString ignored;
        engine->Browse(ParseURL(&engine->LastURL, TEXT("?failed"), TRAVEL_Relative), ignored);
        if (engine->GamePlayers(0)->Actor)
            ShowUnableToConnect();
    }
    engine->SetProgress(*Localize(TEXT("Errors"), TEXT("ConnectionFailed"), TEXT("Engine")), *error, ConnectionErrorSeconds);
}

void TickPendingLevel(UGameEngine* engine, FLOAT deltaTime)
{
    engine->GPendingLevel->Tick(deltaTime);
    UPendingLevel* const pending = engine->GPendingLevel;
    if (!IsEmpty(pending->Error)) {
        engine->GPendingLevel = nullptr;
        if (APlayerController* const player = FirstPlayer(GEngine))
            AllowCloseNotify(player);
        if (!IsConnectionLossHandled(engine)) {
            engine->SetClientTravel(TEXT("?failed"), TRAVEL_Absolute);
            ShowUnableToConnect();
        }
        return;
    }
    if (!pending->bSuccessfullyConnected || pending->FilesNeeded || pending->bSentJoinRequest)
        return;
    FString error;
    engine->LoadMap(pending->URL, pending, error);
    if (IsEmpty(error)) {
        // the old picture stays until the server has made the player
        engine->TransitionType = TT_Connecting;
        engine->RedrawForTransition();
        engine->GPendingLevel->SendJoin();
        engine->GPendingLevel->NetDriver = nullptr;
    } else {
        ShowPendingFailure(engine, error);
    }
    engine->GPendingLevel = nullptr;
}

void UpdateTransition(UGameEngine* engine)
{
    if (engine->TransitionType == TT_Connecting) {
        engine->TransitionType = TT_None;
        for (INT i = 0; i < engine->GamePlayers.Num(); i++)
            if (engine->GamePlayers(i) && !engine->GamePlayers(i)->Actor) {
                engine->TransitionType = TT_Connecting;
                break;
            }
    } else if (engine->TransitionType == TT_None || engine->TransitionType == TT_Paused) {
        engine->TransitionType = GWorld->GetWorldInfo()->Pauser ? TT_Paused : TT_None;
    }
}

} // namespace

// 82428238
void UGameEngine::Tick(FLOAT deltaTime)
{
    CENSUS_SCOPE("game/frame", "engine tick");
    STAGE_SCOPE("game: engine tick");
    constexpr FLOAT SecondsForLoading = 0.005f;
    constexpr FLOAT AggressiveRateDrop = 5.f;
    if (Client) {
        STAGE_SCOPE("game: input, the view and the hud drawn");
        Client->Tick(deltaTime);
    }
    CleanupGameViewport();
    if (GIsClient && !GameViewport) {
        GIsRequestingExit = 1;
        return;
    }
    if (GameViewport && GameViewport->Viewport)
        CaptureViewportMouse(GameViewport->Viewport, !GWorld->IsPaused() && !GameViewport->bDisplayingUIMouseCursor);
    // port: the console gives loading 5 ms of a frame of 33, about a seventh. at a third of its frame rate the same 5 ms are a
    // sixteenth, and a level was far from loaded where its designer has the game wait for it: the wait was a stop of many
    // seconds. loading keeps its share of the frame instead. EDAY_LOAD_SHARE: percent of the last frame (15), 0 as the disc
    static const FLOAT share = (std::getenv("EDAY_LOAD_SHARE") ? static_cast<FLOAT>(std::atof(std::getenv("EDAY_LOAD_SHARE"))) : 15.f) / 100.f;
    ProcessAsyncLoading(1, std::clamp(deltaTime * share, SecondsForLoading, 0.016f));
    if (GIsInSeamlessTravel)
        TickSeamlessTravel();
    if (Client) {
        GWorld->GetWorldInfo()->bDropDetail = IsSlowerThan(deltaTime, Client->MinDesiredFrameRate);
        GWorld->GetWorldInfo()->bAggressiveLOD = IsSlowerThan(deltaTime, Client->MinDesiredFrameRate - AggressiveRateDrop);
    }
    GWorld->Tick(2, deltaTime);

    if (GameViewport) {
        STAGE_SCOPE("game: menus ticked");
        if (GameViewport->IsProbing(NAME_Tick))
            GameViewport->ProcessEvent(GameViewport->FindFunctionChecked(NAME_Tick), &deltaTime);
        for (INT i = 0; i < GameViewport->GlobalInteractions.Num(); i++)
            GameViewport->GlobalInteractions(i)->Tick(deltaTime);
    }

    // the server goes to another map after a while, so that the clients hear of it
    AWorldInfo* const info = GWorld->GetWorldInfo();
    FString ignored;
    if (!IsEmpty(info->NextURL)) {
        info->NextSwitchCountdown -= deltaTime;
        if (info->NextSwitchCountdown <= 0.f) {
            Browse(ParseURL(&LastURL, *info->NextURL, TRAVEL_Relative), ignored);
            GWorld->GetWorldInfo()->NextURL = TEXT("");
            return;
        }
    }
    if (!IsEmpty(TravelURL)) {
        if (Client)
            Client->ForceClearForceFeedback();
        if (info->Game)
            CallEvent(info->Game, TEXT("GameEnding"));
        Browse(ParseURL(&LastURL, *TravelURL, static_cast<ETravelType>(TravelType)), ignored);
        TravelURL = TEXT("");
        return;
    }

    if (GPendingLevel)
        TickPendingLevel(this, deltaTime);
    UpdateTransition(this);
    RedrawForTransition();
    if (GWorld->GetWorldInfo()->bRequestedBlockOnAsyncLoading) {
        if (IsAsyncLoading()) {
            TellClientsToBlock();
            BlockOnLevels(this);
        }
        GWorld->GetWorldInfo()->bRequestedBlockOnAsyncLoading = 0;
    }
    if (GIsServer == 1)
        GWorld->UpdateLevelStreaming(nullptr);
    if (Client && Client->GetAudioDevice())
        Client->GetAudioDevice()->Update(!GWorld->IsPaused());
    {
        STAGE_SCOPE("game: texture streaming");
        TickTextureStreaming(deltaTime);
    }
    // zero ends the calls of a frame
    if (GScriptCallTracker) {
        GScriptCallTracker->AddItem(0);
        if (GScriptCallTracker->ExpectedBytes < GScriptCallTracker->Num() * 4)
            GScriptCallTracker->Reset();
    }
    ConditionalCommitMapChange();
}

// 82423820
UBOOL UGameEngine::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    const TCHAR* const whole = cmd;
    static UBOOL isCancelling = 0; // 82c0e930
    const auto isMissing = [&](const FURL& url) {
        if (FindMap(*url.Map))
            return 0;
        ar.Logf(TEXT("ERROR: The map '%s' does not exist."), *url.Map);
        return 1;
    };
    const auto disconnect = [&] {
        if (GWorld)
            CloseServerConnection(GWorld->NetDriver);
        if (GPendingLevel)
            CloseServerConnection(GPendingLevel->NetDriver);
    };

    if (ParseCommand(&cmd, TEXT("OPEN"))) {
        const FURL url = ParseURL(&LastURL, cmd, TRAVEL_Partial);
        if (!IsLocalInternalURL(url) || !isMissing(url))
            SetClientTravel(cmd, TRAVEL_Partial);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("STREAMMAP"))) {
        const FURL url = ParseURL(&LastURL, cmd, TRAVEL_Partial);
        if (!IsLocalInternalURL(url)) {
            ar.Logf(TEXT("ERROR: Can only perform streaming load for local URLs."));
        } else if (!isMissing(url)) {
            TArray<FName> names;
            names.AddItem(FName(*url.Map));
            PrepareMapChange(names);
            bShouldCommitPendingMapChange = 1;
            bShouldSkipLevelStartupEventOnMapCommit = 0;
            bShouldSkipLevelBeginningEventOnMapCommit = 0;
            ConditionalCommitMapChange();
        }
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("START"))) {
        const FURL url = ParseURL(&LastURL, cmd, TRAVEL_Absolute);
        if (!IsLocalInternalURL(url) || !isMissing(url))
            SetClientTravel(cmd, TRAVEL_Absolute);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("SERVERTRAVEL")) && !(GWorld->NetDriver && GWorld->NetDriver->ServerConnection)) {
        FString url(cmd);
        CallEvent(GWorld->GetWorldInfo(), TEXT("ServerTravel"), &url);
        return 1;
    }
    if (GIsServer && !GIsClient && ParseCommand(&cmd, TEXT("SAY"))) {
        struct {
            AActor* Sender = nullptr;
            FString Msg;
            FName Type;
        } parms;
        parms.Msg = cmd;
        CallEvent(GWorld->GetWorldInfo()->Game, TEXT("Broadcast"), &parms);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("DISCONNECT"))) {
        RemoveURLOption(LastURL, TEXT("Listen"));
        RemoveURLOption(LastURL, TEXT("LAN"));
        disconnect();
        SetClientTravel(TEXT("?closed"), TRAVEL_Absolute);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("RECONNECT"))) {
        SetClientTravel(*URLToString(LastURL), TRAVEL_Absolute);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("EXIT")) || ParseCommand(&cmd, TEXT("QUIT"))) {
        if (GWorld && GWorld->GetWorldInfo() && GWorld->GetWorldInfo()->Game)
            CallEvent(GWorld->GetWorldInfo()->Game, TEXT("GameEnding"));
        disconnect();
        ar.Log(TEXT("Closing by request"));
        GIsRequestingExit = 1;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("GETMAXTICKRATE"))) {
        ar.Logf(TEXT("%f"), static_cast<DOUBLE>(GetEngineMaxTickRate(this)));
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("CANCEL"))) {
        if (isCancelling)
            return 1;
        isCancelling = 1;
        if (!GPendingLevel) {
            SetProgress(TEXT(""), TEXT(""), 0.f);
        } else if (GPendingLevel->TrySkipFile()) {
            isCancelling = 0;
            return 1;
        } else {
            SetProgress(*Localize(TEXT("Progress"), TEXT("CancelledConnect"), TEXT("Engine")), TEXT(""), 2.f);
        }
        CancelPending();
        isCancelling = 0;
        return 1;
    }
    // these three add things up for a log that is not in this build
    if (ParseCommand(&cmd, TEXT("MEMORYSPLIT")) || ParseCommand(&cmd, TEXT("PARTICLEMEMORY"))
        || ParseCommand(&cmd, TEXT("DUMPPARTICLECOUNTS")))
        return 1;

    if (GWorld->Exec(whole, ar))
        return 1;
    AWorldInfo* const info = GWorld->GetWorldInfo();
    if (info->Game && info->Game->ScriptConsoleExec(whole, ar, nullptr))
        return 1;
    if (info->NetMode == NM_Client && ParseCommand(&cmd, TEXT("SET"))) {
        TCHAR name[256];
        const TCHAR* text = cmd;
        if (ParseToken(&text, name, 256, 1)) {
            const UClass* const c = static_cast<UClass*>(StaticFindObject(UClass::StaticClass(), ANY_PACKAGE, name));
            // the actors of the server are not for a client to change
            if (c && c->IsChildOf(AActor::StaticClass()) && !c->IsChildOf(AGameInfo::StaticClass()))
                return 0;
        }
    }
    return Super::Exec(whole, ar);
}
