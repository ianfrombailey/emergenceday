// how the console's c++ runtime finds and runs the handler of an exception. a port uses the runtime of its own compiler,
// this is the reference for the tables the console's compiler wrote.
#pragma once

#include <cstddef>
#include <cstdint>

namespace crt {

using s32 = std::int32_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

constexpr u32 CppExceptionCode = 0xe06d7363;
constexpr u32 ManagedExceptionCode = 0xe0434f4d;
constexpr u32 BreakpointCode = 0x80000003;
constexpr u32 MagicFirst = 0x19930520; // three versions of the tables
constexpr u32 MagicLast = 0x19930522;

struct FTypeDescriptor {
    const void* VTable; // 0x00
    void* Spare;        // 0x04
    char Name[1];       // 0x08, decorated
};
// how a base class lies in an object
struct FMemberOffset {
    s32 Member;       // 0x00
    s32 VirtualTable; // 0x04, below 0 when the base is not a virtual one
    s32 InTable;      // 0x08
};
// a type an exception can be caught as
struct FCatchableType {
    enum : u32 { SimpleType = 1, ByReferenceOnly = 2, HasVirtualBase = 4 };
    u32 Properties;              // 0x00
    const FTypeDescriptor* Type; // 0x04
    FMemberOffset Offset;        // 0x08
    s32 Size;                    // 0x14
    void* CopyConstructor;       // 0x18
};
struct FCatchableTypes {
    s32 Num;
    const FCatchableType* Types[1];
};
enum EQualifier : u32 { Q_Const = 1, Q_Volatile = 2, Q_Reference = 8, Q_InRegistration = 0x80000000 };
struct FThrowInfo {
    u32 Qualifiers;               // 0x00
    void (*Destructor)(void*);    // 0x04
    s32 (*OtherHandler)(...);     // 0x08, for exceptions of a newer compiler
    const FCatchableTypes* Types; // 0x0c
};
struct FExceptionRecord {
    enum : u32 { Unwinding = 0x66, TargetUnwind = 0x20 };
    u32 Code;                   // 0x00
    u32 Flags;                  // 0x04
    FExceptionRecord* Nested;   // 0x08
    void* Address;              // 0x0c
    u32 NumParameters;          // 0x10
    u32 Magic;                  // 0x14
    void* Object;               // 0x18
    const FThrowInfo* ThrowInfo; // 0x1c

    bool IsCpp() const { return Code == CppExceptionCode && NumParameters == 3 && Magic >= MagicFirst && Magic <= MagicLast; }
};

// the tables of a function
struct FUnwindEntry {
    s32 ToState;
    void* Action;
};
struct FHandler {
    u32 Qualifiers;              // 0x00
    const FTypeDescriptor* Type; // 0x04, null or without a name catches everything
    s32 ObjectOffset;            // 0x08, in the frame, 0 when the object has no name
    void* Address;               // 0x0c

    bool CatchesAll() const { return !Type || !Type->Name[0]; }
};
struct FTryBlock {
    s32 TryLow, TryHigh, CatchHigh; // 0x00, the states of the block and of its handlers
    s32 NumHandlers;                // 0x0c
    const FHandler* Handlers;       // 0x10
};
struct FAddressState {
    const char* Address;
    s32 State;
};
struct FFunctionInfo {
    u32 Magic;                    // 0x00
    s32 MaxState;                 // 0x04
    const FUnwindEntry* Unwind;   // 0x08
    u32 NumTryBlocks;             // 0x0c
    const FTryBlock* TryBlocks;   // 0x10
    u32 NumAddresses;             // 0x14
    const FAddressState* Addresses; // 0x18, sorted
};

// an exception object that a handler works with, in a list of the thread
struct FFrameInfo {
    void* Object;                      // 0x00
    void (*Destructor)(void*);         // 0x04
    FFrameInfo* Next;                  // 0x08
};
// what a frame remembers while one of its handlers runs
struct FCatchState {
    s32 State;               // 0x00, -2 for the one that belongs to the address
    struct FFrame* Function; // 0x04
    FFrameInfo* ExceptionInfo; // 0x08
    FCatchState* Outer;      // 0x0c
};
struct FFrame {
    void* Reserved;
    FCatchState* Catch; // 0x04
};
struct FContext {
    u64 Reserved[6];
    u64 ControlAddress;   // 0x30
    u64 FunctionEntry;    // 0x38
    u64 EstablisherFrame; // 0x40
    u64 Registers[319];   // the rest of 0xa40 bytes
};
static_assert(sizeof(FContext) == 0xa40);
struct FDispatcherContext {
    const char* ControlAddress;                   // 0x00
    const char* const* FunctionEntry;             // 0x04, the pointer to the tables lies before the function
    FFrame* EstablisherFrame;                     // 0x08
    FContext* Context;                            // 0x0c
};

// the runtime's own data of a thread
struct FThreadData {
    s32 (*Translator)(u32 code, void* pointers); // 0x74
    FExceptionRecord* CurrentException;          // 0x7c
    FContext* CurrentContext;                    // 0x80
    s32 ProcessingThrow;                         // 0x84
    FContext* CatchContext;                      // 0x8c
    FContext* UnwindContext;                     // 0x90, set while a handler is on its way
    FFrameInfo* FrameInfos;                      // 0x94
    FContext* TranslatorContext;                 // 0xb0
};
FThreadData& GetThreadData();                                                     // 828d3320

enum EDisposition { D_ContinueExecution, D_ContinueSearch, D_NestedException, D_CollidedUnwind };

EDisposition CppFrameHandler(FExceptionRecord* record, FFrame* frame, FContext* context, FDispatcherContext* dispatcher); // 8294f560
s32 UnhandledCppExceptionFilter(FExceptionRecord** pointers);                      // 829510b0
void DestructExceptionObject(FExceptionRecord* record);                           // 829503e0

// for arrays of objects with a constructor or a destructor
void ConstructArray(void* array, std::size_t size, s32 count, void (*constructor)(void*), void (*destructor)(void*)); // 8294f9e8
void DestructArray(void* array, std::size_t size, s32 count, void (*destructor)(void*));                              // 8294fbd8

}
