// the flags that the game set for pairs of shapes, a hash table by the ids of the two.
#pragma once

#include "CoreArray.h"

struct PairFlagsEntry
{
    u16 Low, High;                                      // 00, 02
    u32 Flags;                                          // 04
};

class PairFlags
{
public:
    PairFlags() = default;
    PairFlags(const PairFlags&) = delete;
    PairFlags& operator=(const PairFlags&) = delete;
    ~PairFlags() { Clear(); }

    void Clear();
    const PairFlagsEntry* Find(u16 a, u16 b) const;
    // a pair that is there already keeps its flags unless overwrite is set.
    void Set(u16 a, u16 b, u32 flags, bool overwrite);
    // the flags of the removed pair go to flags when it is not null.
    bool Remove(u16 a, u16 b, u32* flags);

    u32 Capacity = 0;                                   // 00
    u32 Mask = 0;                                       // 04
    u32 Count = 0;                                      // 08
    u32* Heads = nullptr;                               // 0c
    u32* Next = nullptr;                                // 10
    PairFlagsEntry* Entries = nullptr;                  // 14

private:
    u32 FindIndex(u16 low, u16 high) const;
    void Grow();
    // takes the entry out of the list that starts at the head.
    void Unlink(u32 head, u32 index);
};
