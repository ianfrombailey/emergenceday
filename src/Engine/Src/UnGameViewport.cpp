// the viewport of the game: hands input to script and opens and closes the window.
#include "EngineClasses.h"
#include "EngineNames.h"
#include "UnClient.h"
#include "UnConsoleOutput.h"
#include "UnOutputDevices.h"
#include "UnViewport.h"
#include "UnWorld.h"

static UBOOL NeedsSoundPrecache = 1; // 82bc6008

// 8237a748
FString UGameViewportClient::ConsoleCommand(const FString& command)
{
    constexpr INT MaxLength = 1000;
    const FString limited = command.Len() > MaxLength ? command.Left(MaxLength) : command;
    FConsoleOutputDevice output(ViewportConsole);
    Exec(*limited, output);
    return output.Text;
}

// 8237ac50
void UGameViewportClient::GetViewportSize(FVector2D& out_ViewportSize)
{
    if (const FViewport* const viewport = static_cast<FViewport*>(Viewport)) {
        out_ViewportSize.X = static_cast<FLOAT>(viewport->GetSizeX());
        out_ViewportSize.Y = static_cast<FLOAT>(viewport->GetSizeY());
    }
}

// 8237d118
void UGameViewportClient::Precache()
{
    if (GEngine->Client)
        if (UAudioDevice* const audio = GEngine->Client->GetAudioDevice())
            for (FObjectIterator it(USoundNodeWave::StaticClass()); it; ++it)
                audio->Precache(static_cast<USoundNodeWave*>(*it));
    NeedsSoundPrecache = 0;
}

// 8237a850
UBOOL UGameViewportClient::InputKey(FViewport* viewport, INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed)
{
    struct {
        INT ControllerId;
        FName Key;
        BYTE EventType;
        FLOAT AmountDepressed;
        UBOOL ReturnValue;
    } parms = {controllerId, key, eventType, amountDepressed, 0};
    ProcessEvent(FindFunctionChecked(ENGINE_InputKey), &parms);
    return parms.ReturnValue;
}

// 8237a8d0
UBOOL UGameViewportClient::InputAxis(FViewport* viewport, INT controllerId, FName key, FLOAT delta, FLOAT deltaTime)
{
    struct {
        INT ControllerId;
        FName Key;
        FLOAT Delta;
        FLOAT DeltaTime;
        UBOOL ReturnValue;
    } parms = {controllerId, key, delta, deltaTime, 0};
    ProcessEvent(FindFunctionChecked(ENGINE_InputAxis), &parms);
    return parms.ReturnValue;
}

// 8237a950
UBOOL UGameViewportClient::InputChar(FViewport* viewport, INT controllerId, TCHAR character)
{
    const TCHAR text[] = {character, 0};
    struct {
        INT ControllerId;
        FString Unicode;
        UBOOL ReturnValue;
    } parms = {controllerId, FString(text), 0};
    ProcessEvent(FindFunctionChecked(ENGINE_InputChar), &parms);
    return parms.ReturnValue;
}

// 8237aa48
UForceFeedbackManager* UGameViewportClient::GetForceFeedbackManager(INT controllerId)
{
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++) {
        const ULocalPlayer* const player = GEngine->GamePlayers(i);
        if (player->ViewportClient == this && player->ControllerId == controllerId)
            return player->Actor ? player->Actor->ForceFeedbackManager : nullptr;
    }
    return nullptr;
}

// 8237ab58: the widgets draw a cursor of their own
INT UGameViewportClient::GetCursor(FViewport* viewport, INT x, INT y)
{
    constexpr INT None = 0, Arrow = 2;
    return bDisplayingUIMouseCursor && (viewport->IsFullscreen() || y >= 0) ? None : Arrow;
}

// 8237aae0
void UGameViewportClient::UpdateMouseCapture()
{
    if (Viewport)
        static_cast<FViewport*>(Viewport)->CaptureMouseInput(!GWorld->IsPaused() && !bDisplayingUIMouseCursor);
}

// 8237d1e0
void UGameViewportClient::LostFocus(FViewport* viewport) { viewport->CaptureMouseInput(0); }

// 8237d1f8
void UGameViewportClient::ReceivedFocus(FViewport* viewport) { UpdateMouseCapture(); }

// 8237d200
void UGameViewportClient::CloseRequested(FViewport* viewport)
{
    GEngine->Client->CloseViewport(static_cast<FViewport*>(Viewport));
    SetViewportFrame(nullptr);
}

// 8237aab0
UBOOL UGameViewportClient::HasSoftwareCursor() { return Viewport && bDisplayingUIMouseCursor; }
