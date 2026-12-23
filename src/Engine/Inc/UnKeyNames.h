// the names of the keys and buttons, and of the actions the widgets know. a key KEY_A is the name "A".
#pragma once

#include "UnNames.h"

#define KEY_NAMES(X) \
    X(MouseX) X(MouseY) X(MouseScrollUp) X(MouseScrollDown) X(LeftMouseButton) X(RightMouseButton) \
    X(MiddleMouseButton) X(BackSpace) X(Tab) X(Enter) X(Pause) X(CapsLock) X(Escape) X(SpaceBar) X(PageUp) \
    X(PageDown) X(End) X(Home) X(Left) X(Up) X(Right) X(Down) X(Insert) X(Delete) X(Zero) X(One) X(Two) X(Three) \
    X(Four) X(Five) X(Six) X(Seven) X(Eight) X(Nine) X(A) X(B) X(C) X(D) X(E) X(F) X(G) X(H) X(I) X(J) X(K) X(L) \
    X(M) X(N) X(O) X(P) X(Q) X(R) X(S) X(T) X(U) X(V) X(W) X(X) X(Y) X(Z) X(NumPadZero) X(NumPadOne) X(NumPadTwo) \
    X(NumPadThree) X(NumPadFour) X(NumPadFive) X(NumPadSix) X(NumPadSeven) X(NumPadEight) X(NumPadNine) \
    X(Multiply) X(Add) X(Subtract) X(Decimal) X(Divide) X(F1) X(F2) X(F3) X(F4) X(F5) X(F6) X(F7) X(F8) X(F9) \
    X(F10) X(F11) X(F12) X(NumLock) X(ScrollLock) X(LeftShift) X(RightShift) X(LeftControl) X(RightControl) \
    X(LeftAlt) X(RightAlt) X(Semicolon) X(Equals) X(Comma) X(Underscore) X(Period) X(Slash) X(Tilde) \
    X(LeftBracket) X(Backslash) X(RightBracket) X(Quote) X(XboxTypeS_LeftX) X(XboxTypeS_LeftY) \
    X(XboxTypeS_RightX) X(XboxTypeS_RightY) X(XboxTypeS_LeftThumbstick) X(XboxTypeS_RightThumbstick) \
    X(XboxTypeS_Back) X(XboxTypeS_Start) X(XboxTypeS_A) X(XboxTypeS_B) X(XboxTypeS_X) X(XboxTypeS_Y) \
    X(XboxTypeS_LeftShoulder) X(XboxTypeS_RightShoulder) X(XboxTypeS_LeftTrigger) X(XboxTypeS_RightTrigger) \
    X(XboxTypeS_DPad_Up) X(XboxTypeS_DPad_Down) X(XboxTypeS_DPad_Right) X(XboxTypeS_DPad_Left) \
    X(Gamepad_LeftStick_Up) X(Gamepad_LeftStick_Down) X(Gamepad_LeftStick_Right) X(Gamepad_LeftStick_Left) \
    X(Gamepad_RightStick_Up) X(Gamepad_RightStick_Down) X(Gamepad_RightStick_Right) X(Gamepad_RightStick_Left) \
    X(Character)

#define UIKEY_NAMES(X) \
    X(Consume) X(NextControl) X(PrevControl) X(NavFocusUp) X(NavFocusDown) X(NavFocusLeft) X(NavFocusRight) \
    X(CloseScene) X(MoveSelectionUp) X(MoveSelectionDown) X(MoveSelectionLeft) X(MoveSelectionRight) \
    X(SelectFirstElement) X(SelectLastElement) X(SelectAllItems) X(PageUp) X(PageDown) X(SubmitListSelection) \
    X(Clicked) X(Char) X(Backspace) X(DeleteCharacter) X(MoveCursorLeft) X(MoveCursorRight) \
    X(MoveCursorToLineStart) X(MoveCursorToLineEnd) X(SubmitText) X(DragSlider) X(IncrementSliderValue) \
    X(DecrementSliderValue) X(IncrementNumericValue) X(DecrementNumericValue)

#define X(name) extern FName KEY_##name;
KEY_NAMES(X)
#undef X
#define X(name) extern FName UIKEY_##name;
UIKEY_NAMES(X)
#undef X

void RegisterKeyNames();
void RegisterUIKeyNames();
