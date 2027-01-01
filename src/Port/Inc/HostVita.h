// what the vita's port files ask of the host layer: thread names for the log, and the game's memory block.
#pragma once

#include <cstddef>
#include <cstdint>

namespace host {

// ties a name to the calling thread for the log. it is copied
void NoteThread(const char* name);
// comes before a thread waits, so that EDAY_WATCH can show the calls that led there
void NoteWait();
// each noted thread's share of a core since the last call, as one line
void LogThreadTimes();
// the calling thread's calls as addresses for addr2line, as one line
void LogOwnCalls(const char* why);
// dev aid: EDAY_WATCH=seconds logs what every noted thread waits for that often
void StartWatch();

// the block all of the game's memory comes from. it is mapped for the gpu whole
void GameBlock(void** base, size_t* size);
// video memory for the game's texture pool, taken the first time it is asked for (null without)
void TextureBlock(void** base, size_t* size);
// the end of that block, kept for the sounds that stay. none with EDAY_SOUND_IN_MAIN, a small block or a share for the targets
size_t SoundBytes();
// video memory the pool leaves for the render targets: the gpu draws into main memory several times slower.
// EDAY_TARGETS_IN_MAIN: none, EDAY_TARGET_BUDGET_MB: another size
size_t TargetBytes();
void ReportMemory(const char* when);
#ifdef EDAY_CENSUS
void LookAtStacks(); // one thread's a call
#endif
// memory of a buffer that is gone but that the gpu reads up to a place in its work: what is freed of it waits until LetGoOfHeld is
// given that place. false when it cannot be held, the gpu is waited for then
bool HoldForGpu(const void* data, size_t bytes, unsigned long long place);
void LetGoOfHeld(unsigned long long done);
bool HasHeldFrees();
void ChopMemory(); // dev aid
// what is free of the game's own memory at this moment, in all its pieces
size_t FreeGameMemory();
// the largest of those pieces
size_t LargestFreeGamePiece();
// a block of it for the gpu, null when no piece is large enough: for what can do without
void* TryGpuBlock(size_t bytes);
// frees the piece kept back for a request that found none: false when it is gone already
bool GiveReserve(size_t bytes);
#ifdef EDAY_CENSUS
// who the calling thread asks for memory for, a name that stays
extern thread_local const char* GMemoryTag;
const char* NameOfCalls(const void* caller, const void* frame); // the census build's
#endif
// free memory of it for the graphics, null when the game may need it
void* LendBlock(size_t size);
void FreeLentBlock(void* block);
void* OverflowBlock(size_t size, size_t alignment);
// set by the graphics: gives back what they borrowed
extern void (*GTakeBackVideo)();
// set by the graphics: textures destroyed so far leave the memory now. not for the gpu's thread
extern void (*GReleaseVideo)();
// set by the engine: a request found no piece of its size, textures give up detail for it. it does nothing on other threads than the game's
extern void (*GMakeRoom)(size_t bytes);

// memory beside the game's block. sounds: contiguous memory that the graphics leave unused, for the cpu alone. skinned vertices:
// memory the cpu does not cache, as the gpu reads them right after a core wrote them and sees nothing of that core's cache.
// null when there is no room (the game's block then), the frees say whether the memory was theirs
void* SoundMemory(size_t bytes);
bool FreeSoundMemory(void* memory);
void* SkinMemory(size_t bytes);
bool FreeSkinMemory(void* memory);
// takes the skinned vertices' block; the graphics map it, then say so
void TakeSkinBlock(void** base, size_t* size);
void SkinBlockReady();
// whether the gpu misses what the cpu cache still holds, found by a test at the start (VitaGfx.cpp TestCache). WriteBack then puts
// a piece of the game's block into the memory: the kernel cleans the cache of what its copy engine is about to read
extern bool GWritesBack;
void CopyByEngine(const void* from, size_t bytes);
inline void WriteBack(const void* from, size_t bytes)
{
    if (GWritesBack)
        CopyByEngine(from, bytes);
}

// memory of it in place of newlib's, when that is full
void* LastResortBlock(size_t size, size_t alignment = 8);
// a small block out of the game's memory, null while that is not made or nearly full (its last 8 MB are for a level's own data)
constexpr size_t MostSmallBytes = 1024;
void* SmallBlock(size_t size);
void StartSmallBlocks();
size_t LastResortSize(void* block); // 0 when it is not one
bool FreeLastResort(void* block);   // true when newlib must leave it alone
unsigned LastResortBlocks();
// whether newlib's heap lacks the bytes (the shader compiler takes its memory there)
bool NewlibWanted(size_t bytes);

}
