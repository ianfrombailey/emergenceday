// the interface the tests of native interfaces use.
#pragma once

#include "CoreTypes.h"

class UObject;

class ITest0002_InterfaceNative {
public:
    virtual UObject* GetUObjectInterfaceTest0002_InterfaceNative() = 0; // 0x00
    virtual void TestNativeFunction(UBOOL bBoolParm) = 0;               // 0x04
    virtual void eventTestInterfaceEvent(UObject* objParam) = 0;        // 0x08
};
