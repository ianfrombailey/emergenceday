// the types script properties are stored in.
#pragma once

#include "UnNames.h"

class UObject;
struct FFrame;

// the parameters of a native function called from script
#define RESULT_DECL void* const Result
using Native = void (UObject::*)(FFrame& Stack, RESULT_DECL);

struct FScriptDelegate {
    UObject* Object;
    FName FunctionName;
};

struct FScriptInterface {
    UObject* Object;
    void* Interface;
};

struct FScriptMap {
    TArray<BYTE> Pairs;
    INT* Hash;
    INT HashCount;
};
