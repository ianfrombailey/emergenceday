// keys and what is bound to them. a bound command changes input members, or goes to the console of the player.
#include "CoreEnums.h"
#include "UnNavigation.h"
#include <cmath>
#include "UnInit.h"
#include "UnKeyNames.h"
#include "UnMap.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnParse.h"
#include "UnProp.h"

UBOOL ParseLine(const TCHAR*& stream, TCHAR* line, INT size); // 8232e550

namespace {

constexpr INT TokenSize = 256;

UBOOL IsInputProperty(const UProperty* property) { return (property->PropertyFlags & CPF_Input) != 0; }

// an input member of the object or of what it lies in, remembered by its name
template <class TProperty>
void* FindInputMember(UInput* input, const TCHAR* text)
{
    const FName name(text, FNAME_Find);
    if (name == NAME_None)
        return nullptr;
    if (void** const known = input->NameToPtr.Find(name))
        return *known;
    for (UObject* object = input; object; object = object->Outer)
        for (UProperty* property = object->Class->PropertyLink; property; property = property->PropertyLinkNext)
            if (IsInputProperty(property) && property->GetFName() == name && property->IsA(TProperty::StaticClass()))
                return input->NameToPtr.Set(name, reinterpret_cast<BYTE*>(object) + property->Offset);
    return nullptr;
}

} // namespace

// 82383c18
BYTE* UInput::FindButtonName(const TCHAR* name) { return static_cast<BYTE*>(FindInputMember<UByteProperty>(this, name)); }
// 82383e08
FLOAT* UInput::FindAxisName(const TCHAR* name) { return static_cast<FLOAT*>(FindInputMember<UFloatProperty>(this, name)); }

// 82383ff8: the last binding of the key whose modifier keys are held
FString UInput::GetBind(FName key) const
{
    const auto isHeld = [this](FName left, FName right) { return PressedKeys.FindItem(left) != -1 || PressedKeys.FindItem(right) != -1; };
    const UBOOL control = isHeld(KEY_LeftControl, KEY_RightControl);
    const UBOOL shift = isHeld(KEY_LeftShift, KEY_RightShift);
    const UBOOL alt = isHeld(KEY_LeftAlt, KEY_RightAlt);
    for (INT i = Bindings.Num() - 1; i >= 0; i--) {
        const FKeyBind& bind = Bindings(i);
        if (bind.Name == key && (!bind.Control || control) && (!bind.Shift || shift) && (!bind.Alt || alt))
            return bind.Command;
    }
    return FString();
}

// 82384198: a release runs only the commands behind OnRelease and those that change input members
void UInput::ExecInputCommands(const TCHAR* cmd, FOutputDevice& ar)
{
    TCHAR line[TokenSize];
    while (ParseLine(cmd, line, TokenSize)) {
        const TCHAR* command = line;
        if (CurrentEvent != IE_Pressed && !(CurrentEvent == IE_Released && ParseCommand(&command, TEXT("OnRelease")))) {
            Exec(command, ar);
            continue;
        }
        const APlayerController* const player = Cast<APlayerController>(Outer);
        if (!ScriptConsoleExec(command, ar, this) && !Exec(command, ar) && player && player->Player)
            player->Player->Exec(command, ar);
    }
}

