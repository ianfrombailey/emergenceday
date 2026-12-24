#include "CookedHull.h"

#include "NxCooking.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr u32 HULL_VERSION = 5;
constexpr u32 NEIGHBOUR_VERSION = 2;

// 8292a7c8: the header of the inner parts. false never happens, streams do not report errors.
void WritePartHeader(const char (&name)[5], u32 version, bool mismatch, NxStream& stream)
{
    const bool littleEndian = mismatch == NxHostIsBigEndian;
    stream.storeByte('I').storeByte('C').storeByte('E').storeByte(littleEndian);
    for (u32 i = 0; i < 4; ++i)
        stream.storeByte(static_cast<NxU8>(name[i]));
    WriteDword(version, mismatch, stream);
}

// 8292a9f8, 8292aa38: bytes when all values fit.
void WriteShorts(const std::vector<u16>& values, bool mismatch, NxStream& stream)
{
    const u16 highest = values.empty() ? u16(0) : *std::max_element(values.begin(), values.end());
    WriteDword(highest, mismatch, stream);
    for (u16 value : values)
        if (highest > 0xff)
            WriteWord(value, mismatch, stream);
        else
            stream.storeByte(static_cast<NxU8>(value));
}

void WriteLongs(const u32* values, u32 count, bool mismatch, NxStream& stream)
{
    const u32 highest = ComputeMaxIndex(values, count);
    WriteDword(highest, mismatch, stream);
    StoreIndices(highest, count, values, stream, mismatch);
}

// 82925f98: the order of the sizes of the three parts, their signs and two angles.
u16 EncodeNormal(const NxVec3& n)
{
    constexpr NxReal HALF_TURN = 1.570796371f;
    constexpr NxReal ANGLE_SCALE = 124.0f * 0.318309873f;
    const auto angle = [](NxReal sine) {
        return sine > 1.0f ? HALF_TURN : sine < -1.0f ? -HALF_TURN : static_cast<NxReal>(std::asin(static_cast<f64>(sine)));
    };
    const u32 signs = (n.x < 0.0f ? 1 : 0) | (n.y < 0.0f ? 2 : 0) | (n.z < 0.0f ? 4 : 0);
    NxReal a = std::fabs(n.x), b = std::fabs(n.y), c = std::fabs(n.z);
    const u32 order = (a > b ? 1 : 0) | (b > c ? 2 : 0) | (c > a ? 4 : 0);
    if (a > b)
        std::swap(a, b);
    if (b > c)
        std::swap(b, c);
    c = std::min(a, c);
    const NxReal cosine = std::sqrt(1.0f - b * b);
    const u32 first = static_cast<u32>(static_cast<s32>(angle(b) * ANGLE_SCALE));
    const u32 second = static_cast<u32>(static_cast<s32>(angle(c / cosine) * ANGLE_SCALE));
    return static_cast<u16>(second << 11 | first << 6 | signs << 3 | order);
}

void WriteNormals(const std::vector<NxVec3>& normals, bool plain, bool mismatch, NxStream& stream)
{
    if (plain)
        return WriteFloatBuffer(&normals.data()->x, static_cast<u32>(normals.size()) * 3, mismatch, stream);
    for (const NxVec3& n : normals)
        WriteWord(EncodeNormal(n), mismatch, stream);
}
}

bool CookedHull::Save(NxStream& stream, bool plainNormals)
{
    WritePartHeader("CLHL", 0, NxPlatformMismatch(), stream);
    return SaveHull(stream, plainNormals) && SaveNeighbours(stream);
}

// 82929428
bool CookedHull::SaveHull(NxStream& stream, bool plainNormals)
{
    const bool mismatch = NxPlatformMismatch();
    WritePartHeader("CVHL", HULL_VERSION, mismatch, stream);
    if (EdgeVertices.empty())
        ComputeEdges();
    const u32 edgeCount = static_cast<u32>(EdgeVertices.size() / 2);
    for (size_t count : {Vertices.size(), Triangles.size(), size_t(edgeCount), Polygons.size(), Corners.size(), EdgePolygons.size()})
        WriteDword(static_cast<u32>(count), mismatch, stream);
    WriteFloatBuffer(&Vertices.data()->x, static_cast<u32>(Vertices.size()) * 3, mismatch, stream);
    WriteLongs(Triangles.data()->V, static_cast<u32>(Triangles.size()) * 3, mismatch, stream);
    WriteWord(plainNormals, mismatch, stream);
    if (Normals.empty())
        ComputeVertexNormals();
    WriteNormals(Normals, plainNormals, mismatch, stream);
    WriteFloatBuffer(&Center.x, 3, mismatch, stream);

    for (const CookedPolygon& polygon : Polygons)
    {
        WriteWord(polygon.CornerCount, mismatch, stream);
        WriteWord(polygon.Flags, mismatch, stream);
        WriteDword(polygon.FirstCorner, mismatch, stream);
        WriteDword(polygon.FirstCorner * sizeof(u16), mismatch, stream);
        WriteFloatBuffer(&polygon.Normal.x, 3, mismatch, stream);
        WriteFloat(polygon.Distance, mismatch, stream);
        WriteFloat(polygon.Min, mismatch, stream);
        WriteFloat(polygon.Max, mismatch, stream);
    }
    for (u8 corner : Corners)
        stream.storeByte(corner);
    WriteShorts(PolygonEdges, mismatch, stream);
    // the bases of the two offsets of a polygon.
    WriteDword(0, mismatch, stream);
    WriteDword(0, mismatch, stream);

    for (u8 vertex : EdgeVertices)
        stream.storeByte(vertex);
    WriteNormals(EdgeNormals, plainNormals, mismatch, stream);
    std::vector<u16> flags, counts;
    std::vector<u32> offsets;
    for (const HullEdgeFaces& edge : EdgeFaces)
    {
        flags.push_back(edge.Flags);
        counts.push_back(edge.Count);
        offsets.push_back(edge.Offset);
    }
    WriteShorts(flags, mismatch, stream);
    WriteShorts(counts, mismatch, stream);
    WriteLongs(offsets.data(), edgeCount, mismatch, stream);
    stream.storeBuffer(EdgePolygons.data(), static_cast<NxU32>(EdgePolygons.size()));
    return true;
}

// 82929f80
bool CookedHull::SaveNeighbours(NxStream& stream) const
{
    const bool mismatch = NxPlatformMismatch();
    WritePartHeader("VALE", NEIGHBOUR_VERSION, mismatch, stream);
    WriteDword(static_cast<u32>(Around.Counts.size()), mismatch, stream);
    WriteDword(static_cast<u32>(Around.Vertices.size()), mismatch, stream);
    WriteShorts(Around.Counts, mismatch, stream);
    stream.storeBuffer(Around.Vertices.data(), static_cast<NxU32>(Around.Vertices.size()));
    return true;
}

// 82914f10, 82915038
bool CookedHull::SaveSupportMap(const SupportMap& map, NxStream& stream)
{
    const bool mismatch = NxPlatformMismatch();
    WritePartHeader("SUPM", 0, mismatch, stream);
    WritePartHeader("GAUS", 0, mismatch, stream);
    WriteDword(map.Size, mismatch, stream);
    WriteDword(static_cast<u32>(map.Furthest.size()), mismatch, stream);
    stream.storeBuffer(map.Furthest.data(), static_cast<NxU32>(map.Furthest.size()));
    stream.storeBuffer(map.Nearest.data(), static_cast<NxU32>(map.Nearest.size()));
    return true;
}
