// port: the console's shader compiler kept in a state it can be put back to (VitaShaderCompiler.h). after an internal error the module
// refuses every text, and loading it anew faults. all it knows is in its data segment, eight words of its thread and the memory it takes.
#include "VitaShaderCompiler.h"

#include <vitashark.h>

#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/shacccg.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <utility>
#include <vector>

#include "VitaPort.h"

namespace port::vita {
namespace {

constexpr uint32_t BlockMark = 0x53434342, HeldMark = 0x53434348;
// (16 bytes, so that what lies behind it is aligned as malloc's memory is)
struct Block {
    Block* Next;
    Block* Last;
    uint32_t Size;
    uint32_t Mark;
};
Block GBlocks = {&GBlocks, &GBlocks, 0, 0};
size_t GTook;
uint32_t GForeign;

struct HeldBlock {
    Block* At;
    size_t Data; // in GHeld.Memory
};
constexpr int ThreadKey = 0x45;
constexpr int ThreadWords = 8;
struct {
    uint8_t* Data = nullptr;
    std::vector<uint8_t> Copy;
    uint32_t Thread[ThreadWords];
    std::vector<HeldBlock> Blocks;
    std::vector<uint8_t> Memory;
} GHeld;

void* Take(unsigned size)
{
    Block* const block = static_cast<Block*>(std::malloc(sizeof(Block) + size));
    if (!block)
        return nullptr;
    *block = {GBlocks.Next, &GBlocks, size, BlockMark};
    block->Next->Last = block;
    GBlocks.Next = block;
    GTook += size;
    return block + 1;
}
void Free(Block* block)
{
    block->Next->Last = block->Last;
    block->Last->Next = block->Next;
    GTook -= block->Size;
    block->Mark = 0;
    std::free(block);
}
void Give(void* memory)
{
    if (!memory)
        return;
    Block* const block = static_cast<Block*>(memory) - 1;
    // (taken before it was held: vitaGL's allocator made it, and it stays)
    if (block->Mark != BlockMark) {
        // (what it had when it was held has to be there again after a reset)
        GForeign += block->Mark != HeldMark;
        return;
    }
    Free(block);
}

SceKernelModuleInfo* FindModule()
{
    static SceKernelModuleInfo info;
    static SceUID ids[256];
    SceSize count = 256;
    if (sceKernelGetModuleList(0xff, ids, &count) < 0)
        return nullptr;
    for (SceSize i = 0; i < count && i < 256; i++) {
        std::memset(&info, 0, sizeof(info));
        info.size = sizeof(info);
        if (sceKernelGetModuleInfo(ids[i], &info) >= 0 && !std::strncmp(info.module_name, "SceShaccCg", sizeof(info.module_name)))
            return &info;
    }
    return nullptr;
}

// a value without uses gives the compiler no place to put it, and it reads through that null place. it goes to the compiler's own
// internal error instead, which is recovered from. the code is written behind the end of its segment, in the same page. only for the
// list (the emulator lets a module's code be written)
void MendCompiler(const SceKernelModuleInfo& module)
{
    constexpr uint32_t SegmentBytes = 0x2fe954, FaultAt = 0x1d0ff4, Behind = 0x2fe960;
    static const uint16_t was[] = {0x9d04, 0xe77c}; // ldr r5, [sp, #16]; b
    static const uint16_t jump[] = {0xf12d, 0xbcb4};
    static const uint16_t code[] = {0x9d04, 0xb10d, 0xf6d2, 0xbac5, 0xf6d2, 0xbacb}; // ldr r5, [sp, #16]; cbz r5; b.w back; b.w to the error
    uint8_t* const base = static_cast<uint8_t*>(module.segments[0].vaddr);
    if (!base || module.segments[0].memsz != SegmentBytes || std::memcmp(base + FaultAt, was, sizeof(was))) {
        Log("shader compiler: another version, its null place is not mended");
        return;
    }
    std::memcpy(base + Behind, code, sizeof(code));
    std::memcpy(base + FaultAt, jump, sizeof(jump));
    Log("shader compiler: its null place is mended");
}

void HoldNow(const SceKernelModuleInfo& module)
{
    GHeld.Data = static_cast<uint8_t*>(module.segments[1].vaddr);
    GHeld.Copy.assign(GHeld.Data, GHeld.Data + module.segments[1].memsz);
    GHeld.Blocks.clear();
    GHeld.Memory.clear();
    for (int i = 0; i < ThreadWords; i++)
        GHeld.Thread[i] = *static_cast<uint32_t*>(sceKernelGetTLSAddr(ThreadKey + i));
    for (Block* block = GBlocks.Next; block != &GBlocks; block = block->Next) {
        const uint8_t* const data = reinterpret_cast<const uint8_t*>(block + 1);
        block->Mark = HeldMark;
        GHeld.Blocks.push_back({block, GHeld.Memory.size()});
        GHeld.Memory.insert(GHeld.Memory.end(), data, data + block->Size);
    }
}

}

bool HoldCompiler()
{
    if (GHeld.Data)
        return true;
    const SceKernelModuleInfo* const module = FindModule();
    if (!module || !sceKernelGetTLSAddr(ThreadKey) || !module->segments[1].vaddr || !module->segments[1].memsz || module->segments[1].memsz > 1024 * 1024) {
        Log("shader compiler: its data was not found, an internal error ends the list");
        return false;
    }
    MendCompiler(*module);
    if (const int result = sceShaccCgSetDefaultAllocator(Take, Give); result < 0) {
        Log("shader compiler: it does not take another allocator (%08x)", unsigned(result));
        return false;
    }
    // as it is before its first shader, so that a trial that fails can be put back. then after one: the first makes it read its own
    // library, and the sdk's extension of it keeps places in that
    HoldNow(*module);
    if (!IsCompilerWell())
        Log("shader compiler: no trial compiles, held as it was before");
    else
        HoldNow(*module);
    Log("shader compiler: held with %u bytes of data and %u blocks of %u KB", unsigned(GHeld.Copy.size()), unsigned(GHeld.Blocks.size()), unsigned(GHeld.Memory.size() / 1024));
    GTook = 0;
    return true;
}

void ResetCompiler()
{
    if (!GHeld.Data)
        return;
    for (Block* block = GBlocks.Next; block != &GBlocks;) {
        Block* const next = block->Next;
        if (block->Mark == BlockMark)
            Free(block);
        block = next;
    }
    for (const HeldBlock& held : GHeld.Blocks)
        std::memcpy(held.At + 1, &GHeld.Memory[held.Data], held.At->Size);
    std::memcpy(GHeld.Data, GHeld.Copy.data(), GHeld.Copy.size());
    for (int i = 0; i < ThreadWords; i++)
        *static_cast<uint32_t*>(sceKernelGetTLSAddr(ThreadKey + i)) = GHeld.Thread[i];
    GTook = 0;
    GCompilerBroken = false;
    if (GForeign) {
        Log("shader compiler: %u blocks from before it was held stay", unsigned(GForeign));
        GForeign = 0;
    }
}

size_t CompilerTook() { return GTook; }

bool IsCompilerWell()
{
    // (what one of them asks for the sdk's extension may not take: the first that a fresh compiler makes is the one to go by)
    static const struct {
        const char* Text;
        shark_type Type;
        shark_opt Level;
    } trials[] = {
        {"void main(float4 v0 : TEXCOORD0, float4 out outColor : COLOR) { outColor = v0; }\n", SHARK_FRAGMENT_SHADER, SHARK_OPT_FAST},
        {"uniform float4 c[2];\nvoid main(float4 v0 : TEXCOORD0, float4 out outColor : COLOR) { outColor = v0 * c[0] + c[1]; }\n", SHARK_FRAGMENT_SHADER, SHARK_OPT_FAST},
        {"uniform float4 c[2];\nvoid main(float4 a0, float4 out o0 : TEXCOORD0, float4 out position : POSITION) { o0 = a0 * c[1]; position = a0 + c[0]; }\n", SHARK_VERTEX_SHADER, SHARK_OPT_FAST},
        {"float4 main() : COLOR { return float4(0.0, 0.0, 0.0, 1.0); }\n", SHARK_FRAGMENT_SHADER, SHARK_OPT_SAFE},
    };
    static int chosen = -1;
    // (with no trial to go by, the next text of the list tells)
    static bool tried;
    if (std::exchange(tried, true) && chosen < 0)
        return true;
    for (int i = std::max(chosen, 0); i < static_cast<int>(std::size(trials)); i++) {
        uint32_t size = 0;
        const bool good = shark_compile_shader_extended(trials[i].Text, &size, trials[i].Type, trials[i].Level, 0, 0, 0) != nullptr && !GCompilerBroken;
        shark_clear_output();
        if (good && chosen < 0)
            Log("shader compiler: trial %d is the one to go by", i);
        if (good)
            chosen = i;
        if (good || chosen >= 0)
            return good;
        ResetCompiler();
    }
    return false;
}

}
