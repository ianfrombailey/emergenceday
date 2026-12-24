// port, dev aid: census counters named while the game runs, by up to three numbers (a thread, an address, a heap), and
// what the kernel layer tells of threads and waits. nothing is left of it without EDAY_CENSUS.
#pragma once

#include "PortCensus.h"

#ifdef EDAY_CENSUS

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

namespace host {

// (HostKernelVita.cpp) the census's name of the calling thread; it stays valid
const char* CensusThread();
// a wait that blocked the calling thread: for what, the thread that ended it (null: the clock), and the code that waited
void CensusWait(const char* what, const char* endedBy, uint64_t micros, const void* from);
void NoteThread(const char* name);

// counted without a lock (an estimate) where a counter of its own would cost too much; taken by the thread sampler
extern unsigned GCensusNews, GCensusNewBytes, GCensusSections;

}

namespace port::census {

// the same keys give the same counter; the name is written at the first use. null once the table is full
__attribute__((format(printf, 5, 6))) inline Node* Keyed(uintptr_t a, uintptr_t b, uintptr_t c, const char* area, const char* format, ...)
{
    struct Slot {
        std::atomic<Node*> To;
        std::atomic<int> Taken;
        uintptr_t A, B, C;
    };
    constexpr uint32_t Slots = 4096;
    static Slot table[Slots];
    const uint32_t hash = (static_cast<uint32_t>(a) * 2654435761u ^ static_cast<uint32_t>(b) * 2246822519u ^ static_cast<uint32_t>(c) * 3266489917u) >> 7;
    for (uint32_t i = 0; i < 64; i++) {
        Slot& slot = table[(hash + i) % Slots];
        Node* node = slot.To.load(std::memory_order_acquire);
        if (!node) {
            // (taken by another thread that still names it: the next place. two places of one name are one line)
            int free = 0;
            if (!slot.Taken.compare_exchange_strong(free, 1))
                continue;
            char name[160];
            va_list args;
            va_start(args, format);
            std::vsnprintf(name, sizeof(name), format, args);
            va_end(args);
            void* const memory = std::malloc(sizeof(Node));
            char* const kept = static_cast<char*>(std::malloc(std::strlen(name) + 1));
            if (!memory || !kept)
                return nullptr;
            std::strcpy(kept, name);
            slot.A = a;
            slot.B = b;
            slot.C = c;
            node = ::new (memory) Node(area, kept);
            slot.To.store(node, std::memory_order_release);
            return node;
        }
        if (slot.A == a && slot.B == b && slot.C == c)
            return node;
    }
    return nullptr;
}

inline void AddTo(Node* node, int64_t amount)
{
    if (node)
        Add(*node, amount);
}

inline void TimeTo(Node* node, uint64_t micros)
{
    if (node)
        Time(*node, micros);
}

}

#endif
