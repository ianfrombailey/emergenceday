// the allocator of the quick load library. it measures the memory of a mesh, or hands it out of one block.
#pragma once

#include "NxFoundation.h"

class NxPhysicsSDK;

// a block with a fill mark.
struct QuickLoadPool
{
    u8* Block = nullptr;
    u8* Start = nullptr;                // aligned
    u8* Current = nullptr;
    u8* End = nullptr;

    bool Owns(const void* memory) const { return memory >= Block && memory < End; }
    // null when it does not fit.
    void* Take(size_t size);
};

struct QuickLoadState
{
    void SetTracking(bool on);                                                      // 8293caf8
    bool SetAccelerating(bool on, u32 persistentSize, u32 temporarySize, u32 alignment);    // 8293cbd0
    bool ReserveTemporary(u32 size);                                                // 8293c9e8
    void ReportError(NxErrorCode code, const char* message, int line) const;

    bool Tracking = false;              // 82bd2828
    bool Accelerating = false;          // 82bd2829
    u32 PersistentSize = 0;             // 82bd282c
    u32 TemporarySize = 0;              // 82bd2830
    u32 MaxTemporarySize = 0;           // 82bd2834
    QuickLoadPool Temporary;            // 82bd2838
    QuickLoadPool Persistent;           // 82bd2848
    NxPhysicsSDK* Sdk = nullptr;        // 82bd2854
    NxUserAllocator* Inner = nullptr;   // 82bd2858
    u32 Alignment = 4;                  // 82bb5370
    u32 SavedAlignment = 4;             // 82bb5374
};

extern QuickLoadState GQuickLoad;

// 8205a6c8
class QuickLoadAllocator final : public NxUserAllocator
{
public:
    QuickLoadAllocator(NxUserAllocator& inner, u32 alignment);                      // 8293d670
    ~QuickLoadAllocator();                                                          // 8293d058
    QuickLoadAllocator(const QuickLoadAllocator&) = delete;
    QuickLoadAllocator& operator=(const QuickLoadAllocator&) = delete;

    void* mallocDEBUG(size_t size, const char* file, int line) override;
    void* mallocDEBUG(size_t size, const char* file, int line, const char* className, int type) override;
    void* malloc(size_t size, int type) override;
    void* malloc(size_t size) override;
    void* realloc(void* memory, size_t size) override;
    void free(void* memory) override;

private:
    // null when the inner allocator has to serve the request.
    static void* Allocate(size_t& size, bool temporary);

    NxUserAllocator* Inner;             // 04
};
