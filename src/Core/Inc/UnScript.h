// the script interpreter: the frame of running code and the macros natives read their parameters with.
#pragma once

#include <cstring>

#include "CoreClasses.h"
#include "UnOutputDevice.h"

class UProperty;
class UStruct;

// the tokens native code names
enum EExprToken : BYTE {
    EX_DebugInfo = 0x41,
};

// 82be41c0: the natives by token
extern Native GNatives[];
// 82bed20c, 82bed214, 82bed218: the property, address and object of the last variable stepped
extern UProperty* GProperty;
extern BYTE* GPropAddr;
extern UObject* GPropObject;
// 82bed21c: what the last instructions run have noted
enum { RUC_SkippedOptionalParm = 0x01 };
extern DWORD GRuntimeUCFlags;

// script code being run (0x14 bytes)
struct FFrame : FOutputDevice {
    void Serialize(const TCHAR* text, DWORD event) override;

    // runs one expression into result
    void Step(UObject* context, void* result)
    {
        INT b = *Code++;
        (context->*GNatives[b])(*this, result);
    }

    UStruct* Node;   // 0x04
    UObject* Object; // 0x08
    BYTE* Code;      // 0x0c
    BYTE* Locals;    // 0x10
};

// one parameter each, in the order the script passes them
#define P_GET_VALUE(type, var, init) type var = init; Stack.Step(Stack.Object, &var);
#define P_GET_INT(var) P_GET_VALUE(INT, var, 0)
#define P_GET_BYTE(var) P_GET_VALUE(BYTE, var, 0)
#define P_GET_FLOAT(var) P_GET_VALUE(FLOAT, var, 0.f)
#define P_GET_UBOOL(var) P_GET_VALUE(UBOOL, var, 0) var = var != 0;
#define P_GET_STRUCT(type, var) P_GET_VALUE(type, var, {})
#define P_GET_OBJECT(type, var) P_GET_VALUE(type*, var, nullptr)
#define P_GET_NAME(var) P_GET_VALUE(FName, var, {})
#define P_GET_STR(var) FString var; Stack.Step(Stack.Object, &var);

// an optional parameter. it keeps the initial value when the script leaves it out.
#define P_GET_OPTX(type, var, init)                                                                                \
    type var = init;                                                                                               \
    GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;                                                                   \
    Stack.Step(Stack.Object, &var);
#define P_GET_INT_OPTX(var, init) P_GET_OPTX(INT, var, init)
#define P_GET_UBOOL_OPTX(var, init) P_GET_OPTX(UBOOL, var, init) var = var != 0;
#define P_GET_NAME_OPTX(var, init) P_GET_OPTX(FName, var, init)

// a parameter passed by reference: the address the variable left in GPropAddr, else the local
#define P_GET_REF(type, var, init)                                                                                 \
    type var##Temp = init;                                                                                         \
    GPropAddr = nullptr;                                                                                           \
    Stack.Step(Stack.Object, &var##Temp);                                                                          \
    if (GPropObject)                                                                                               \
        GPropObject->NetDirty(GProperty);                                                                          \
    type* var = GPropAddr ? reinterpret_cast<type*>(GPropAddr) : &var##Temp;
#define P_GET_INT_REF(var) P_GET_REF(INT, var, 0)
#define P_GET_BYTE_REF(var) P_GET_REF(BYTE, var, 0)
#define P_GET_FLOAT_REF(var) P_GET_REF(FLOAT, var, 0.f)
#define P_GET_STRUCT_REF(type, var) P_GET_REF(type, var, {})
#define P_GET_STR_REF(var) P_GET_REF(FString, var, FString())
#define P_GET_STRUCT_OPTX_REF(type, var)                                                                           \
    GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;                                                                   \
    P_GET_STRUCT_REF(type, var)

// the jump offset of a short circuit operator: a token, then a 16 bit offset
#define P_GET_SKIP_OFFSET(var)                                                                                     \
    Stack.Code++;                                                                                                  \
    u16 var;                                                                                                       \
    memcpy(&var, Stack.Code, sizeof(var));                                                                         \
    Stack.Code += sizeof(var);

// the end of the parameters, and the debugger's token after it
#define P_FINISH                                                                                                   \
    Stack.Code++;                                                                                                  \
    if (*Stack.Code == EX_DebugInfo)                                                                               \
        Stack.Step(Stack.Object, nullptr);
