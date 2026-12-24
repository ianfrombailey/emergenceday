// a height field with its own copy of the samples.
#pragma once

#include "NxFoundation.h"
#include "SimHeightField.h"

class LoadedHeightField final : public SimHeightField
{
public:
    LoadedHeightField() = default;                                                  // 82993b18
    LoadedHeightField(const LoadedHeightField&) = delete;
    LoadedHeightField& operator=(const LoadedHeightField&) = delete;
    ~LoadedHeightField() override { FreeSamples(); }                                // 82993eb0

    bool SaveToDesc(NxHeightFieldDesc& desc) const override;                        // 82993a68
    bool LoadFromDesc(const NxHeightFieldDesc& desc) override;                      // 82993f58
    u32 SaveCells(void* buffer, u32 size) const override;                           // 82993ab8
    NxHeightField* GetNxHeightField() const override { return ApiHeightField; }     // 828f87a8
    void SetNxHeightField(NxHeightField* heightField) { ApiHeightField = heightField; }
    u32 GetNbRows() const override { return Rows; }                                 // 828f8ae0
    u32 GetNbColumns() const override { return Columns; }                           // 828f8ad8
    u32 GetFormat() const override { return Format; }                               // 828f87a0
    u32 GetSampleStride() const override { return SampleStride; }                   // 828ee800
    NxReal GetVerticalExtent() const override { return VerticalExtent; }            // 82993b58
    // the value after the extent, which this version uses for the edges.
    NxReal GetThickness() const override { return ConvexEdgeThreshold; }            // 82993b60
    NxReal GetConvexEdgeThreshold() const override { return ConvexEdgeThreshold; }
    u32 GetFlags() const override { return Flags; }                                 // 82a40c78
    const void* GetCells() const override { return Samples; }

private:
    void FreeSamples();

    NxHeightField* ApiHeightField = nullptr;            // 04
    u32 Format = 1;                                     // 10
};
