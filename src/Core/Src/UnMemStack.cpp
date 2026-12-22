// the stack of short lived memory.
#include "UnMemStack.h"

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
