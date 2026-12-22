#include "PenetrationMap.h"

#include "NxFoundation.h"
#include "OpcodeRay.h"
#include "TriangleMesh.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstring>

namespace
{
enum VoxelCode : u32
{
    CODE_NEW_X = 0x1a,
    CODE_NEW_Y,
    CODE_NEW_Z,
    CODE_NEW_XY,
    CODE_NEW_XZ,
    CODE_NEW_XYZ,
};

// the steps of codes 0 to 19.
constexpr s8 VoxelSteps[CODE_NEW_X][3] = {
    {-1, 0, 0}, {1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}, {0, 0, 1},
    {-1, -1, 0}, {1, 1, 0}, {-1, 1, 0}, {1, -1, 0},
    {0, -1, -1}, {0, 1, 1}, {0, -1, 1}, {0, 1, -1},
    {-1, 0, -1}, {1, 0, 1}, {-1, 0, 1}, {1, 0, -1},
    {-1, -1, -1}, {1, 1, 1}, {-1, -1, 1}, {1, 1, -1},
    {1, -1, -1}, {-1, 1, 1}, {1, -1, 1}, {-1, 1, -1},
};

u32 CoordinateBits(u32 density)
{
    return density <= 0x20 ? 5 : density <= 0x40 ? 6 : density <= 0x80 ? 7 : density <= 0x100 ? 8 : 0;
}

u32 FindCode(const s32 (&step)[3])
{
    for (u32 code = 0; code < CODE_NEW_X; ++code)
        if (step[0] == VoxelSteps[code][0] && step[1] == VoxelSteps[code][1] && step[2] == VoxelSteps[code][2])
            return code;
    const bool x = step[0] != 0, y = step[1] != 0, z = step[2] != 0;
    if (!z && !y && x)
        return CODE_NEW_X;
    if (!z && !x && y)
        return CODE_NEW_Y;
    if (!x && !y && z)
        return CODE_NEW_Z;
    if (x && y && !z)
        return CODE_NEW_XY;
    if (x && !y && z)
        return CODE_NEW_XZ;
    return CODE_NEW_XYZ;
}

// which coordinates follow a code in full, in x, y, z order.
bool HasCoordinate(u32 code, u32 axis)
{
    constexpr u8 masks[] = {1, 2, 4, 3, 5, 7};
    return code >= CODE_NEW_X && masks[code - CODE_NEW_X] >> axis & 1;
}
}

// 82909e40
void VoxelCodec::Compress(IceContainer& voxels, CustomArray& out, u32 density)
{
    const u32 bits = CoordinateBits(density);
    const u32 count = voxels.GetNbEntries();
    out.StoreBits(count, 32);

    IceContainer coordinates[3], keys;
    for (u32 i = 0; i < count; ++i)
    {
        const u32 voxel = voxels.GetEntries()[i];
        const u32 rest = voxel % (density * density);
        const u32 x = rest % density, y = rest / density, z = voxel / (density * density);
        coordinates[0].Add(x);
        coordinates[1].Add(y);
        coordinates[2].Add(z);
        u32 key = 0;
        for (u32 bit = 0; bit < bits; ++bit)
            key |= (z >> bit & 1) << bit * 3 | (y >> bit & 1) << (bit * 3 + 1) | (x >> bit & 1) << (bit * 3 + 2);
        keys.Add(key);
    }
    RadixSort sorter;
    const u32* ranks = sorter.Sort(keys.GetEntries(), count).GetRanks();
    for (u32 i = 0; i < count; ++i)
    {
        s32 current[3], step[3];
        for (u32 axis = 0; axis < 3; ++axis)
        {
            current[axis] = static_cast<s32>(coordinates[axis].GetEntries()[ranks[i]]);
            step[axis] = current[axis] - Previous[axis];
        }
        const u32 code = FindCode(step);
        out.StoreBits(code, 5);
        for (u32 axis = 0; axis < 3; ++axis)
        {
            if (HasCoordinate(code, axis))
                out.StoreBits(static_cast<u32>(current[axis]), bits);
            Previous[axis] = current[axis];
        }
    }
}

