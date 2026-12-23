// the script interpreter: the frame of running code and the macros natives read their parameters with.
#pragma once

#include <cstring>

#include "CoreClasses.h"
#include "UnOutputDevice.h"

// the calls that PROFILESCRIPT wrote down
struct FScriptCallTracker : TArray<uintptr_t> {
    INT ExpectedBytes = 0x1000000; // 0x0c
    void Reset() { Empty(ExpectedBytes * 11 / 40); }
};
extern FScriptCallTracker* GScriptCallTracker; // 82bf7c84

class UProperty;
class UStruct;

// the tokens native code names
enum EExprToken : BYTE {
    EX_LocalVariable = 0x00, EX_InstanceVariable = 0x01, EX_DefaultVariable = 0x02, EX_Return = 0x04, EX_Switch = 0x05,
    EX_Jump = 0x06, EX_JumpIfNot = 0x07, EX_Stop = 0x08, EX_Assert = 0x09, EX_Case = 0x0a, EX_Nothing = 0x0b,
    EX_LabelTable = 0x0c, EX_GotoLabel = 0x0d, EX_EatReturnValue = 0x0e, EX_Let = 0x0f, EX_DynArrayElement = 0x10, EX_New = 0x11,
    EX_ClassContext = 0x12, EX_MetaCast = 0x13, EX_LetBool = 0x14, EX_EndParmValue = 0x15, EX_EndFunctionParms = 0x16, EX_Self = 0x17, EX_Skip = 0x18,
    EX_Context = 0x19, EX_ArrayElement = 0x1a, EX_VirtualFunction = 0x1b, EX_FinalFunction = 0x1c, EX_IntConst = 0x1d,
    EX_FloatConst = 0x1e, EX_StringConst = 0x1f, EX_ObjectConst = 0x20, EX_NameConst = 0x21, EX_RotationConst = 0x22,
    EX_VectorConst = 0x23, EX_ByteConst = 0x24, EX_IntZero = 0x25, EX_IntOne = 0x26, EX_True = 0x27, EX_False = 0x28,
    EX_NativeParm = 0x29, EX_NoObject = 0x2a, EX_IntConstByte = 0x2c, EX_BoolVariable = 0x2d, EX_DynamicCast = 0x2e,
    EX_Iterator = 0x2f, EX_IteratorPop = 0x30, EX_StructCmpEq = 0x32, EX_StructCmpNe = 0x33, EX_UnicodeStringConst = 0x34,
    EX_StructMember = 0x35, EX_DynArrayLength = 0x36, EX_GlobalFunction = 0x37, EX_PrimitiveCast = 0x38,
    EX_DynArrayInsert = 0x39, EX_ReturnNothing = 0x3a, EX_DynArrayRemove = 0x40, EX_DebugInfo = 0x41, EX_DelegateFunction = 0x42,
    EX_DelegateProperty = 0x43, EX_LetDelegate = 0x44, EX_Conditional = 0x45, EX_DynArrayFind = 0x46, EX_DynArrayFindStruct = 0x47,
    EX_LocalOutVariable = 0x48, EX_DefaultParmValue = 0x49, EX_EmptyParmValue = 0x50, EX_InterfaceContext = 0x51,
    EX_InterfaceCast = 0x52, EX_EndOfScript = 0x53,
    EX_ExtendedNative = 0x60, // 16 tokens with a second byte
    EX_FirstNative = 0x70,
};

// the conversions EX_PrimitiveCast has
enum ECastToken : BYTE {
    CST_InterfaceToString = 0x37,
    CST_InterfaceToBool = 0x38,
    CST_RotatorToVector = 0x39,
    CST_ByteToInt = 0x3a,
    CST_ByteToBool = 0x3b,
    CST_ByteToFloat = 0x3c,
    CST_IntToByte = 0x3d,
    CST_IntToBool = 0x3e,
    CST_IntToFloat = 0x3f,
    CST_BoolToByte = 0x40,
    CST_BoolToInt = 0x41,
    CST_BoolToFloat = 0x42,
    CST_FloatToByte = 0x43,
    CST_FloatToInt = 0x44,
    CST_FloatToBool = 0x45,
    CST_ObjectToInterface = 0x46,
    CST_ObjectToBool = 0x47,
    CST_NameToBool = 0x48,
    CST_StringToByte = 0x49,
    CST_StringToInt = 0x4a,
    CST_StringToBool = 0x4b,
    CST_StringToFloat = 0x4c,
    CST_StringToVector = 0x4d,
    CST_StringToRotator = 0x4e,
    CST_VectorToBool = 0x4f,
    CST_VectorToRotator = 0x50,
    CST_RotatorToBool = 0x51,
    CST_ByteToString = 0x52,
    CST_IntToString = 0x53,
    CST_BoolToString = 0x54,
    CST_FloatToString = 0x55,
    CST_ObjectToString = 0x56,
    CST_NameToString = 0x57,
    CST_VectorToString = 0x58,
    CST_RotatorToString = 0x59,
    CST_StringToName = 0x60,
};

