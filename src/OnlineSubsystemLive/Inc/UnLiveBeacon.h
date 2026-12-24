// finds games on the local network and answers those who look for them.
#pragma once

#include "UnLiveTasks.h"
#include "UnSocket.h"

class FLiveBeacon { // 0x24 bytes
public:
    FLiveBeacon() = default;
    FLiveBeacon(const FLiveBeacon&) = delete;
    ~FLiveBeacon() { delete Socket; }

    UBOOL Init(INT port);                     // 824a6fb8
    UBOOL Send(const BYTE* data, INT count);  // 824b2860
    INT Receive(BYTE* data, INT size);        // the bytes that were waiting

private:
    sockaddr_in BroadcastAddress{}; // 0x00
    FSocket* Socket = nullptr;      // 0x10
    sockaddr_in ListenAddress{};    // 0x14
};

inline FLiveBeacon* GetBeacon(const UOnlineSubsystemLive* live) { return static_cast<FLiveBeacon*>(live->SysLinkSocket); }
void CloseBeacon(UOnlineSubsystemLive* live);
void TickBeacon(UOnlineSubsystemLive* live, FLOAT deltaTime); // 824a9080