// 8290b308
u32 VoxelCodec::Decompress(IceContainer& voxels, CustomArray& in, u32 density)
{
    const u32 bits = CoordinateBits(density);
    const u32 count = in.GetBits(32);
    voxels.Reset();
    for (u32 i = 0; i < count; ++i)
    {
        const u32 code = in.GetBits(5);
        for (u32 axis = 0; axis < 3; ++axis)
        {
            if (code < CODE_NEW_X)
                Previous[axis] += VoxelSteps[code][axis];
            else if (HasCoordinate(code, axis))
                Previous[axis] = static_cast<s32>(in.GetBits(bits));
        }
        const u32 x = static_cast<u32>(Previous[0]), y = static_cast<u32>(Previous[1]), z = static_cast<u32>(Previous[2]);
        voxels.Add((z * density + y) * density + x);
    }
    return count;
}

// 8290e4f0
PenetrationMap::PenetrationMap()
{
    Bounds.min = {FLT_MAX, FLT_MAX, FLT_MAX};
    Bounds.max = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
}

// 82909dd8, deleting destructor 8290dc88
PenetrationMap::~PenetrationMap()
{
    if (Voxels)
        GNxAllocator->free(Voxels);
}

// 8290dd08
bool PenetrationMap::Init(u32 density, const NxBounds3& bounds)
{
    Density = density;
    DensitySquared = density * density;
    NbVoxels = DensitySquared * density;
    NbCells = static_cast<NxReal>(density - 1);
    OneOverNbCells = 1.0f / NbCells;
    Bounds = bounds;
    Center = (Bounds.max + Bounds.min) * 0.5f;
    Extents = (Bounds.max - Bounds.min) * 0.5f;
    Size = Bounds.max - Bounds.min;
    CellsPerUnit = {NbCells / Size.x, NbCells / Size.y, NbCells / Size.z};
    CellSize = Size * (1.0f / NbCells);
    Voxels = static_cast<u32*>(GNxAllocator->malloc(NbVoxels * sizeof(u32), 0x112));
    if (Voxels)
        for (u32 i = 0; i < NbVoxels; ++i)
            Voxels[i] = 0xffffffff;
    return Voxels != nullptr;
}

NxVec3 PenetrationMap::GetPosition(u32 i, u32 j, u32 k) const
{
    return {static_cast<NxReal>(i) * CellSize.x - Extents.x + Center.x, static_cast<NxReal>(j) * CellSize.y - Extents.y + Center.y,
        static_cast<NxReal>(k) * CellSize.z - Extents.z + Center.z};
}

// bit 0 of the corner number is x, bit 1 y, bit 2 z. corners past the grid are -1.
void PenetrationMap::GetCorners(u32 i, u32 j, u32 k, s32 (&corners)[8]) const
{
    const u32 base = DensitySquared * k + Density * j + i;
    for (u32 c = 0; c < 8; ++c)
    {
        const bool past = (c & 1 && i == Density - 1) || (c & 2 && j == Density - 1) || (c & 4 && k == Density - 1);
        corners[c] = past ? -1 : static_cast<s32>(base + (c & 1 ? 1 : 0) + (c & 2 ? Density : 0) + (c & 4 ? DensitySquared : 0));
    }
}

bool PenetrationMap::HasInsideCorner(const s32 (&corners)[8]) const
{
    for (s32 corner : corners)
        if (corner != -1 && !(Voxels[corner] & OUTSIDE))
            return true;
    return false;
}

// 8290e2e0
bool PenetrationMap::MarkEmptyCells()
{
    s32 corners[8];
    for (u32 k = 0; k < Density; ++k)
        for (u32 j = 0; j < Density; ++j)
            for (u32 i = 0; i < Density; ++i)
            {
                GetCorners(i, j, k, corners);
                if (!HasInsideCorner(corners))
                    Voxels[corners[0]] |= EMPTY_CELL;
            }
    return true;
}

