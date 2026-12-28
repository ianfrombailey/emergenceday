// draws that never reach the gpu, counted by why. the component a lost draw belongs to is known only where draws are recorded, so
// the pixel shader is remembered here and the next draw with it says whose it is
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <mutex>

#include "PortGfx.h"
#include "VitaPort.h"

namespace port::vita {

namespace {

constexpr size_t Kinds = size_t(LeftOut::Count);
const char* const Names[Kinds] = {"nothing to draw with or to", "no vertex buffer", "no memory for the target", "no program", "a target that cannot be bound",
                                  "an empty scissor", "past the end of the indices", "vertices more than 65536 apart", "a kind of primitive not drawn here"};
std::atomic<uint32_t> Counts[Kinds];
// the pixel shaders whose lost draws want a name
constexpr uint32_t MostWanted = 8, MostNamed = 48;
struct {
    std::atomic<uint32_t> Shader{0};
    LeftOut Why;
} Wanted[MostWanted];
std::atomic<uint32_t> NumWanted{0};
std::mutex Lock;
uint32_t Named[MostNamed], NumNamed;

}

void LeaveOut(LeftOut why, uint32_t pixelShader)
{
    Counts[size_t(why)].fetch_add(1, std::memory_order_relaxed);
    // (a light's rectangle on nothing of the screen is no loss)
    if (why == LeftOut::EmptyScissor || !pixelShader)
        return;
    const std::lock_guard<std::mutex> guard(Lock);
    for (uint32_t i = 0; i < NumNamed; i++)
        if (Named[i] == pixelShader)
            return;
    if (NumNamed == MostNamed || NumWanted.load(std::memory_order_relaxed) == MostWanted)
        return;
    Named[NumNamed++] = pixelShader;
    for (auto& wanted : Wanted)
        if (!wanted.Shader.load(std::memory_order_relaxed)) {
            wanted.Why = why;
            wanted.Shader.store(pixelShader, std::memory_order_release);
            NumWanted.fetch_add(1, std::memory_order_release);
            break;
        }
}

bool WantsName(uint32_t pixelShader)
{
    if (__builtin_expect(!NumWanted.load(std::memory_order_acquire), 1))
        return false;
    for (const auto& wanted : Wanted)
        if (wanted.Shader.load(std::memory_order_acquire) == pixelShader)
            return true;
    return false;
}

void NameLeftOut(uint32_t pixelShader, uint32_t triangles, const char* whose)
{
    const std::lock_guard<std::mutex> guard(Lock);
    for (auto& wanted : Wanted)
        if (pixelShader && wanted.Shader.load(std::memory_order_relaxed) == pixelShader) {
            Log("draw left out, %s: f%u, %u triangles of %s", Names[size_t(wanted.Why)], unsigned(pixelShader), unsigned(triangles), whose);
            wanted.Shader.store(0, std::memory_order_relaxed);
            NumWanted.fetch_sub(1, std::memory_order_relaxed);
        }
}

void ReportLeftOut()
{
    static uint32_t presents;
    if (++presents % 600)
        return;
    char line[400];
    int at = 0;
    for (size_t i = 0; i < Kinds; i++)
        if (const uint32_t count = Counts[i].exchange(0, std::memory_order_relaxed); count && at < int(sizeof(line)) - 1)
            at += std::snprintf(line + at, sizeof(line) - size_t(at), "%s%s %u", at ? ", " : "", Names[i], unsigned(count));
    Log("draws left out in 600 frames: %s", at ? line : "none");
}

}
