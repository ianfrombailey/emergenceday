// the client of the console: it owns the viewports and the audio device, and knows the names of the keys.
#include <algorithm>

#include "UnAudio.h"
#include "UnFullScreenMovie.h"
#include "UnInit.h"
#include "UnKeyNames.h"
#include "UnNames.h"
#include "UnParse.h"
#include "UnScript.h"
#include "UnSceneRenderTargets.h"
#include "UnWorld.h"
#include "XeDrv.h"

IMPLEMENT_CLASS(UXenonClient)

UBOOL GShouldTraceGameTick = 0;   // 82bd3750, the next tick is recorded for the profiler
UBOOL GShouldTraceRenderTick = 0; // 82becb94
INT GVSyncThreshold = 100;        // 82bb6ff8, percent of the screen a late picture may still be shown at

namespace {

struct FVirtualKey {
    BYTE Code;
    const FName* Name;
};
const FVirtualKey VirtualKeys[] = {
    {0x08, &KEY_BackSpace}, {0x09, &KEY_Tab}, {0x0d, &KEY_Enter}, {0x13, &KEY_Pause}, {0x14, &KEY_CapsLock}, {0x1b, &KEY_Escape},
    {0x20, &KEY_SpaceBar}, {0x21, &KEY_PageUp}, {0x22, &KEY_PageDown}, {0x23, &KEY_End}, {0x24, &KEY_Home}, {0x25, &KEY_Left},
    {0x26, &KEY_Up}, {0x27, &KEY_Right}, {0x28, &KEY_Down}, {0x2d, &KEY_Insert}, {0x2e, &KEY_Delete},
    {0x30, &KEY_Zero}, {0x31, &KEY_One}, {0x32, &KEY_Two}, {0x33, &KEY_Three}, {0x34, &KEY_Four}, {0x35, &KEY_Five},
    {0x36, &KEY_Six}, {0x37, &KEY_Seven}, {0x38, &KEY_Eight}, {0x39, &KEY_Nine},
    {0x41, &KEY_A}, {0x42, &KEY_B}, {0x43, &KEY_C}, {0x44, &KEY_D}, {0x45, &KEY_E}, {0x46, &KEY_F}, {0x47, &KEY_G},
    {0x48, &KEY_H}, {0x49, &KEY_I}, {0x4a, &KEY_J}, {0x4b, &KEY_K}, {0x4c, &KEY_L}, {0x4d, &KEY_M}, {0x4e, &KEY_N},
    {0x4f, &KEY_O}, {0x50, &KEY_P}, {0x51, &KEY_Q}, {0x52, &KEY_R}, {0x53, &KEY_S}, {0x54, &KEY_T}, {0x55, &KEY_U},
    {0x56, &KEY_V}, {0x57, &KEY_W}, {0x58, &KEY_X}, {0x59, &KEY_Y}, {0x5a, &KEY_Z},
    {0x60, &KEY_NumPadZero}, {0x61, &KEY_NumPadOne}, {0x62, &KEY_NumPadTwo}, {0x63, &KEY_NumPadThree}, {0x64, &KEY_NumPadFour},
    {0x65, &KEY_NumPadFive}, {0x66, &KEY_NumPadSix}, {0x67, &KEY_NumPadSeven}, {0x68, &KEY_NumPadEight}, {0x69, &KEY_NumPadNine},
    {0x6a, &KEY_Multiply}, {0x6b, &KEY_Add}, {0x6d, &KEY_Subtract}, {0x6e, &KEY_Decimal}, {0x6f, &KEY_Divide},
    {0x70, &KEY_F1}, {0x71, &KEY_F2}, {0x72, &KEY_F3}, {0x73, &KEY_F4}, {0x74, &KEY_F5}, {0x75, &KEY_F6},
    {0x76, &KEY_F7}, {0x77, &KEY_F8}, {0x78, &KEY_F9}, {0x79, &KEY_F10}, {0x7a, &KEY_F11}, {0x7b, &KEY_F12},
    {0x90, &KEY_NumLock}, {0x91, &KEY_ScrollLock}, {0xba, &KEY_Semicolon}, {0xbb, &KEY_Equals}, {0xbc, &KEY_Comma},
    {0xbd, &KEY_Underscore}, {0xbe, &KEY_Period}, {0xbf, &KEY_Slash}, {0xc0, &KEY_Tilde}, {0xdb, &KEY_LeftBracket},
    {0xdc, &KEY_Backslash}, {0xdd, &KEY_RightBracket}, {0xde, &KEY_Quote},
};

} // namespace

// 8249b6d0
UXenonClient::UXenonClient()
{
    for (const FVirtualKey& key : VirtualKeys)
        KeyMapVirtualToName.Set(key.Code, *key.Name);
    for (INT code = 0; code < 256; code++)
        if (const FName* const name = KeyMapVirtualToName.Find(static_cast<BYTE>(code)))
            KeyMapNameToVirtual.Set(*name, static_cast<BYTE>(code));
    AudioDevice = nullptr;
}

