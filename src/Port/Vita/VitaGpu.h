// the vitaGL side of the graphics backend. everything here runs on the gpu thread (VitaSubmit.cpp, which is PortGfx.h for
// the game's threads), but for the functions that say otherwise.
#pragma once

#include "PortCensus.h"
#include "PortGfx.h"

namespace port::gfx::gpu {

// on any thread: a texture's record, which MakeTexture gives its name to
Texture NewTexture(const TextureDesc& desc);
// on any thread: the bytes UploadTexture reads
size_t UploadBytes(Texture texture, uint32_t rowBytes, uint32_t height);
// on any thread, one at a time
Shader CreateShader(bool pixel, const void* code);

// on the thread that draws: the draws whose results the game's cpu reads (the visibility exports) or that only feed the
// occlusion test. done there and then; true when the gpu has nothing to do for them.
void BeginExport(void* target, size_t bytes);
void EndExport();
bool OnCpu(const DrawState& state, uint32_t primitive, uint32_t start, uint32_t count);
bool OnCpu(const DrawState& state, uint32_t primitive, const void* indices, uint32_t indexBytes, uint32_t count);
bool OnCpu(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex, uint32_t count, int32_t baseVertex);

void MakeTexture(Texture texture);
void DestroyTexture(Texture texture);
void ForgetBuffer(uint64_t id);
void UploadTexture(Texture texture, uint32_t level, uint32_t slice, const void* data, uint32_t rowBytes, uint32_t width, uint32_t height);
// on any thread
bool TakesCorners(Shader shader);
void SetTexturePage(Texture texture, const TexturePage& page);
// dev aid: microseconds the gpu thread spent in large uploads and in the swap, since the last log line
inline uint32_t GUploadTime, GSwapTime;
// microseconds the gpu thread spent in the swap since boot (the dynamic resolution's gauge of waits on the gpu, VitaSubmit.cpp)
inline uint64_t GSwapTotal;
// the read textures in the level geometry's memory dropped, and that memory given back
void TakeBackPages();
// on the reading thread
uint32_t TakePageRequest(TexturePage* page);
void GivePage(uint32_t request, void* data, size_t bytes);
void Draw(const DrawState& state, uint32_t primitive, uint32_t start, uint32_t count);
// the range of the indices when the writer knew it: Least to Most; Most below Least for not known
struct IndexRange {
    uint32_t Least = 1, Most = 0;
};
// with a known range the indices are 16 bit and Least was taken off them already
void DrawIndexed(const DrawState& state, uint32_t primitive, const void* indices, uint32_t indexBytes, uint32_t count, IndexRange range = {});
bool DrawIndexedBuffer(const DrawState& state, uint32_t primitive, const IndexSource& source, uint32_t startIndex, uint32_t count,
                       int32_t baseVertex);
void Clear(const DrawState& state, uint32_t flags, const int32_t* rect, const float* color, float depth, uint32_t stencil);
void Copy(Texture from, const int32_t* rect, Texture to, uint32_t level, uint32_t slice, int32_t toX, int32_t toY, float scale);
void Blit(Texture from, uint32_t fromLevel, uint32_t fromSlice, Texture to, uint32_t toLevel, uint32_t toSlice, bool linear, float scale);
void DrawDepth(const DrawState& state, Texture distances, float slope, float offset);
void DrawDistances(Texture target, Texture depth, float slope, float offset, float none);
void Present(Texture frontBuffer, uint32_t width, uint32_t height);
// the draw in hand writes every pixel of its colour target: what the target is owed need not be copied back first
extern bool GCoversTarget;
// what the next DrawIndexedBuffer shares with the one before it, when nothing else ran between them (VitaSubmit fills it in from
// what the draw's command carries)
struct DrawShares {
    bool Program = false;  // shaders, layout, state, targets and bools
    bool Textures = false; // textures and samplers
    bool Streams = false;
};
extern DrawShares GShares;
// counted up by VitaSubmit with each draw that brings another render state
extern uint32_t GStateAt;
// the kept block the next DrawIndexedBuffer draws (PortGfx.h), null for any other draw: its Backend words are the backend's, and it
// is the same block only while its buffers, textures and constants are the same
extern KeptDraw* GKept;
// when the vertex and the pixel constants the draws come with last changed, by blocks of 16 registers (VitaSubmit counts), so that a
// program is given only what changed since it was last drawn with
struct ConstantStamps {
    const float* Of = nullptr; // the registers
    uint32_t Last = 0;
    uint32_t Blocks[ConstantRegisters / 16] = {};
};
extern ConstantStamps GConstants[2];
extern uint32_t GConstantStamp;

// the census's counts that are made too often for CENSUS_ADD: plain numbers of one thread (or under one lock), given to the census at
// each present. GPU_TALLY on the gpu thread, WRITER_TALLY under VitaSubmit's lock.
#ifdef EDAY_CENSUS
struct Tally {
    const char *Area, *Name;
    int64_t Value;
    port::census::Node* To;
    Tally* Next;
};
inline Tally *GGpuTallies, *GWriterTallies;
inline void CountTally(Tally*& all, Tally& at, int64_t amount)
{
    if (__builtin_expect(!at.To, 0)) {
        at.To = new port::census::Node(at.Area, at.Name);
        at.Next = all;
        all = &at;
    }
    at.Value += amount;
}
inline void GiveTallies(Tally* all)
{
    for (; all; all = all->Next) {
        if (all->Value)
            port::census::Add(*all->To, all->Value);
        all->Value = 0;
    }
}
// on the gpu thread: the code that set the targets of what comes next, as a place in the program
void CensusCaller(const void* caller);
#define GPU_TALLY(area, name, amount) \
    do { \
        static port::gfx::gpu::Tally tally = {area, name, 0, nullptr, nullptr}; \
        port::gfx::gpu::CountTally(port::gfx::gpu::GGpuTallies, tally, static_cast<int64_t>(amount)); \
    } while (0)
#define WRITER_TALLY(area, name, amount) \
    do { \
        static port::gfx::gpu::Tally tally = {area, name, 0, nullptr, nullptr}; \
        port::gfx::gpu::CountTally(port::gfx::gpu::GWriterTallies, tally, static_cast<int64_t>(amount)); \
    } while (0)
#else
#define GPU_TALLY(area, name, amount) static_cast<void>(0)
#define WRITER_TALLY(area, name, amount) static_cast<void>(0)
#endif

}