// 8290c558
u32 PenetrationMap::FillSurface(const Opcode::Model& model)
{
    Opcode::DistanceQuery query;
    s32 corners[8];
    u32 count = 0;
    for (u32 k = 0; k < Density; ++k)
        for (u32 j = 0; j < Density; ++j)
            for (u32 i = 0; i < Density; ++i)
            {
                GetCorners(i, j, k, corners);
                if (!HasInsideCorner(corners))
                    continue;
                ++count;
                for (u32 c = 0; c < 8; ++c)
                {
                    if (corners[c] == -1 || !(Voxels[corners[c]] & OUTSIDE))
                        continue;
                    query.Query(GetPosition(i + (c & 1), j + (c >> 1 & 1), k + (c >> 2)), &model);
                    Voxels[corners[c]] = query.Triangle | OUTSIDE;
                }
            }
    return count;
}

// 8290c170: casts rays along one axis (0 to 2), in a random direction (3) or in three, and takes the majority.
bool PenetrationMap::IsInside(const TriangleMesh& mesh, const NxVec3& point, int mode)
{
    NxVec3 directions[3];
    u32 count = 1;
    if (mode >= 0 && mode < 3)
        directions[0] = {mode == 0 ? 1.0f : 0.0f, mode == 1 ? 1.0f : 0.0f, mode == 2 ? 1.0f : 0.0f};
    else
    {
        count = mode == 3 ? 1 : 3;
        for (u32 i = 0; i < count; ++i)
        {
            NxVec3& d = directions[i];
            d.x = static_cast<NxReal>(IceRand()) * (1.0f / 32767.0f) - 0.5f;
            d.y = static_cast<NxReal>(IceRand()) * (1.0f / 32767.0f) - 0.5f;
            d.z = static_cast<NxReal>(IceRand()) * (1.0f / 32767.0f) - 0.5f;
            const NxReal squared = d.x * d.x + (d.z * d.z + d.y * d.y);
            if (squared != 0.0f)
                d *= 1.0f / std::sqrt(squared);
        }
    }
    u32 votes = 0;
    for (u32 i = 0; i < count; ++i)
    {
        Opcode::HybridRayCollider collider;
        collider.Culling = false;
        collider.Collide({point, directions[i]}, *mesh.Mesh.CollisionModel);
        if (collider.NbHits & 1)
            ++votes;
    }
    return votes * 2 > count;
}

// 8290bc00: runs of voxels with the same triangle, then one sign bit for each voxel.
bool PenetrationMap::Save(const char* fileName, CustomArray* target) const
{
    VoxelCodec codec;
    u32* triangles = static_cast<u32*>(GNxAllocator->malloc(NbVoxels * sizeof(u32), 1));
    for (u32 i = 0; i < NbVoxels; ++i)
        triangles[i] = Voxels[i] & TRIANGLE_MASK;
    {
        RadixSort sorter;
        const u32* ranks = sorter.Sort(triangles, NbVoxels).GetRanks();
        IceContainer run;
        CustomArray local(0x1000);
        CustomArray& out = target ? *target : local;
        out.Store(static_cast<u8>('P')).Store(static_cast<u8>('M')).Store(static_cast<u8>('A')).Store(static_cast<u8>('P'));
        out.Store(4u).Store(Density);

        u32 expected = 0;
        u32 current = TRIANGLE_MASK;
        const auto storeTriangle = [&] {
            const bool next = current == expected;
            out.StoreBit(next);
            if (!next)
                out.StoreBits(current, 32);
        };
        for (u32 i = 0; i < NbVoxels; ++i)
        {
            const u32 voxel = ranks[i];
            const u32 triangle = triangles[voxel];
            if (triangle == TRIANGLE_MASK)
                continue;
            if (triangle != current)
            {
                if (current != TRIANGLE_MASK)
                {
                    storeTriangle();
                    codec.Compress(run, out, Density);
                    expected = current + 1;
                }
                run.Reset();
                current = triangle;
            }
            run.Add(voxel);
        }
        storeTriangle();
        codec.Compress(run, out, Density);
        out.StoreBit(false);
        out.StoreBits(0xffffffff, 32);
        for (u32 i = 0; i < NbVoxels; ++i)
            out.StoreBit(!(Voxels[i] & OUTSIDE));
        if (fileName)
            out.ExportToDisk(fileName);
    }
    if (triangles)
        GNxAllocator->free(triangles);
    return true;
}