// 8249bfc0
void UXenonClient::StaticConstructor()
{
    UClassProperty* const property =
        UProperty::NewNative<UClassProperty>(Class, TEXT("AudioDeviceClass"), OffsetIn(this, &AudioDeviceClass), CPF_Config, TEXT("Audio"));
    property->PropertyClass = UClass::StaticClass();
    property->MetaClass = UAudioDevice::StaticClass();
    Class->EmitObjectReference(OffsetIn(this, &Engine));
    Class->EmitObjectReference(OffsetIn(this, &AudioDevice));
    Class->EmitObjectReference(OffsetIn(this, &AudioDeviceClass));
}

// 8249c0c8
void UXenonClient::Init(UEngine* engine)
{
    Engine = engine;
    if (!GEngine->bUseSound)
        return;
    AudioDevice = static_cast<UAudioDevice*>(StaticConstructObject(AudioDeviceClass, GObjTransientPkg));
    if (!AudioDevice->Init())
        AudioDevice = nullptr;
}

// 8249c170
void UXenonClient::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << reinterpret_cast<UObject*&>(Engine) << reinterpret_cast<UObject*&>(AudioDeviceClass) << reinterpret_cast<UObject*&>(AudioDevice);
}

// 8249c1e8
void UXenonClient::FinishDestroy()
{
    if (!(ObjectFlags & RF_ClassDefaultObject)) {
        for (INT i = 0; i < Viewports.Num(); i++)
            delete Viewports(i);
        Viewports.Empty();
    }
    Super::FinishDestroy();
}

// 8249c2d8
void UXenonClient::Tick(FLOAT deltaTime)
{
    for (INT i = 0; i < Viewports.Num(); i++)
        Viewports(i)->ProcessInput(deltaTime);
}

// 8249c338
void UXenonClient::ForceClearForceFeedback()
{
    constexpr INT numControllers = 4;
    for (INT i = 0; i < Viewports.Num(); i++)
        if (Viewports(i) && Viewports(i)->ViewportClient)
            for (INT controllerId = 0; controllerId < numControllers; controllerId++)
                if (UForceFeedbackManager* const manager = Viewports(i)->ViewportClient->GetForceFeedbackManager(controllerId))
                    manager->ClearForceFeedback(controllerId);
}

// 8249c3e8
UBOOL UXenonClient::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    if (Super::Exec(cmd, ar))
        return 1;
    if (ParseCommand(&cmd, TEXT("TILING"))) {
        // two tiles only cover the picture at its full width
        constexpr INT tiledWidth = 1280;
        GUseTiledRendering = GScreenWidth == tiledWidth && !GUseTiledRendering;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("TILINGMODE"))) {
        if (GUseTiledRendering) {
            constexpr INT numModes = 5;
            const FString mode = ParseToken(&cmd, 0);
            GTilingMode = mode.Len() ? std::clamp(appAtoi(*mode), 0, numModes - 1) : (GTilingMode + 1) % numModes;
        }
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("TRACEGAMETICK"))) {
        GShouldTraceGameTick = 1;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("TRACERENDERTICK"))) {
        GShouldTraceRenderTick = 1;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("VSYNC"))) {
        const FString threshold = ParseToken(&cmd, 0);
        if (threshold.Len())
            GVSyncThreshold = std::clamp(appAtoi(*threshold), 0, 100);
        else
            GVSyncThreshold = GVSyncThreshold == 100 ? 0 : 100;
        return 1;
    }
    // the shipped game takes the words and dumps nothing
    if (ParseCommand(&cmd, TEXT("XMEMDUMP")))
        return 1;
    if (ParseCommand(&cmd, TEXT("GPURESOURCEDUMP")) || ParseCommand(&cmd, TEXT("DUMPGPURESOURCES"))) {
        ParseToken(&cmd, 0);
        return 0;
    }
    if (ParseCommand(&cmd, TEXT("MOVIETEST")) && GPlayMovieCallback) {
        GPlayMovieCallback(ParseToken(&cmd, 0));
        return 1;
    }
    return 0;
}

// 8249c860
void* UXenonClient::CreateViewportFrame(FViewportClient* client, const TCHAR*, INT sizeX, INT sizeY, UBOOL)
{
    return static_cast<FViewportFrame*>(new FXenonViewport(this, client, sizeX, sizeY));
}

// 8249c8d0
void UXenonClient::CloseViewport(FViewport* viewport) { delete static_cast<FXenonViewport*>(viewport); }

// part of 82218568
void AutoInitializeRegistrantsXeDrv()
{
    UXenonClient::StaticClass();
    UXnaForceFeedbackManager::StaticClass();
}
