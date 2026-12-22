// the stack of short lived memory that traces put their results in.
#pragma once

#include "UnObjBase.h"

// a block of the stack, the data follows
struct FTaggedMemory {
    FTaggedMemory* Next;
    INT DataSize;
    BYTE* GetData() { return reinterpret_cast<BYTE*>(this + 1); }
};

struct FMemStack {
    BYTE* Top = nullptr;                 // 0x00
    BYTE* End = nullptr;                 // 0x04
    INT DefaultChunkSize = 0;            // 0x08
    FTaggedMemory* TopChunk = nullptr;   // 0x0c

    void FreeChunks(FTaggedMemory* newTopChunk);
};

extern FMemStack GMem;               // 82be3dac
extern FTaggedMemory* GUnusedChunks; // 82bfa310, blocks that wait for use again

// gives back all that was taken from the stack since the mark was made
class FMemMark {
public:
    explicit FMemMark(FMemStack& mem) : Mem(&mem), Top(mem.Top), SavedChunk(mem.TopChunk) {}
    void Pop(); // 821b2c58

private:
    FMemStack* Mem;            // 0x0
    BYTE* Top;                 // 0x4
    FTaggedMemory* SavedChunk; // 0x8
};
