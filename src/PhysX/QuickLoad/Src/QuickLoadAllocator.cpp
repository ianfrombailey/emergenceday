#include "QuickLoadAllocator.h"

#include "FoundationSDK.h"
#include "NxQuickLoad.h"
#include "NxScene.h"

#include <cstdint>

QuickLoadState GQuickLoad;

namespace
{
constexpr const char* QUICKLOAD_FILE = NX_SOURCE_FILE("QuickLoad\\src\\NxQuickLoad.cpp");
// requests of this type are left out, they outlive the mesh.
constexpr int UNTRACKED_TYPE = 0x10e;

size_t AlignUp(size_t value)
{
    const size_t mask = GQuickLoad.Alignment - 1;
    return (value + mask) & ~mask;
}

u8* AlignUp(u8* pointer)
{
    return reinterpret_cast<u8*>(AlignUp(reinterpret_cast<uintptr_t>(pointer)));
}

// memory that only lives while a mesh is loaded.
bool IsTemporary(int type)
{
    return type == 1 || (type >= 0xf1 && type <= 0xf5) || type == 0x114;
}
}

void* QuickLoadPool::Take(size_t size)
{
    if (size > static_cast<size_t>(End - Current))
        return nullptr;
    void* memory = Current;
    Current += size;
    return memory;
}

void QuickLoadState::ReportError(NxErrorCode code, const char* message, int line) const
{
    NxUserOutputStream* output = Sdk ? Sdk->getFoundationSDK().getErrorStream() : nullptr;
    if (output)
        output->reportError(code, message, QUICKLOAD_FILE, line);
}

// 8293c9e8
bool QuickLoadState::ReserveTemporary(u32 size)
{
    if (Temporary.Current > Temporary.Start)
    {
        ReportError(NXE_INTERNAL_ERROR, "Attempting to reallocate temp space while in use.", 0x132);
        return false;
    }
    if (Temporary.Start && size <= static_cast<size_t>(Temporary.End - Temporary.Start))
        return true;
    const size_t blockSize = static_cast<size_t>(size) + Alignment - 1;
    Temporary.Block = static_cast<u8*>(Temporary.Block ? Inner->realloc(Temporary.Block, blockSize) : Inner->malloc(blockSize));
    Temporary.Start = AlignUp(Temporary.Block);
    Temporary.Current = Temporary.Start;
    Temporary.End = Temporary.Block + blockSize;
    return true;
}

// 8293caf8
void QuickLoadState::SetTracking(bool on)
{
    if (!on)
    {
        Tracking = false;
        if (TemporarySize > MaxTemporarySize)
            MaxTemporarySize = TemporarySize;
        return;
    }
    if (Accelerating)
    {
        ReportError(NXE_INTERNAL_ERROR, "Cannot track while accelerating.", 0x156);
        return;
    }
    Tracking = true;
    TemporarySize = 0;
    PersistentSize = 0;
}

// 8293cbd0
bool QuickLoadState::SetAccelerating(bool on, u32 persistentSize, u32 temporarySize, u32 alignment)
{
    if (!on)
    {
        if (Accelerating)
        {
            Accelerating = false;
            Persistent = {};
            Temporary.Current = Temporary.Start;
            Alignment = SavedAlignment;
        }
        return true;
    }
    if (Accelerating)
        return true;
    if (Tracking)
    {
        ReportError(NXE_INTERNAL_ERROR, "Cannot accelerate while tracking.", 0x173);
        return false;
    }
    Persistent.Block = static_cast<u8*>(Inner->malloc(persistentSize));
    Persistent.Start = Persistent.Block;
    Persistent.Current = Persistent.Block;
    Persistent.End = Persistent.Block + persistentSize;
    const bool reserved = ReserveTemporary(temporarySize);
    SavedAlignment = Alignment;
    Alignment = alignment;
    Accelerating = true;
    return reserved;
}

// 8293d670
QuickLoadAllocator::QuickLoadAllocator(NxUserAllocator& inner, u32 alignment) : Inner(&inner)
{
    GQuickLoad = {};
    if (alignment & (alignment - 1))
        GQuickLoad.ReportError(NXE_INVALID_PARAMETER, "Alignment must be a power of two.", 0x39a);
    else
        GQuickLoad.Alignment = alignment;
    GQuickLoad.Inner = &inner;
}

// 8293d058
QuickLoadAllocator::~QuickLoadAllocator()
{
    if (GQuickLoad.Temporary.Block)
        Inner->free(GQuickLoad.Temporary.Block);
    GQuickLoad = {};
}

void* QuickLoadAllocator::Allocate(size_t& size, bool temporary)
{
    if (GQuickLoad.Tracking)
    {
        size = AlignUp(size);
        (temporary ? GQuickLoad.TemporarySize : GQuickLoad.PersistentSize) += static_cast<u32>(size);
    }
    if (!GQuickLoad.Accelerating)
        return nullptr;
    void* memory = (temporary ? GQuickLoad.Temporary : GQuickLoad.Persistent).Take(AlignUp(size));
    if (!memory)
        GQuickLoad.ReportError(NXE_INTERNAL_ERROR, "The memory of a cooked mesh is too small.", __LINE__);
    return memory;
}

// 8293d1a8
void* QuickLoadAllocator::mallocDEBUG(size_t size, const char* file, int line, const char* className, int type)
{
    void* memory = type == UNTRACKED_TYPE ? nullptr : Allocate(size, IsTemporary(type));
    return memory ? memory : Inner->mallocDEBUG(size, file, line, className, type);
}

// 8293d138
void* QuickLoadAllocator::mallocDEBUG(size_t size, const char* file, int line)
{
    void* memory = Allocate(size, false);
    return memory ? memory : Inner->mallocDEBUG(size, file, line);
}

// 8293d330
void* QuickLoadAllocator::malloc(size_t size, int type)
{
    void* memory = type == UNTRACKED_TYPE ? nullptr : Allocate(size, IsTemporary(type));
    return memory ? memory : Inner->malloc(size, type);
}

// 8293d2c0
void* QuickLoadAllocator::malloc(size_t size)
{
    void* memory = Allocate(size, false);
    return memory ? memory : Inner->malloc(size);
}

// 8293d448
void* QuickLoadAllocator::realloc(void* memory, size_t size)
{
    if (GQuickLoad.Tracking)
    {
        size = AlignUp(size);
        GQuickLoad.PersistentSize += static_cast<u32>(size);
        GQuickLoad.ReportError(NXE_DB_WARNING,
            "Reallocation during memory tracking.  Will cause over-allocation in accelerated mode.", 0x441);
    }
    if (GQuickLoad.Accelerating)
    {
        GQuickLoad.ReportError(NXE_DB_WARNING, "Reallocation during acceleration.  Over-allocating.", 0x448);
        // as in the original, the old contents are not copied.
        if (void* taken = GQuickLoad.Persistent.Take(AlignUp(size)))
            return taken;
    }
    return Inner->realloc(memory, size);
}

// 8293d588: the blocks are freed as a whole.
void QuickLoadAllocator::free(void* memory)
{
    if (!GQuickLoad.Persistent.Owns(memory) && !GQuickLoad.Temporary.Owns(memory))
        Inner->free(memory);
}

NxUserAllocator* NxCreateQuickLoadAllocator(NxUserAllocator& allocator, u32 alignment)
{
    return new QuickLoadAllocator(allocator, alignment);
}
