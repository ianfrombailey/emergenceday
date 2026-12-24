// the viewport of the console: it fills the screen, and its input comes from four controllers.
#include "UnKeyNames.h"
#include "UnMisc.h"
#include "XeDrv.h"
#include "XeDrvXdk.h"

namespace {

enum EKeyEvent : BYTE { KeyPressed, KeyReleased, KeyRepeated };

constexpr INT PressedThreshold = 31; // how far a trigger has to be down to count
constexpr FLOAT MaxButtonValue = 255.f;

struct FButtonBit {
    WORD Mask;
    const FName* Key;
};
// in the order of their states, the triggers come before them
const FButtonBit ButtonBits[] = {
    {0x0040, &KEY_XboxTypeS_LeftThumbstick}, {0x0080, &KEY_XboxTypeS_RightThumbstick}, {0x0020, &KEY_XboxTypeS_Back},
    {0x0010, &KEY_XboxTypeS_Start},          {0x0001, &KEY_XboxTypeS_DPad_Up},         {0x0002, &KEY_XboxTypeS_DPad_Down},
    {0x0004, &KEY_XboxTypeS_DPad_Left},      {0x0008, &KEY_XboxTypeS_DPad_Right},      {0x1000, &KEY_XboxTypeS_A},
    {0x2000, &KEY_XboxTypeS_B},              {0x4000, &KEY_XboxTypeS_X},               {0x8000, &KEY_XboxTypeS_Y},
    {0x0100, &KEY_XboxTypeS_LeftShoulder},   {0x0200, &KEY_XboxTypeS_RightShoulder},
};

} // namespace

// 825a69b8
FXenonViewport::FXenonViewport(UXenonClient* client, FViewportClient* viewportClient, DWORD sizeX, DWORD sizeY)
    : FViewport(viewportClient), Client(client), SizeX(sizeX), SizeY(sizeY), DesiredAspectRatio(Xdk::IsWideScreen() ? 16.f / 9.f : 4.f / 3.f)
{
    Client->Viewports.AddItem(this);
    UpdateViewportRHI(0, sizeX, sizeY, 1);
}

// 825a6b40
FXenonViewport::~FXenonViewport()
{
    ViewportClient = nullptr;
    UpdateViewportRHI(1, SizeX, SizeY, 1);
}

// 825a6bc0
void FXenonViewport::Resize(DWORD sizeX, DWORD sizeY, UBOOL, INT, INT)
{
    SizeX = sizeX;
    SizeY = sizeY;
    UpdateViewportRHI(0, sizeX, sizeY, 1);
}

// 825a6be8
UBOOL FXenonViewport::KeyState(FName key) const
{
    const BYTE* const code = Client->KeyMapNameToVirtual.Find(key);
    return code && KeyStates[*code] != 0;
}

// 825a6c98
void FXenonViewport::UpdateButton(INT button, INT controllerId, FName key, INT value, DOUBLE currentTime)
{
    FControllerState& state = Controllers[controllerId];
    const UBOOL bWasDown = state.Values[button] >= PressedThreshold, bIsDown = value >= PressedThreshold;
    const FLOAT amount = value * (1.f / MaxButtonValue);
    DOUBLE& nextRepeat = state.NextRepeatTimes[button];
    if (bWasDown != bIsDown) {
        ViewportClient->InputKey(this, controllerId, key, bIsDown ? KeyPressed : KeyReleased, amount);
        if (bIsDown)
            nextRepeat = currentTime + Client->InitialButtonRepeatDelay;
    } else if (bIsDown && nextRepeat <= currentTime) {
        ViewportClient->InputKey(this, controllerId, key, KeyRepeated, amount);
        nextRepeat = currentTime + Client->ButtonRepeatDelay;
    }
    state.Values[button] = value;
}

// 825a6e78
void FXenonViewport::ProcessInput(FLOAT deltaTime)
{
    const DOUBLE currentTime = appSeconds();
    for (INT controllerId = 0; controllerId < NumControllers; controllerId++) {
        Xdk::XInputState state;
        if (Xdk::XInputGetState(controllerId, state) == 0) {
            const Xdk::XInputGamepad& pad = state.Gamepad;
            INT button = 0;
            UpdateButton(button++, controllerId, KEY_XboxTypeS_LeftTrigger, pad.LeftTrigger, currentTime);
            UpdateButton(button++, controllerId, KEY_XboxTypeS_RightTrigger, pad.RightTrigger, currentTime);
            for (const FButtonBit& bit : ButtonBits)
                UpdateButton(button++, controllerId, *bit.Key, pad.Buttons & bit.Mask ? 255 : 0, currentTime);

            constexpr FLOAT axisScale = 1.f / 32768.f;
            ViewportClient->InputAxis(this, controllerId, KEY_XboxTypeS_LeftX, pad.LeftX * axisScale, deltaTime);
            ViewportClient->InputAxis(this, controllerId, KEY_XboxTypeS_LeftY, pad.LeftY * axisScale, deltaTime);
            ViewportClient->InputAxis(this, controllerId, KEY_XboxTypeS_RightX, pad.RightX * axisScale, deltaTime);
            ViewportClient->InputAxis(this, controllerId, KEY_XboxTypeS_RightY, -pad.RightY * axisScale, deltaTime);
        }
        if (UForceFeedbackManager* const manager = ViewportClient->GetForceFeedbackManager(controllerId))
            manager->ApplyForceFeedback(controllerId, deltaTime);
    }
}
