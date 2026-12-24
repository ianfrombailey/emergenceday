// the class and the one native of the second online subsystem.
#include "UnVinceOnlineSubsystem.h"
#include "UnScript.h"

IMPLEMENT_CLASS(UVinceOnlineSubsystemLive)

// 8221e450
void UVinceOnlineSubsystemLive::execGetMatchID(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR_REF(MatchName);
    P_FINISH;
    *static_cast<INT*>(Result) = GetMatchID(*MatchName);
}

static const FNativeFunction VinceOnlineSubsystemLiveNatives[] = {
    { "intUVinceOnlineSubsystemLiveexecGetMatchID", -1, static_cast<Native>(&UVinceOnlineSubsystemLive::execGetMatchID) },
    {}, // the end
};

static const void* FindVinceOnlineSubsystemLiveNative(const char* name) { return FindNative(VinceOnlineSubsystemLiveNatives, name); }

void AutoInitializeRegistrantsVinceOnlineSubsystemLive(INT& lookup)
{
    RegisterNatives(VinceOnlineSubsystemLiveNatives);
    GNativeLookups[lookup++] = FindVinceOnlineSubsystemLiveNative;
    UVinceOnlineSubsystemLive::StaticClass();
}
