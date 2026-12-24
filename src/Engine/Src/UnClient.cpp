#include "UnClient.h"

#include <algorithm>

#include "EngineClasses.h"
#include "UnClass.h"
#include "UnInit.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnParse.h"
#include "UnProp.h"
#include "UnStartupPackages.h"
#include "UnWorld.h"

FLOAT GetEngineMaxTickRate(UEngine* engine);

IMPLEMENT_CLASS(UClient)
IMPLEMENT_CLASS(UCodecMovieTheora)
IMPLEMENT_CLASS(UCodecMovieWMV)
IMPLEMENT_CLASS(UServerCommandlet)
IMPLEMENT_CLASS(USmokeTestCommandlet)

void UClient::StaticConstructor()
{
    UProperty::NewNative<UFloatProperty>(Class, TEXT("DisplayGamma"), OffsetIn(this, &DisplayGamma), CPF_Config, TEXT("Display"));
    UProperty::NewNative<UFloatProperty>(Class, TEXT("MinDesiredFrameRate"), OffsetIn(this, &MinDesiredFrameRate), CPF_Config, TEXT("Display"));
    UProperty::NewNative<UFloatProperty>(Class, TEXT("InitialButtonRepeatDelay"), OffsetIn(this, &InitialButtonRepeatDelay), CPF_Config, TEXT("Input"));
    UProperty::NewNative<UFloatProperty>(Class, TEXT("ButtonRepeatDelay"), OffsetIn(this, &ButtonRepeatDelay), CPF_Config, TEXT("Input"));
}
// 824a49b8
UBOOL UClient::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    UAudioDevice* const device = GetAudioDevice();
    return device && device->Exec(cmd, ar);
}
void UClient::InitializeIntrinsicPropertyValues()
{
    InitialButtonRepeatDelay = 0.2f;
    ButtonRepeatDelay = 0.1f;
    StartupFullscreen = 1;
#if defined(__vita__)
    StartupResolutionX = 960;
    StartupResolutionY = 544;
#else
    StartupResolutionX = 1280; // 82bb6fec
    StartupResolutionY = 720;  // 82bb6ff0
#endif
}

static void SetServerAndClient(UCommandlet* commandlet) // 82288698
{
    commandlet->IsServer = 1;
    commandlet->IsClient = 0;
    commandlet->IsEditor = 0;
    commandlet->LogToConsole = 1;
    commandlet->ShowErrorCount = 1;
}
void UServerCommandlet::InitializeIntrinsicPropertyValues() { SetServerAndClient(this); }
void USmokeTestCommandlet::InitializeIntrinsicPropertyValues() { SetServerAndClient(this); }

// runs the engine without a picture, for one frame or until something asks for the end
static void RunEngine(UBOOL bOnlyOneFrame)
{
    GIsRunning = 1;
    DOUBLE lastTime = appSeconds();
    while (GIsRunning && !GIsRequestingExit) {
        const DOUBLE time = appSeconds();
        GEngine->Tick(static_cast<FLOAT>(time - lastTime));
        lastTime = time;
        const FLOAT maxTickRate = GetEngineMaxTickRate(GEngine);
        if (maxTickRate > 0.f) {
            const FLOAT left = static_cast<FLOAT>(1.f / maxTickRate - (appSeconds() - time));
            appSleep(static_cast<DWORD>(std::max(0.f, left) * 1000.f));
        }
        if (bOnlyOneFrame)
            GIsRequestingExit = 1;
    }
    GIsRunning = 0;
}

// 82287d70
INT UServerCommandlet::Main(const FString&)
{
    GIsRequestingExit = 0;
    RunEngine(0);
    return 0;
}

// 82287f10, with 82287fc8 for the server: whether the game starts at all
INT USmokeTestCommandlet::Main(const FString&)
{
    if (ParseParam(GCmdLine, TEXT("SERVER"))) {
        RunEngine(1);
    } else if (ParseParam(GCmdLine, TEXT("CHECK_NATIVE_CLASS_SIZES"))) {
        GIsRequestingExit = 1;
        LoadStartupPackages();
    }
    GIsRequestingExit = 1;
    return 0;
}
