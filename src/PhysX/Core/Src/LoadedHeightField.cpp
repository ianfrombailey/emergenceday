#include "LoadedHeightField.h"

#include "NxMeshDescs.h"

#include <algorithm>
#include <cstring>

#define HEIGHT_FIELD_FILE NX_SOURCE_FILE("Core\\Common\\src\\HeightField.cpp")

void LoadedHeightField::FreeSamples()
{
    if (Samples)
        GNxAllocator->free(const_cast<void*>(Samples));
    Samples = nullptr;
}

// 82993a68: the samples stay with the field.
bool LoadedHeightField::SaveToDesc(NxHeightFieldDesc& desc) const
{
    desc.nbRows = Rows;
    desc.nbColumns = Columns;
    desc.format = Format;
    desc.sampleStride = SampleStride;
    desc.samples = nullptr;
    desc.verticalExtent = VerticalExtent;
    desc.convexEdgeThreshold = ConvexEdgeThreshold;
    desc.flags = Flags;
    return true;
}

// 82993f58
bool LoadedHeightField::LoadFromDesc(const NxHeightFieldDesc& desc)
{
    if (!desc.isValid())
    {
        NxReportError(NXE_INVALID_PARAMETER, HEIGHT_FIELD_FILE, 0x32, nullptr, "HeightField::load: desc.isValid() failed!");
        return false;
    }
    FreeSamples();
    Rows = desc.nbRows;
    Columns = desc.nbColumns;
    Format = desc.format;
    SampleStride = desc.sampleStride;
    VerticalExtent = desc.verticalExtent;
    ConvexEdgeThreshold = desc.convexEdgeThreshold;
    Flags = desc.flags;

    const u32 size = SampleStride * Rows * Columns;
    void* samples = GNxAllocator->malloc(size, 0);
    if (!samples)
    {
        NxReportError(NXE_OUT_OF_MEMORY, HEIGHT_FIELD_FILE, 0x4a, nullptr, "HeightField::load: NX_ALLOC failed!");
        return false;
    }
    std::memcpy(samples, desc.samples, size);
    Samples = samples;

    MinHeight = NX_MAX_REAL;
    MaxHeight = -NX_MAX_REAL;
    for (u32 i = 0; i < Rows * Columns; ++i)
    {
        const NxReal height = GetSampleHeight(i);
        if (height < MinHeight)
            MinHeight = height;
        if (MaxHeight < height)
            MaxHeight = height;
    }
    return true;
}

// 82993ab8
u32 LoadedHeightField::SaveCells(void* buffer, u32 size) const
{
    const u32 count = std::min(size, SampleStride * Rows * Columns);
    std::memcpy(buffer, Samples, count);
    return count;
}