// 823842c8
UBOOL UInput::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    TCHAR token[TokenSize];
    if (ParseCommand(&cmd, TEXT("BUTTON"))) {
        BYTE* const button = ParseToken(&cmd, token, TokenSize, 0) ? FindButtonName(token) : nullptr;
        if (!button)
            ar.Log(TEXT("Bad Button command"));
        else if (CurrentEvent == IE_Pressed)
            *button = 1;
        else if (CurrentEvent == IE_Released && *button)
            *button = 0;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("PULSE"))) {
        BYTE* const button = ParseToken(&cmd, token, TokenSize, 0) ? FindButtonName(token) : nullptr;
        if (!button)
            ar.Log(TEXT("Bad Button command"));
        else if (CurrentEvent == IE_Pressed)
            *button = 1;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("TOGGLE"))) {
        BYTE* const button = ParseToken(&cmd, token, TokenSize, 0) ? FindButtonName(token) : nullptr;
        if (!button)
            ar.Log(TEXT("Bad Toggle command"));
        else if (CurrentEvent == IE_Pressed)
            *button ^= 0x80;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("AXIS"))) {
        FLOAT* const axis = ParseToken(&cmd, token, TokenSize, 0) ? FindAxisName(token) : nullptr;
        if (!axis) {
            ar.Logf(TEXT("%s Bad Axis command"), cmd);
        } else if (CurrentEvent == IE_Axis) {
            FLOAT speed = 1.f;
            INT invert = 1;
            FLOAT deadZone = 0.f;
            FLOAT absoluteAxis = 0.f;
            Parse(cmd, TEXT("SPEED="), speed);
            Parse(cmd, TEXT("INVERT="), invert);
            Parse(cmd, TEXT("DEADZONE="), deadZone);
            Parse(cmd, TEXT("ABSOLUTEAXIS="), absoluteAxis);
            // what is left of the way outside of the dead zone counts as the whole way
            if (deadZone > 0.f && deadZone < 1.f) {
                const FLOAT travel = std::max(std::fabs(CurrentDelta) - deadZone, 0.f) / (1.f - deadZone);
                CurrentDelta = CurrentDelta > 0.f ? travel : -travel;
            }
            if (absoluteAxis != 0.f)
                speed *= CurrentDeltaTime * absoluteAxis;
            *axis += speed * CurrentDelta * static_cast<FLOAT>(invert);
        }
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("COUNT"))) {
        BYTE* const count = ParseToken(&cmd, token, TokenSize, 0) ? FindButtonName(token) : nullptr;
        if (count)
            ++*count;
        else
            ar.Logf(TEXT("%s Bad Count command"), cmd);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("KEYBINDING")) && ParseToken(&cmd, token, TokenSize, 0)) {
        const FName key(token, FNAME_Find);
        for (INT i = 0; key != NAME_None && i < Bindings.Num(); i++)
            if (Bindings(i).Name == key) {
                ar.Logf(TEXT("%s"), *Bindings(i).Command);
                break;
            }
        return 1;
    }

    // a binding whose name is not that of a key is an alias. it may not lead to another one
    static UBOOL isInAlias = 0; // 82c0e920
    if (isInAlias || !ParseToken(&cmd, token, TokenSize, 0))
        return 0;
    const FName alias(token, FNAME_Find);
    for (INT i = Bindings.Num() - 1; alias != NAME_None && i >= 0; i--)
        if (Bindings(i).Name == alias) {
            isInAlias = 1;
            ExecInputCommands(*Bindings(i).Command, ar);
            isInAlias = 0;
            return 1;
        }
    return 0;
}

// 82384a08
UBOOL UInput::InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed)
{
    if (eventType == IE_Pressed) {
        if (PressedKeys.FindItem(key) != -1)
            return 0;
        PressedKeys.AddUniqueItem(key);
    } else if (eventType == IE_Released) {
        const INT index = PressedKeys.FindItem(key);
        if (index == -1)
            return 0;
        PressedKeys.Remove(index);
    }
    CurrentEvent = eventType;
    CurrentDelta = 0.f;
    CurrentDeltaTime = 0.f;
    const FString command = GetBind(key);
    if (command.Len() <= 0)
        return 0;
    ExecInputCommands(*command, *GLog);
    return 1;
}

// 82384ae8
UBOOL UInput::InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime)
{
    CurrentDelta = delta;
    CurrentDeltaTime = deltaTime;
    CurrentEvent = IE_Axis;
    const FString command = GetBind(key);
    if (command.Len() <= 0)
        return 0;
    ExecInputCommands(*command, *GLog);
    return 1;
}

// 82384b88: a time of -1 is the start of a frame, the axes begin at zero. otherwise the keys that are held act as axes
void UInput::Tick(FLOAT deltaTime)
{
    if (deltaTime == -1.f) {
        if (!AxisArray.Num())
            for (UProperty* property = Class->PropertyLink; property; property = property->PropertyLinkNext)
                if (IsInputProperty(property) && property->IsA(UFloatProperty::StaticClass()))
                    for (INT i = 0; i < property->ArrayDim; i++)
                        AxisArray.AddUniqueItem(reinterpret_cast<BYTE*>(this) + property->Offset + property->ElementSize * i);
        for (INT i = 0; i < AxisArray.Num(); i++)
            *static_cast<FLOAT*>(AxisArray(i)) = 0.f;
    } else {
        for (INT i = 0; i < PressedKeys.Num(); i++)
            InputAxis(0, PressedKeys(i), 1.f, deltaTime);
    }
    Super::Tick(deltaTime);
}

// 82384dd8
void UInput::FlushInput()
{
    ResetInput();
    for (UProperty* property = Class->PropertyLink; property; property = property->PropertyLinkNext)
        if (IsInputProperty(property))
            for (INT i = 0; i < property->ArrayDim; i++)
                property->ClearValue(reinterpret_cast<BYTE*>(this) + property->Offset + property->ElementSize * i);
}
