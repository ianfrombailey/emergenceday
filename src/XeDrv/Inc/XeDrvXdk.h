// the console calls of the window: the controllers and the kind of screen. a port puts its own layer here.
#pragma once

#include "Decomp.h"

namespace Xdk
{
struct XInputGamepad {
    u16 Buttons;
    u8 LeftTrigger, RightTrigger;
    s16 LeftX, LeftY, RightX, RightY;
};
struct XInputState {
    u32 PacketNumber;
    XInputGamepad Gamepad;
};
struct XInputVibration {
    u16 LeftMotorSpeed, RightMotorSpeed;
};
// 826127c8: 0 when there is a controller
u32 XInputGetState(u32 controller, XInputState& state);
// 826127d8
u32 XInputSetState(u32 controller, const XInputVibration& vibration);
// XGetVideoMode, its wide screen flag
bool IsWideScreen();
}  // namespace Xdk
