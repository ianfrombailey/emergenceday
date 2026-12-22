// a voxel grid around a triangle mesh. every voxel near or in the mesh knows its nearest triangle.
#pragma once

#include "OpcodeModel.h"

class NxUserOutputStream;
class TriangleMesh;

// packs sets of voxel numbers. neighbours in morton order mostly take 5 bits.
class VoxelCodec
{
public:
    void Compress(IceContainer& voxels, CustomArray& out, u32 density);
    u32 Decompress(IceContainer& voxels, CustomArray& in, u32 density);

private:
    s32 Previous[3] = {-1, -1, -1}; // 82bb4d3c
};

class PenetrationMap
{
public:
    static constexpr u32 OUTSIDE = 0x80000000;
    static constexpr u32 EMPTY_CELL = 0x40000000; // no corner of the cell is inside
    static constexpr u32 TRIANGLE_MASK = 0x3fffffff;

    PenetrationMap();
    PenetrationMap(const PenetrationMap&) = delete;
    PenetrationMap& operator=(const PenetrationMap&) = delete;
    virtual ~PenetrationMap();

    // reads a saved map when load is set, else samples the mesh and saves the result.
    bool Create(const TriangleMesh* mesh, u32 density, const char* fileName, CustomArray* data, bool load, NxUserOutputStream* errors);
    bool Init(u32 density, const NxBounds3& bounds);
    bool Save(const char* fileName, CustomArray* out) const;
    bool Load(const char* fileName, CustomArray* in);
    bool MarkEmptyCells();
    // gives the outside corners of surface cells their triangle, returns the number of surface cells.
    u32 FillSurface(const Opcode::Model& model);
    // the way out of the mesh for a point in cell (i, j, k). false when it points against the normal.
    bool GetPenetration(u32 i, u32 j, u32 k, const NxVec3& point, NxVec3& out, const NxVec3* normal, const NxMat33* rotation) const;

    static bool IsInside(const TriangleMesh& mesh, const NxVec3& point, int mode);

    u32 GetDensity() const { return Density; }
    u32* GetVoxels() { return Voxels; }
    void SetMesh(const TriangleMesh* mesh) { Mesh = mesh; }

private:
    void Sample(const Opcode::Model& model);
    void GetCorners(u32 i, u32 j, u32 k, s32 (&corners)[8]) const;
    bool HasInsideCorner(const s32 (&corners)[8]) const;
    NxVec3 GetPosition(u32 i, u32 j, u32 k) const;

    NxBounds3 Bounds;
    NxVec3 Center;
    NxVec3 Extents;
    NxVec3 Size;
    NxVec3 CellsPerUnit;
    NxVec3 CellSize;
    u32 Density = 0;
    u32 DensitySquared = 0;
    NxReal NbCells = 0.0f;
    NxReal OneOverNbCells = 0.0f;
    u32 NbVoxels = 0;
    u32* Voxels = nullptr;
    const TriangleMesh* Mesh = nullptr;
};
