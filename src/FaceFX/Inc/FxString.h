// FaceFX's string: a buffer from FxAlloc with its size and the length in use.
#pragma once

#include "FxMemory.h"

namespace OC3Ent {
namespace Face {

class FxArchive;

class FxString {
public:
    FxString() : Data(nullptr), Allocated(0), Length(0) {}
    // 823f6480: room for size characters, empty
    explicit FxString(u32 size);
    // 828e8370: a copy of length characters of str (all of it for -1)
    FxString(const char* str, s32 length = -1);
    // 828e72c0
    FxString(const FxString& other);
    // the block freed
    ~FxString()
    {
        FxFree(Data, Allocated);
        Data = nullptr;
        Length = 0;
        Allocated = 0;
    }
    // 828e7388: a copy swapped in
    FxString& operator=(const FxString& other);
    // 828e73f0 and 828e7478: the same characters
    bool operator==(const FxString& other) const;
    bool operator==(const char* str) const;
    // 823f65a0: the characters, nul ended; an empty string gets a block of 0x10 first
    const char* GetData() const;
    u32 GetLength() const { return Length; }
    // 828e7520: a version word (1), the length, then the characters
    FxArchive& Serialize(FxArchive& archive);

private:
    void Swap(FxString& other);

    friend class FxArchive;

    mutable char* Data;      // 0x00
    mutable u32 Allocated;   // 0x04
    mutable u32 Length;      // 0x08
};

} // namespace Face
} // namespace OC3Ent