// 8290df50: data of the caller stands after its header. a file is read from its first byte, header included, as on the console.
bool PenetrationMap::Load(const char* fileName, CustomArray* source)
{
    if (fileName && *fileName)
    {
        FILE* file = fopen(fileName, "rb");
        if (!file)
            return false;
        fclose(file);
    }
    else if (fileName)
        return false;

    VoxelCodec codec;
    for (u32 i = 0; i < NbVoxels; ++i)
        Voxels[i] = 0xffffffff;
    CustomArray* in = source;
    if (!in)
    {
        in = new CustomArray(fileName);
        in->SetSize(0);
    }
    for (u32 expected = 0;;)
    {
        const u32 triangle = in->GetBit() ? expected : in->GetBits(32);
        expected = triangle + 1;
        if (triangle == 0xffffffff)
            break;
        IceContainer run;
        const u32 count = codec.Decompress(run, *in, Density);
        for (u32 i = 0; i < count; ++i)
            Voxels[run.GetEntries()[i]] = triangle;
    }
    for (u32 i = 0; i < NbVoxels; ++i)
        if (!in->GetBit())
            Voxels[i] |= OUTSIDE;
    if (!source)
        delete in;
    return true;
}

// 8290ce70: blends the ways from the corners to their triangles. corners inside also decide the sign.
bool PenetrationMap::GetPenetration(u32 i, u32 j, u32 k, const NxVec3& point, NxVec3& out, const NxVec3* normal, const NxMat33* rotation) const
{
    s32 corners[8];
    GetCorners(i, j, k, corners);
    const NxVec3 low = GetPosition(i, j, k);
    const NxVec3 high = {CellSize.x + low.x, CellSize.y + low.y, CellSize.z + low.z};
    const NxReal x = (point.x - low.x) * CellsPerUnit.x;
    const NxReal y = (point.y - low.y) * CellsPerUnit.y;
    const NxReal z = (point.z - low.z) * CellsPerUnit.z;
    NxVec3 inside = {0.0f, 0.0f, 0.0f};
    out = {0.0f, 0.0f, 0.0f};
    for (u32 c = 0; c < 8; ++c)
    {
        if (corners[c] == -1)
            continue;
        const u32 voxel = Voxels[corners[c]];
        const NxVec3 corner = {c & 1 ? high.x : low.x, c & 2 ? high.y : low.y, c & 4 ? high.z : low.z};
        const u32* index = Mesh->Mesh.Triangles[voxel & TRIANGLE_MASK].Vertex;
        const NxVec3& p0 = Mesh->Mesh.Vertices[index[0]];
        const NxVec3& p1 = Mesh->Mesh.Vertices[index[1]];
        const NxVec3& p2 = Mesh->Mesh.Vertices[index[2]];
        NxReal s, t;
        IcePointTriangleSqrDist(corner, p0, p1, p2, &s, &t);
        const NxReal weight = (c & 1 ? x : 1.0f - x) * (c & 2 ? y : 1.0f - y) * (c & 4 ? z : 1.0f - z);
        const NxVec3 way = (p0 * (1.0f - s - t) + (p2 * t + p1 * s) - corner) * weight;
        (voxel & OUTSIDE ? out : inside) += way;
    }
    out += inside;
    const auto dot = [](const NxVec3& a, const NxVec3& b) { return a.y * b.y + (a.x * b.x + a.z * b.z); };
    if (dot(out, inside) < 0.0f)
        return false;
    if (normal)
    {
        const NxVec3 world = rotation ? rotation->Multiply(*normal) : *normal;
        if (dot(world, out) > 0.0f)
            return false;
    }
    return true;
}

