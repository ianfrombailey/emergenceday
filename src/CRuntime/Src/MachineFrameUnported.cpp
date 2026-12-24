#include "MachineFrame.h"

#include "Decomp.h"

namespace crt {

FThreadData& GetThreadData()
{
    thread_local FThreadData data{};
    return data;
}
void* CallFunclet(void*, FFrame*, u32, FCatchState*, s32 (*)(FExceptionRecord**)) { NOT_PORTED(0x82951180); }
void UnwindTo(FFrame*, FExceptionRecord*) { NOT_PORTED(0x82ac6f04); }
void ContinueAt(void*, const FContext&) { NOT_PORTED(0x829511dc); }
void GuardedCall(const std::function<void()>&, const std::function<s32(FExceptionRecord**)>&) { NOT_PORTED(0x8294f618); }

}