// the offset of the last case of a switch
constexpr WORD NoCase = 0xffff;

// code refers to objects with four bytes, as many as a pointer of the console has: here the place in the object table
// and one, so that jumps stay the same on a 64 bit host
constexpr INT ScriptObjectSize = 4;
inline UObject* ReadScriptObject(const BYTE* code)
{
    INT handle;
    memcpy(&handle, code, sizeof(handle));
    return handle ? UObject::GObjObjects(handle - 1) : nullptr;
}
inline void WriteScriptObject(BYTE* code, const UObject* object)
{
    const INT handle = object ? object->Index + 1 : 0;
    memcpy(code, &handle, sizeof(handle));
}

// how native code finds the function or the class pointer of a name. null when it is not its own.
using NativeLookup = const void* (*)(const char* name);
constexpr INT MaxNativeLookups = 300;
extern NativeLookup GNativeLookups[MaxNativeLookups]; // 82bec5e8

// a function script calls: "int", its class and its name in one. a table ends with an entry without a name.
struct FNativeFunction {
    const char* Name;
    INT Token;
    Native Function;
};
void RegisterNatives(const FNativeFunction* natives);
// a pointer to the function pointer
const void* FindNative(const FNativeFunction* natives, const char* name);

// 82be41c0: the natives by token
constexpr INT MaxNatives = 0x1000;
extern Native GNatives[MaxNatives];
// token -1 is for functions only called by name
BYTE GRegisterNative(INT token, Native function);
BYTE GRegisterCast(INT code, Native function);
// 82bed20c, 82bed214, 82bed218: the property, address and object of the last variable stepped
extern UProperty* GProperty;
extern BYTE* GPropAddr;
extern UObject* GPropObject;
// 82bed21c: what the last instructions run have noted
enum {
    RUC_ArrayLengthMutated = 0x01, // the variable was the length of an array
    RUC_SkippedOptionalParm = 0x02,
};
extern DWORD GRuntimeUCFlags;

// where a parameter passed by reference is
struct FOutParmRec {
    UProperty* Property;
    BYTE* Address;
    FOutParmRec* Next;
};

// script code being run (0x20 bytes, 0x14 is never used)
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
    FFrame* PreviousFrame; // 0x18
    FOutParmRec* OutParms; // 0x1c

    WORD ReadWord()
    {
        WORD value;
        memcpy(&value, Code, sizeof(value));
        Code += sizeof(value);
        return value;
    }
    INT ReadInt()
    {
        INT value;
        memcpy(&value, Code, sizeof(value));
        Code += sizeof(value);
        return value;
    }
    FName ReadName()
    {
        FName value;
        memcpy(&value, Code, sizeof(value));
        Code += sizeof(value);
        return value;
    }
    UObject* ReadObject()
    {
        UObject* object = ReadScriptObject(Code);
        Code += ScriptObjectSize;
        return object;
    }
    UProperty* ReadProperty() { return reinterpret_cast<UProperty*>(ReadObject()); }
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

// an optional parameter passed by reference: null when the script leaves it out
#define P_GET_OPTX_POINTER(type, var)                                                                              \
    type var##Temp = {};                                                                                           \
    GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;                                                                   \
    GPropAddr = nullptr;                                                                                           \
    Stack.Step(Stack.Object, &var##Temp);                                                                          \
    if (GPropObject)                                                                                               \
        GPropObject->NetDirty(GProperty);                                                                          \
    type* var = reinterpret_cast<type*>(GPropAddr);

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
