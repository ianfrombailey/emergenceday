// the stack of short lived memory.
#include "UnMemStack.h"
#include <algorithm>

FMemStack GMem;
FTaggedMemory* GUnusedChunks;

void FMemStack::Init(INT defaultChunkSize)
{
    DefaultChunkSize = defaultChunkSize;
    TopChunk = nullptr;
    End = nullptr;
    Top = nullptr;
}

void FMemStack::Tick()
{
    while (GUnusedChunks) {
        FTaggedMemory* chunk = GUnusedChunks;
        GUnusedChunks = chunk->Next;
        appFree(chunk);
    }
}

void FMemStack::AllocateNewChunk(INT minSize)
{
    FTaggedMemory* chunk = nullptr;
    for (FTaggedMemory** link = &GUnusedChunks; *link; link = &(*link)->Next)
        if (minSize <= (*link)->DataSize) {
            chunk = *link;
            *link = chunk->Next;
            break;
        }
    if (!chunk) {
        const INT size = std::max<INT>(minSize, DefaultChunkSize - 12);
        chunk = static_cast<FTaggedMemory*>(appMalloc(size + sizeof(FTaggedMemory)));
        chunk->DataSize = size;
    }
    chunk->Next = TopChunk;
    TopChunk = chunk;
    Top = chunk->GetData();
    End = Top + chunk->DataSize;
}

static BYTE* AlignTo8(BYTE* p) { return reinterpret_cast<BYTE*>((reinterpret_cast<uintptr_t>(p) + 7) & ~uintptr_t(7)); }

BYTE* FMemStack::PushBytes(INT size)
{
    BYTE* result = AlignTo8(Top);
    if (End - result < size) {
        AllocateNewChunk(size + 8);
        result = AlignTo8(Top);
    }
    Top = result + size;
    return result;
}

// inlined in FMemMark::Pop
void FMemStack::FreeChunks(FTaggedMemory* newTopChunk)
{
    while (TopChunk != newTopChunk) {
        FTaggedMemory* chunk = TopChunk;
        TopChunk = chunk->Next;
        chunk->Next = GUnusedChunks;
        GUnusedChunks = chunk;
    }
    Top = nullptr;
    End = nullptr;
    if (TopChunk) {
        Top = TopChunk->GetData();
        End = Top + TopChunk->DataSize;
    }
}

// 821b2c58
void FMemMark::Pop()
{
    if (SavedChunk != Mem->TopChunk)
        Mem->FreeChunks(SavedChunk);
    Mem->Top = Top;
}
