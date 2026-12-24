// the parts of the exception runtime that work on the registers of the console.
#pragma once

#include "ExceptionFrame.h"

#include <functional>

namespace crt {

constexpr u32 FuncletCatch = 0x100;
constexpr u32 FuncletUnwind = 0x103;

// 82951180: runs a part of a function with the function's frame. an exception goes to the filter first
void* CallFunclet(void* code, FFrame* frame, u32 kind, FCatchState* state, s32 (*filter)(FExceptionRecord**));
void UnwindTo(FFrame* target, FExceptionRecord* record);           // RtlUnwind with the registers of now, 8294ff50
[[noreturn]] void ContinueAt(void* address, const FContext& context); // 829511dc: loads all saved registers
void GuardedCall(const std::function<void()>& call, const std::function<s32(FExceptionRecord**)>& filter);

}
