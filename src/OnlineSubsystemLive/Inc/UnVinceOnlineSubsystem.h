// the online subsystem of a second service. it does what the first one does and has no matches of its own.
#pragma once

#include "OnlineSubsystemLiveClasses.h"

class UVinceOnlineSubsystemLive : public UOnlineSubsystemLive { // 0x858 bytes
public:
    DECLARE_CLASS(UVinceOnlineSubsystemLive, UOnlineSubsystemLive, UObject, 0x4, "VinceOnlineSubsystemLive", "Engine")

    virtual INT GetMatchID(const FString& matchName) { return 0; } // 0x1f8, 82790788
    void execGetMatchID(FFrame& Stack, RESULT_DECL);
};

void AutoInitializeRegistrantsVinceOnlineSubsystemLive(INT& lookup);
