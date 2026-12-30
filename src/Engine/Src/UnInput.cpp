// keys and what is bound to them. a bound command changes input members, or goes to the console of the player.
#include "CoreEnums.h"
#include "UnNavigation.h"
#include <cmath>
#include <cstdlib>
#include <vector>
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

// what is left of the way outside of the dead zone counts as the whole way
void ScaleOutsideDeadZone(FLOAT& delta, FLOAT deadZone)
{
    if (!(deadZone > 0.f && deadZone < 1.f))
        return;
    const FLOAT travel = std::max(std::fabs(delta) - deadZone, 0.f) / (1.f - deadZone);
    delta = delta > 0.f ? travel : -travel;
}

// what a binding does to the axes, taken out of its text once. every other command of it does nothing for an axis
struct FAxisPlan {
    struct FStep {
        FLOAT* Axis;  // null for a count
        BYTE* Count;
        FLOAT Speed, DeadZone, Absolute;
        INT Invert;
    };
    std::vector<FStep> Steps;
    bool bMade = false, bByText = false; // by its text: something in it that has to be told each time
};

// the plans of one input object. they are thrown away when a binding or the object's owner is another one
struct FAxisPlans {
    const UInput* Input = nullptr;
    QWORD Stamp = 0;
    INT Until = 0; // events until the bindings are looked at again
    std::vector<FAxisPlan> Plans;
};

QWORD StampOf(const UInput* input)
{
    QWORD stamp = 0xcbf29ce484222325ull;
    const auto add = [&stamp](QWORD value) { stamp = (stamp ^ value) * 0x100000001b3ull; };
    add(reinterpret_cast<uintptr_t>(input->Outer));
    add(static_cast<QWORD>(input->Bindings.Num()));
    for (INT i = 0; i < input->Bindings.Num(); i++) {
        const FKeyBind& bind = input->Bindings(i);
        add(static_cast<QWORD>(bind.Name.Index) << 32 | static_cast<DWORD>(bind.Name.Number));
        for (const TCHAR* c = *bind.Command; *c; c++)
            add(*c);
        add(0x10000);
    }
    return stamp;
}

// one command, with an alias looked into once, as UInput::Exec does
bool AddToPlan(UInput* input, const TCHAR* cmd, FAxisPlan& plan, bool bInAlias)
{
    TCHAR token[TokenSize];
    for (const TCHAR* const word : {TEXT("BUTTON"), TEXT("PULSE"), TEXT("TOGGLE")})
        if (ParseCommand(&cmd, word))
            return ParseToken(&cmd, token, TokenSize, 0) && input->FindButtonName(token);
    if (ParseCommand(&cmd, TEXT("AXIS"))) {
        FAxisPlan::FStep step = {nullptr, nullptr, 1.f, 0.f, 0.f, 1};
        step.Axis = ParseToken(&cmd, token, TokenSize, 0) ? input->FindAxisName(token) : nullptr;
        Parse(cmd, TEXT("SPEED="), step.Speed);
        Parse(cmd, TEXT("INVERT="), step.Invert);
        Parse(cmd, TEXT("DEADZONE="), step.DeadZone);
        Parse(cmd, TEXT("ABSOLUTEAXIS="), step.Absolute);
        plan.Steps.push_back(step);
        return step.Axis != nullptr;
    }
    if (ParseCommand(&cmd, TEXT("COUNT"))) {
        FAxisPlan::FStep step = {};
        step.Count = ParseToken(&cmd, token, TokenSize, 0) ? input->FindButtonName(token) : nullptr;
        plan.Steps.push_back(step);
        return step.Count != nullptr;
    }
    if (ParseCommand(&cmd, TEXT("KEYBINDING")))
        return false;
    if (bInAlias || !ParseToken(&cmd, token, TokenSize, 0))
        return true;
    const FName alias(token, FNAME_Find);
    for (INT i = input->Bindings.Num() - 1; alias != NAME_None && i >= 0; i--)
        if (input->Bindings(i).Name == alias) {
            TCHAR line[TokenSize];
            const TCHAR* rest = *input->Bindings(i).Command;
            bool bWhole = true;
            while (ParseLine(rest, line, TokenSize))
                bWhole &= AddToPlan(input, line, plan, true);
            return bWhole;
        }
    return true;
}

// null when the text has to be gone through
const FAxisPlan* FindAxisPlan(UInput* input, INT binding)
{
    static const bool off = std::getenv("EDAY_BINDINGS_BY_TEXT") != nullptr;
    static FAxisPlans all[2]; // one for each player of a split screen
    if (off)
        return nullptr;
    FAxisPlans& plans = all[0].Input == input || (all[1].Input != input && !all[0].Input) ? all[0] : all[1];
    if (plans.Input != input || --plans.Until < 0 || static_cast<INT>(plans.Plans.size()) != input->Bindings.Num()) {
        const QWORD stamp = StampOf(input);
        if (plans.Input != input || plans.Stamp != stamp) {
            plans.Plans.clear();
            plans.Plans.resize(input->Bindings.Num());
        }
        plans.Input = input;
        plans.Stamp = stamp;
        plans.Until = 64;
    }
    FAxisPlan& plan = plans.Plans[binding];
    if (!plan.bMade) {
        TCHAR line[TokenSize];
        const TCHAR* rest = *input->Bindings(binding).Command;
        while (ParseLine(rest, line, TokenSize))
            plan.bByText |= !AddToPlan(input, line, plan, false);
        plan.bMade = true;
    }
    return plan.bByText ? nullptr : &plan;
}

// the last binding of the key whose modifier keys are held, or -1
INT FindBind(const UInput* input, FName key)
{
    const auto isHeld = [input](FName left, FName right) { return input->PressedKeys.FindItem(left) != -1 || input->PressedKeys.FindItem(right) != -1; };
    for (INT i = input->Bindings.Num() - 1; i >= 0; i--) {
        const FKeyBind& bind = input->Bindings(i);
        if (bind.Name == key && (!bind.Control || isHeld(KEY_LeftControl, KEY_RightControl)) && (!bind.Shift || isHeld(KEY_LeftShift, KEY_RightShift))
            && (!bind.Alt || isHeld(KEY_LeftAlt, KEY_RightAlt)))
            return i;
    }
    return -1;
}

} // namespace

// 82383c18
BYTE* UInput::FindButtonName(const TCHAR* name) { return static_cast<BYTE*>(FindInputMember<UByteProperty>(this, name)); }
// 82383e08
FLOAT* UInput::FindAxisName(const TCHAR* name) { return static_cast<FLOAT*>(FindInputMember<UFloatProperty>(this, name)); }

// 82383ff8: the last binding of the key whose modifier keys are held
FString UInput::GetBind(FName key) const
{
    const INT binding = FindBind(this, key);
    return binding >= 0 ? Bindings(binding).Command : FString();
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
            ScaleOutsideDeadZone(CurrentDelta, deadZone);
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
    const INT binding = FindBind(this, key);
    if (binding < 0 || Bindings(binding).Command.Len() <= 0)
        return 0;
    if (const FAxisPlan* const plan = FindAxisPlan(this, binding)) {
        for (const FAxisPlan::FStep& step : plan->Steps) {
            if (!step.Axis) {
                ++*step.Count;
                continue;
            }
            ScaleOutsideDeadZone(CurrentDelta, step.DeadZone);
            const FLOAT speed = step.Absolute != 0.f ? step.Speed * (CurrentDeltaTime * step.Absolute) : step.Speed;
            *step.Axis += speed * CurrentDelta * static_cast<FLOAT>(step.Invert);
        }
        return 1;
    }
    const FString command = Bindings(binding).Command;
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