// fills the inside voxels. an unknown voxel is tested with rays, then the sphere that touches the mesh around it is on
// the same side.
void PenetrationMap::Sample(const Opcode::Model& model)
{
    enum : u8
    {
        STATE_UNKNOWN,
        STATE_OUTSIDE,
        STATE_INSIDE,
    };
    const s32 last = static_cast<s32>(Density) - 1;
    u8* states = static_cast<u8*>(GNxAllocator->malloc(NbVoxels, 1));
    std::memset(states, STATE_UNKNOWN, NbVoxels);
    Opcode::DistanceQuery query;
    u32 voxel = 0;
    for (s32 k = 0; k <= last; ++k)
        for (s32 j = 0; j <= last; ++j)
            for (s32 i = 0; i <= last; ++i, ++voxel)
            {
                const NxVec3 point = GetPosition(i, j, k);
                if (states[voxel] == STATE_UNKNOWN)
                    states[voxel] = IsInside(*Mesh, point, 3) ? STATE_INSIDE : STATE_OUTSIDE;
                const u8 state = states[voxel];
                query.Query(point, &model);
                if (state == STATE_INSIDE)
                    Voxels[voxel] = query.Triangle;

                const NxReal distance = query.Distance;
                const s32 x = static_cast<s32>(std::ceil(CellsPerUnit.x * distance));
                const s32 y = static_cast<s32>(std::ceil(CellsPerUnit.y * distance));
                const s32 z = static_cast<s32>(std::ceil(CellsPerUnit.z * distance));
                for (s32 c = std::max(k - z, 0); c <= std::min(k + z, last); ++c)
                    for (s32 b = std::max(j - y, 0); b <= std::min(j + y, last); ++b)
                        for (s32 a = std::max(i - x, 0); a <= std::min(i + x, last); ++a)
                        {
                            u8& other = states[(static_cast<u32>(c) * Density + static_cast<u32>(b)) * Density + static_cast<u32>(a)];
                            if (other != STATE_UNKNOWN)
                                continue;
                            const NxVec3 delta = GetPosition(a, b, c) - point;
                            if (delta.Dot(delta) < distance * distance)
                                other = state;
                        }
            }
    GNxAllocator->free(states);
}

// 8290e560
bool PenetrationMap::Create(const TriangleMesh* mesh, u32 density, const char* fileName, CustomArray* data, bool load,
                            NxUserOutputStream* errors)
{
    constexpr const char* FILE_NAME = NX_SOURCE_FILE("Core\\Common\\src\\PenetrationMap.cpp");
    constexpr u32 VERSION = 4;
    const auto fail = [&](NxErrorCode code, const char* message, int line) {
        if (errors)
            errors->reportError(code, message, FILE_NAME, line);
        return false;
    };
    if (!mesh)
        return fail(NXE_INVALID_PARAMETER, "PenetrationMap::Create: no triangle mesh", 0x3e4);
    if (data && load)
    {
        for (const char c : {'P', 'M', 'A', 'P'})
            if (data->GetByte() != static_cast<u8>(c))
                return fail(NXE_INTERNAL_ERROR, "PenetrationMap::Create: the pmap file is invalid (bad header)", 0x3ef);
        if (data->GetDword() != VERSION)
            return fail(NXE_INTERNAL_ERROR, "PenetrationMap::Create: the pmap file is invalid (bad version number)", 0x3f6);
        density = data->GetDword();
    }
    Init(density, mesh->GetBounds());
    Mesh = mesh;
    if (load && Load(fileName, data))
    {
        MarkEmptyCells();
        return true;
    }

    Opcode::MeshInterface meshInterface;
    meshInterface.NbTriangles = mesh->Mesh.NbTriangles;
    meshInterface.NbVertices = mesh->Mesh.NbVertices;
    meshInterface.SetPointers(mesh->Mesh.Triangles, mesh->Mesh.Vertices);
    Opcode::CreateSettings settings;
    settings.Mesh = &meshInterface;
    settings.Quantized = false;
    Opcode::Model model;
    if (!model.Build(settings))
        return fail(NXE_INTERNAL_ERROR, "PenetrationMap::Create: Opcode tree creation failed", 0x442);
    Sample(model);
    FillSurface(model);
    Save(fileName, data);
    MarkEmptyCells();
    return true;
}
