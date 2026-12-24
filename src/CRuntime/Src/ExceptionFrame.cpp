#include "ExceptionFrame.h"

#include "MachineFrame.h"

#include <cstring>
#include <exception>

namespace crt {

s32 (*PreviousExceptionFilter)(FExceptionRecord** pointers); // 82bd2910

[[noreturn]] static void Inconsistent() { std::terminate(); } // 828de4c0

static bool IsValid(const void* pointer) { return pointer != nullptr; } // 829512a0

// 8294f380 and 8294f3b0
static void SetUnwindContext(FContext* context) { GetThreadData().UnwindContext = context; }
static FContext* GetUnwindContext() { return GetThreadData().UnwindContext; }

// 8294ff78: the state of the function at an address
static s32 StateFromAddress(const FFunctionInfo* info, const char* address)
{
    if (!info || !info->NumAddresses || !info->Addresses)
        Inconsistent();
    for (u32 i = 0; i < info->NumAddresses; i++) {
        if (address == info->Addresses[i].Address)
            return info->Addresses[i].State;
        if (address < info->Addresses[i].Address)
            return i ? info->Addresses[i - 1].State : -1;
    }
    return info->Addresses[info->NumAddresses - 1].State;
}
// 82950030
static s32 GetCurrentState(const FFrame*, const FDispatcherContext* dispatcher, const FFunctionInfo* info)
{
    if (info->NumTryBlocks && dispatcher->EstablisherFrame->Catch && dispatcher->EstablisherFrame->Catch->State != -2)
        return dispatcher->EstablisherFrame->Catch->State;
    return StateFromAddress(info, dispatcher->ControlAddress);
}
// 82950070
static void SetState(FFrame* frame, const FDispatcherContext*, const FFunctionInfo* info, s32 state)
{
    if (info->NumTryBlocks && frame->Catch)
        frame->Catch->State = state;
}
// 8294f3d8: a handler runs as a function of its own, the variables are in the frame of the function it belongs to
static FFrame* GetFunctionFrame(FFrame* frame, const FFunctionInfo* info)
{
    return info->NumTryBlocks && frame->Catch ? frame->Catch->Function : frame;
}
// the last block whose handlers have the state
static const FTryBlock* FindCatchBlock(const FFunctionInfo* info, s32 state)
{
    for (u32 i = info->NumTryBlocks; i > 0; i--) {
        const FTryBlock& block = info->TryBlocks[i - 1];
        if (block.TryHigh < state && state <= block.CatchHigh)
            return &block;
    }
    return nullptr;
}
// 8294f400
static bool IsInHandler(const FDispatcherContext* dispatcher, const FFunctionInfo* info)
{
    return FindCatchBlock(info, StateFromAddress(info, dispatcher->ControlAddress)) != nullptr;
}

// 82950334: at the end of a destructor, however it ends
struct FProcessingThrow {
    FProcessingThrow() { GetThreadData().ProcessingThrow++; }
    ~FProcessingThrow()
    {
        if (GetThreadData().ProcessingThrow > 0)
            GetThreadData().ProcessingThrow--;
    }
};
// 82950370, 82950140: an exception that leaves a destructor during an unwind ends the program
static s32 UnwindFilter(FExceptionRecord** pointers)
{
    FThreadData& thread = GetThreadData();
    if ((*pointers)->Code != ManagedExceptionCode) {
        if ((*pointers)->Code != CppExceptionCode)
            return 0;
        thread.ProcessingThrow = 0;
        std::terminate();
    }
    if (thread.ProcessingThrow > 0)
        thread.ProcessingThrow--;
    return 1;
}

// 829501c0: runs the destructors on the way down to a state
static void UnwindToState(FFrame* frame, const FDispatcherContext* dispatcher, const FFunctionInfo* info, s32 target)
{
    s32 state = GetCurrentState(frame, dispatcher, info);
    // states without a destructor are skipped at the target
    s32 last = target;
    while (last != -1 && !info->Unwind[last].Action)
        last = info->Unwind[last].ToState;
    if (state == -1 && last == -1)
        return;

    const FProcessingThrow processing;
    while (state != last) {
        if (state < 0 || state >= info->MaxState)
            Inconsistent();
        const FUnwindEntry& entry = info->Unwind[state];
        state = entry.ToState;
        if (entry.Action) {
            SetState(frame, dispatcher, info, state);
            CallFunclet(entry.Action, frame, FuncletUnwind, nullptr, &UnwindFilter);
        }
    }
    if (state != last)
        Inconsistent();
    SetState(frame, dispatcher, info, target);
}
// 8294f498: down to the state before the block when its handler is left, else all the way
static void UnwindToEmptyState(FFrame* frame, const FDispatcherContext* dispatcher, const FFunctionInfo* info)
{
    s32 target = -1;
    if (info->NumTryBlocks && frame->Catch) {
        frame = frame->Catch->Function;
        if (const FTryBlock* const block = FindCatchBlock(info, StateFromAddress(info, dispatcher->ControlAddress)))
            target = block->TryHigh + 1;
    }
    UnwindToState(frame, dispatcher, info, target);
}

// 8294f830
static FFrameInfo* CreateFrameInfo(FFrameInfo* frameInfo, const FExceptionRecord* record)
{
    frameInfo->Object = nullptr;
    frameInfo->Destructor = nullptr;
    if (record->IsCpp()) {
        frameInfo->Object = record->Object;
        frameInfo->Destructor = record->ThrowInfo->Destructor;
    }
    FThreadData& thread = GetThreadData();
    frameInfo->Next = thread.FrameInfos;
    thread.FrameInfos = frameInfo;
    return frameInfo;
}
// 8294f8e8: no other handler still works with the object
static bool ShouldDestruct(const void* object)
{
    for (const FFrameInfo* info = GetThreadData().FrameInfos; info; info = info->Next)
        if (info->Object == object)
            return false;
    return true;
}
// 8294f940
static void UnlinkFrameInfo(FFrameInfo* frameInfo)
{
    FThreadData& thread = GetThreadData();
    if (!thread.FrameInfos || !frameInfo)
        Inconsistent();
    FFrameInfo** link = &thread.FrameInfos;
    while (*link != frameInfo) {
        link = &(*link)->Next;
        if (!*link)
            Inconsistent();
    }
    *link = frameInfo->Next;
}
void DestructExceptionObject(FExceptionRecord* record)
{
    if (!record || record->Code != CppExceptionCode || !record->ThrowInfo || !record->ThrowInfo->Destructor)
        return;
    // 82950468: an exception from the destructor ends the program
    try {
        record->ThrowInfo->Destructor(record->Object);
    } catch (...) {
        std::terminate();
    }
}

// 82950090
static bool TypeMatches(const FHandler& handler, const FCatchableType& type, const FThrowInfo& info)
{
    if (handler.CatchesAll())
        return true;
    if (handler.Type != type.Type && std::strcmp(handler.Type->Name, type.Type->Name))
        return false;
    if (type.Properties & FCatchableType::ByReferenceOnly && !(handler.Qualifiers & Q_Reference))
        return false;
    if (info.Qualifiers & Q_Const && !(handler.Qualifiers & Q_Const))
        return false;
    return !(info.Qualifiers & Q_Volatile) || handler.Qualifiers & Q_Volatile;
}

// from an object to one of its bases
static char* AdjustPointer(char* object, const FMemberOffset& offset)
{
    char* result = object + offset.Member;
    if (offset.VirtualTable >= 0) {
        const char* const table = *reinterpret_cast<const char* const*>(object + offset.VirtualTable);
        s32 distance;
        std::memcpy(&distance, table + offset.InTable, sizeof(distance));
        result += offset.VirtualTable + distance;
    }
    return result;
}
static char* GetHandlerObject(FFrame* frame, const FHandler& handler)
{
    char* const base = reinterpret_cast<char*>(frame);
    return handler.Qualifiers & Q_InRegistration ? base : base + handler.ObjectOffset;
}
enum EObjectCopy { Copy_Done, Copy_Constructor, Copy_ConstructorVirtualBase };
// 82950560: puts the caught object into the frame, or says which copy constructor does
static EObjectCopy CopyExceptionObject(const FExceptionRecord* record, FFrame* frame, const FHandler& handler, const FCatchableType& type)
{
    if (handler.CatchesAll() || (!handler.ObjectOffset && !(handler.Qualifiers & Q_InRegistration)))
        return Copy_Done;
    char* const dest = GetHandlerObject(frame, handler);
    char* const object = static_cast<char*>(record->Object);
    if (!IsValid(object) || !IsValid(dest))
        Inconsistent();

    if (handler.Qualifiers & Q_Reference) {
        *reinterpret_cast<char**>(dest) = AdjustPointer(object, type.Offset);
    } else if (type.Properties & FCatchableType::SimpleType) {
        std::memcpy(dest, object, type.Size);
        // a thrown pointer becomes one to the base
        char*& pointer = *reinterpret_cast<char**>(dest);
        if (type.Size == sizeof(char*) && pointer)
            pointer = AdjustPointer(pointer, type.Offset);
    } else if (!type.CopyConstructor) {
        std::memcpy(dest, AdjustPointer(object, type.Offset), type.Size);
    } else {
        return type.Properties & FCatchableType::HasVirtualBase ? Copy_ConstructorVirtualBase : Copy_Constructor;
    }
    return Copy_Done;
}
// 829507f0. 829507dc and 82950910: an exception from here ends the program
static void BuildCatchObject(const FExceptionRecord* record, FFrame* frame, const FHandler& handler, const FCatchableType& type) noexcept
{
    const EObjectCopy copy = CopyExceptionObject(record, frame, handler, type);
    if (copy == Copy_Done)
        return;
    char* const dest = GetHandlerObject(frame, handler);
    char* const source = AdjustPointer(static_cast<char*>(record->Object), type.Offset);
    if (copy == Copy_Constructor)
        reinterpret_cast<void (*)(void*, void*)>(type.CopyConstructor)(dest, source);
    else
        reinterpret_cast<void (*)(void*, void*, s32)>(type.CopyConstructor)(dest, source, 1);
}

// 82950490, 8295136c: runs the handler. returns where the function goes on
static void* CallHandler(FExceptionRecord* record, FFrame* frame, FContext* context, void* handler, FCatchState** outer, FFrameInfo* frameInfo)
{
    FThreadData& thread = GetThreadData();
    FExceptionRecord* const oldException = thread.CurrentException;
    FContext* const oldContext = thread.CurrentContext;
    thread.CurrentException = record;
    thread.CurrentContext = context;

    FCatchState state{-2, frame, frameInfo, *outer};
    void* const next = CallFunclet(handler, frame, FuncletCatch, &state, nullptr);

    UnlinkFrameInfo(frameInfo);
    thread.CurrentException = oldException;
    thread.CurrentContext = oldContext;
    if (frameInfo->Object && ShouldDestruct(frameInfo->Object)) {
        DestructExceptionObject(record);
        frameInfo->Object = nullptr;
    }
    return next;
}
// 829512c0: takes the frames between the throw and the handler off the stack
static void UnwindNestedFrames(FFrame* target, FExceptionRecord* record, FContext* context)
{
    FContext saved = *context;
    SetUnwindContext(&saved);
    UnwindTo(target, record);
    *context = saved;
    SetUnwindContext(nullptr);
    record->Flags &= ~2u;
}

// 82950920
static void CatchIt(FExceptionRecord* record, FFrame* frame, FContext* context, const FDispatcherContext* dispatcher, const FFunctionInfo* info,
                    const FHandler& handler, const FCatchableType* type, const FTryBlock& block, FFrame* marker)
{
    FFrame* const functionFrame = GetFunctionFrame(frame, info);
    const bool isNested = IsInHandler(dispatcher, info);
    FCatchState state{-2, frame, nullptr, nullptr};
    if (!isNested)
        frame->Catch = &state;
    if (type)
        BuildCatchObject(record, functionFrame, handler, *type);

    FContext catchContext;
    GetThreadData().CatchContext = &catchContext;
    FFrameInfo frameInfo;
    CreateFrameInfo(&frameInfo, record);
    UnwindNestedFrames(marker ? marker : dispatcher->EstablisherFrame, record, context);
    UnwindToState(functionFrame, dispatcher, info, block.TryLow);
    SetState(frame, dispatcher, info, block.TryHigh + 1);
    if (void* const next = CallHandler(record, functionFrame, context, handler.Address, &frame->Catch, &frameInfo)) {
        if (!isNested)
            frame->Catch = nullptr;
        ContinueAt(next, catchContext);
    }
}

// 8294f6d8: the blocks to look at, those inside the handler that runs now when there is one
static const FTryBlock* GetTryBlocksToCheck(const FFrame*, const FFunctionInfo* info, s32 state, u32& first, u32& end, const FDispatcherContext* dispatcher)
{
    const s32 addressState = StateFromAddress(info, dispatcher->ControlAddress);
    if (!info->NumTryBlocks)
        Inconsistent();
    constexpr u32 none = 0xffffffff;
    first = none;
    end = none;
    const FTryBlock* const outer = FindCatchBlock(info, addressState);
    for (u32 i = 0; i < info->NumTryBlocks; i++) {
        const FTryBlock& block = info->TryBlocks[i];
        if (outer && (block.TryLow <= outer->TryHigh || block.TryHigh > outer->CatchHigh))
            continue;
        if (block.TryLow > state || state > block.TryHigh)
            continue;
        if (first == none)
            first = i;
        end = i + 1;
    }
    if (first == none) {
        first = 0;
        end = 0;
        return nullptr;
    }
    return &info->TryBlocks[first];
}

static EDisposition HandleFrame(FExceptionRecord* record, FFrame* frame, FContext* context, FDispatcherContext* dispatcher, const FFunctionInfo* info,
                                s32 catchDepth, FFrame* marker, bool isRecursive);

// 8294f690, 8294f598: an exception from the translator is looked at from the same frame again
static s32 TranslatorFilter(FExceptionRecord** pointers, FFrame* frame, FContext* context, FDispatcherContext* dispatcher, const FFunctionInfo* info,
                            bool& isHandled)
{
    GetThreadData().TranslatorContext = context;
    HandleFrame(*pointers, frame, context, dispatcher, info, 0, nullptr, true);
    GetThreadData().TranslatorContext = nullptr;
    isHandled = true;
    return 1;
}
// 8294f618
static bool CallTranslator(FExceptionRecord* record, FFrame* frame, FContext* context, FDispatcherContext* dispatcher, const FFunctionInfo* info)
{
    bool isHandled = false;
    FExceptionRecord* pointers[2] = {record, reinterpret_cast<FExceptionRecord*>(context)};
    GuardedCall([&] { GetThreadData().Translator(record->Code, pointers); },
                [&](FExceptionRecord** thrown) { return TranslatorFilter(thrown, frame, context, dispatcher, info, isHandled); });
    return isHandled;
}

// 82950a68: exceptions of the machine are only caught by handlers for everything
static void FindHandlerForForeignException(FExceptionRecord* record, FFrame* frame, FContext* context, FDispatcherContext* dispatcher,
                                           const FFunctionInfo* info, s32 state, s32, FFrame* marker)
{
    if (record->Code == BreakpointCode)
        return;
    if (GetThreadData().Translator && record->Code != ManagedExceptionCode && CallTranslator(record, frame, context, dispatcher, info))
        return;
    if (!info->NumTryBlocks)
        Inconsistent();
    u32 first, end;
    const FTryBlock* block = GetTryBlocksToCheck(frame, info, state, first, end, dispatcher);
    for (; first < end; first++, block++) {
        if (state < block->TryLow || state > block->TryHigh)
            continue;
        const FHandler& last = block->Handlers[block->NumHandlers - 1];
        if (last.CatchesAll())
            CatchIt(record, frame, context, dispatcher, info, last, nullptr, *block, marker);
    }
}

// 82950bd8
static void FindHandler(FExceptionRecord* record, FFrame* frame, FContext* context, FDispatcherContext* dispatcher, const FFunctionInfo* info,
                        bool isRecursive, s32 catchDepth, FFrame* marker)
{
    const s32 state = GetCurrentState(frame, dispatcher, info);
    if (state < -1 || state >= info->MaxState)
        Inconsistent();

    // throw without an object: the exception the running handler works with
    if (record->IsCpp() && !record->ThrowInfo) {
        const FThreadData& thread = GetThreadData();
        if (!thread.CurrentException)
            return;
        record = thread.CurrentException;
        context = thread.CurrentContext;
        if (!IsValid(record) || (record->IsCpp() && !record->ThrowInfo))
            Inconsistent();
    }
    if (!record->IsCpp()) {
        if (info->NumTryBlocks) {
            if (isRecursive)
                std::terminate();
            FindHandlerForForeignException(record, frame, context, dispatcher, info, state, catchDepth, marker);
        }
        return;
    }
    if (!info->NumTryBlocks)
        return;

    u32 first, end;
    const FTryBlock* block = GetTryBlocksToCheck(frame, info, state, first, end, dispatcher);
    const auto findInBlock = [&] {
        const FCatchableTypes& types = *record->ThrowInfo->Types;
        for (s32 i = 0; i < block->NumHandlers; i++)
            for (s32 j = 0; j < types.Num; j++)
                if (TypeMatches(block->Handlers[i], *types.Types[j], *record->ThrowInfo)) {
                    CatchIt(record, frame, context, dispatcher, info, block->Handlers[i], types.Types[j], *block, marker);
                    return;
                }
    };
    for (; first < end; first++, block++)
        if (block->TryLow <= state && state <= block->TryHigh)
            findInBlock();
}

// 82950e98
static EDisposition HandleFrame(FExceptionRecord* record, FFrame* frame, FContext* context, FDispatcherContext* dispatcher, const FFunctionInfo* info,
                                s32 catchDepth, FFrame* marker, bool isRecursive)
{
    if (!(record->Flags & FExceptionRecord::Unwinding)) {
        if (info->NumTryBlocks) {
            if (record->Code == CppExceptionCode && record->NumParameters >= 3 && record->Magic > MagicLast && record->ThrowInfo->OtherHandler)
                return static_cast<EDisposition>(record->ThrowInfo->OtherHandler(record, frame, context, dispatcher, info, catchDepth, marker, isRecursive));
            FindHandler(record, frame, context, dispatcher, info, isRecursive, catchDepth, marker);
        }
        return D_ContinueSearch;
    }
    if (!info->MaxState || catchDepth)
        return D_ContinueSearch;
    if (record->Flags & FExceptionRecord::TargetUnwind && GetUnwindContext()) {
        // the frame of the handler: its registers are kept for the way back
        FThreadData& thread = GetThreadData();
        if (!thread.CatchContext)
            Inconsistent();
        *thread.CatchContext = *context;
        thread.CatchContext->ControlAddress = reinterpret_cast<std::uintptr_t>(dispatcher->ControlAddress);
        thread.CatchContext->FunctionEntry = reinterpret_cast<std::uintptr_t>(dispatcher->FunctionEntry);
        thread.CatchContext->EstablisherFrame = reinterpret_cast<std::uintptr_t>(dispatcher->EstablisherFrame);
        *context = *GetUnwindContext();
        return D_ContinueSearch;
    }
    UnwindToEmptyState(frame, dispatcher, info);
    // a handler that is left by an exception lets go of the one it had
    if (info->NumTryBlocks)
        if (FCatchState* const state = dispatcher->EstablisherFrame->Catch)
            if (FFrameInfo* const frameInfo = state->ExceptionInfo) {
                UnlinkFrameInfo(frameInfo);
                if (ShouldDestruct(frameInfo->Object) && frameInfo->Destructor) {
                    frameInfo->Destructor(frameInfo->Object);
                    frameInfo->Object = nullptr;
                }
                state->ExceptionInfo = nullptr;
            }
    return D_ContinueSearch;
}
EDisposition CppFrameHandler(FExceptionRecord* record, FFrame* frame, FContext* context, FDispatcherContext* dispatcher)
{
    const FFunctionInfo* const info = reinterpret_cast<const FFunctionInfo* const*>(*dispatcher->FunctionEntry)[-1];
    if (info->NumTryBlocks && frame->Catch)
        frame = frame->Catch->Function;
    return HandleFrame(record, frame, context, dispatcher, info, 0, nullptr, false);
}

// 82950398, 82951390: an unwind that meets the frame of an older one goes on where that one was
EDisposition CollidedUnwindHandler(const FExceptionRecord* record, FDispatcherContext* dispatcher, FContext* context)
{
    if (!(record->Flags & FExceptionRecord::Unwinding))
        return D_ContinueSearch;
    dispatcher->Context = context;
    dispatcher->ControlAddress = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(context->ControlAddress));
    dispatcher->FunctionEntry = reinterpret_cast<const char* const*>(static_cast<std::uintptr_t>(context->FunctionEntry));
    dispatcher->EstablisherFrame = reinterpret_cast<FFrame*>(static_cast<std::uintptr_t>(context->EstablisherFrame));
    return D_CollidedUnwind;
}

s32 UnhandledCppExceptionFilter(FExceptionRecord** pointers)
{
    if ((*pointers)->IsCpp())
        std::terminate();
    if (PreviousExceptionFilter && IsValid(reinterpret_cast<const void*>(PreviousExceptionFilter)))
        return PreviousExceptionFilter(pointers);
    return 0;
}

}
