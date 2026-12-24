// gives an object a number that is not valid any more once the object is gone.
#pragma once

#include "CoreArray.h"

#include <vector>

class PruningHandles : public CoreObject
{
public:
    PruningHandles();                                   // 829aa548

    // the place in the low half, how often it was used before in the high one.
    u32 Add(void* object);                              // 829aa738
    void Remove(u32 handle);                            // 829aa998
    u32 GetCount() const { return Count; }

private:
    // 829aa658
    void Resize(u32 size);

    std::vector<void*> Objects;                         // 00: without gaps
    u32 Count = 0;                                      // 04
    std::vector<u16> Places;                            // 0c: where the object of a handle lies, ffff for none
    std::vector<u16> Handles;                           // 10: the way back, the free ones come after the used ones
    std::vector<u16> Stamps;                            // 14
    u32 FreeCount = 0;                                  // 18
};

// 82bd3158: the pruners of all scenes, made with the first one.
u32 AddPrunerHandle(void* pruner);                      // 8298c300
void RemovePrunerHandle(u32 handle);                    // 8298c3b8
void FreePrunerHandles();                               // 8298c3d8
