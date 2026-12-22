// the natives and classes of GameFramework. written by tools/gen_registrants.py, do not edit.
#include "GameFrameworkClasses.h"
#include "UnClass.h"

static const FNativeFunction GameFrameworkNatives[] = {
    {}, // the end
};

static const void* FindGameFrameworkNative(const char* name) { return FindNative(GameFrameworkNatives, name); }

void AutoInitializeRegistrantsGameFramework(INT& lookup)
{
    RegisterNatives(GameFrameworkNatives);
    GNativeLookups[lookup++] = FindGameFrameworkNative;
    AGamePawn::StaticClass();
    AGamePlayerController::StaticClass();
}
