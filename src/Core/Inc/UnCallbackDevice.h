// what is told about events.
#pragma once

#include "UnMath.h"
#include "UnTypes.h"

class UObject;

// told about events by their number. 0x20 is a changed object. (8208aeac)
class FCallbackEventDevice {
public:
    virtual ~FCallbackEventDevice() = default;
    virtual void Send(DWORD type, const TCHAR* text, UObject* object) {}               // 0x04
    virtual void Send(DWORD type, class FViewport* viewport, DWORD message) {}         // 0x08
    virtual void Send(DWORD type, UObject* object) {}                                  // 0x0c
    virtual void Send(DWORD type, class FEdMode* mode) {}                              // 0x10
    virtual void Send(DWORD type, const FVector& position) {}                          // 0x14
    virtual void Send(DWORD type, DWORD flag) {}                                       // 0x18
    virtual void Send(DWORD type) {}                                                   // 0x1c
};
