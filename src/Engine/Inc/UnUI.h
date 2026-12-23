// what the widgets need besides their classes: the interfaces they implement and where a face of a widget is on the screen.
#pragma once

#include "EngineClasses.h"
#include "EngineEnums.h"
#include "UnClass.h"

// PrivateFlags of a widget, constants of UIRoot
constexpr BYTE PRIVATE_NotFocusable = 0x04;
constexpr BYTE PRIVATE_ManagedStyle = 0x20; // its styles come from the widget that owns it

// the same key in the same state is the same action
inline bool operator==(const FInputKeyAction& a, const FInputKeyAction& b)
{
    return a.InputKeyName == b.InputKeyName && a.InputKeyState == b.InputKeyState;
}

// what IsUIActive looks for besides the scene for transient widgets
constexpr DWORD SCENEFILTER_IncludeTransient = 0x01; // that scene alone does not count
constexpr DWORD SCENEFILTER_InputProcessorOnly = 0x02;
constexpr DWORD SCENEFILTER_PausersOnly = 0x04;

// what a change of a property in the editor went through, from the object down to the property
struct FEditPropertyChain {
    struct FNode {
        UProperty* Property;
        FNode* Next;
        FNode* Prev;
    };

    virtual ~FEditPropertyChain() = default;
    virtual void SetListSize(INT size) { Size = size; }

    FNode* Head = nullptr;               // 0x04
    FNode* Tail = nullptr;               // 0x08
    INT Size = 0;                        // 0x0c
    FNode* ActivePropertyNode = nullptr; // 0x10
};

// finds the objects of a class that an object refers to. with an outer set only those inside it.
template <class T>
class TObjectReferenceCollector : public FArchive {
public:
    TObjectReferenceCollector(TArray<T*>& objects, UObject* outer, UBOOL requireDirectOuter, UBOOL recurse)
        : Objects(objects), LimitOuter(outer), RequireDirectOuter(requireDirectOuter), Recurse(recurse)
    {
        ArIsObjectReferenceCollector = 1;
    }

    // 822e2420
    FArchive& operator<<(UObject*& object) override
    {
        if (!object || !IsInside(object))
            return *this;
        if (T* found = Cast<T>(object))
            Objects.AddUniqueItem(found);
        if (Recurse && Visited.FindItem(object) == -1) {
            Visited.AddItem(object);
            object->Serialize(*this);
        }
        return *this;
    }

private:
    UBOOL IsInside(const UObject* object) const
    {
        if (!LimitOuter || object->Outer == LimitOuter)
            return 1;
        if (RequireDirectOuter)
            return 0;
        for (const UObject* outer = object->Outer; outer; outer = outer->Outer)
            if (outer == LimitOuter)
                return 1;
        return 0;
    }

    TArray<T*>& Objects;
    TArray<UObject*> Visited;
    UObject* LimitOuter;
    UBOOL RequireDirectOuter;
    UBOOL Recurse;
};

// whether one of the objects is of the class. 822e2ed0
template <class T>
UBOOL ContainsObjectOfClass(const TArray<T*>& objects, const UClass* c)
{
    for (INT i = 0; i < objects.Num(); i++)
        if (objects(i)->IsA(c))
            return 1;
    return 0;
}

// a value of the type on the face is base + value * scale in pixels. ownerIsContainer: owner is what holds the widget, else the widget.
void GetFaceBase(UUIScreenObject* owner, DWORD face, BYTE type, FLOAT& base, FLOAT& scale, UBOOL ownerIsContainer); // 822f5150
FLOAT GetFaceValue(const FUIScreenValue_Bounds& bounds, UUIScreenObject* owner, DWORD face, BYTE outputType);        // 822f57a0
FLOAT GetFaceExtent(const FUIScreenValue_Bounds& bounds, UUIScreenObject* owner, UBOOL vertical, BYTE outputType);   // 822f5928

// the ui of the game's viewport, null without one
UUIInteraction* GetUIController();
UUIInteraction* GetDefaultUIController();

// whether a script function is set and its object is alive. 822e3620
UBOOL IsDelegateSet(const FScriptDelegate& delegate);

// puts the face at a value of the type. 822f5858
void SetFaceValue(FUIScreenValue_Bounds& bounds, UUIScreenObject* owner, FLOAT value, DWORD face, BYTE inputType);

// the outline of a box. 82328420
void DrawBox2D(class FCanvas* canvas, const FVector2D& start, const FVector2D& end, const FLinearColor& color);
