// the rad tools memory calls: 32 byte aligned blocks, and one allocation shared by several pointers.
#pragma once

#include "Decomp.h"

using RADMEMALLOC = void* (*)(u32 size);
using RADMEMFREE = void (*)(void* memory);

// 828e6c80
void* RadMalloc(u32 size);
// 828e6d48
void RadFree(void* memory);

// 82aeaf68: adds a block to the next RadPopMalloc; that call stores the block's address in *pointer
void RadPushMalloc(void** pointer, u32 size);
// 82aeb050: the bytes pushed so far
u32 RadPushedSize();
// 82aeb060: allocates size bytes and every pushed block behind them
void* RadPopMalloc(u32 size);

template <class T>
void RadPushMalloc(T*& pointer, u32 size)
{
    RadPushMalloc(reinterpret_cast<void**>(&pointer), size);
}
