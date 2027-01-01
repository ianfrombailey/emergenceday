// what meshes make after loading: the parts the device draws from, and lists that are not in the file.
#include "PortStages.h"
#include "EngineClasses.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>
#if defined(__vita__)
#include "PortIndexOrder.h"
#include "PortSimplify.h"
#endif
#include "UnAnim.h"
#include "UnClass.h"
#include "UnLinker.h"
#include "UnMatrix.h"
#include "UnModel.h"
#include "UnSkeletalMesh.h"
#include "UnStaticMesh.h"
#include "UnTerrain.h"
#include "UnWorld.h"
#include <cmath>

static FVertexStreamComponent Component(const FVertexBuffer& buffer, INT offset, INT stride, EVertexElementType type)
{
    FVertexStreamComponent component;
    component.VertexBuffer = &buffer;
    component.Offset = static_cast<BYTE>(offset);
    component.Stride = static_cast<BYTE>(stride);
    component.Type = static_cast<BYTE>(type);
    return component;
}

void UStaticMesh::PostLoad()
{
    Super::PostLoad();
    if (!HasAnyFlags(RF_ClassDefaultObject))
        for (INT i = 0; i < LODModels.Num(); i++)
            LODModels(i).InitResources(this);
}
#if defined(__vita__)
// the gpu takes a few million triangles a second, and the disc's meshes have one level of detail made for a screen four times the
// size. each element that is large enough gets a thinned index list when its mesh is set up: edges are collapsed onto vertices the
// mesh has, within a distance of 1.5% of its radius, so that the vertex buffer stays as it is. the first load of a chapter
// takes longer for it, once. EDAY_THIN=0: none, EDAY_THIN_ERROR=percent
static struct {
    DWORD Meshes, Elements, Before, After[ThinLevelCount], Micros, Found, MadeHere, Missing, Flat;
} GThinTotals;

// what the thinning gave is kept, a record for each element by what it is made of. the package brings the lists of the levels it was
// made for (`app0:thin.pack`, sorted, with a table in front). a console takes minutes to make a level's, so what the package has not
// is drawn whole there. EDAY_THIN_MAKE=1 (the emulator's setup): it is made and kept on the card, which the next package is made of.
// of both files only the table stays in memory
struct FThinPlace {
    QWORD Key;
    DWORD Offset, Count;
};
static_assert(sizeof(FThinPlace) == 16);
static const char* const ThinPath = "ux0:data/emergenceday/thin-2.bin";
static const char* const ThinPackPath = "app0:thin.pack";
static std::vector<FThinPlace> GThinPack;
static std::unordered_map<QWORD, FThinPlace> GThinCard;
static FILE *GThinPackFile, *GThinCardFile;
static UBOOL GThinPackOrdered; // its lists are in the gpu's order already (THN2)
static void LoadThinKept()
{
    static UBOOL bLoaded;
    if (bLoaded)
        return;
    bLoaded = 1;
    // (EDAY_THIN_NO_PACK=1: as if the package had none)
    GThinPackFile = std::getenv("EDAY_THIN_NO_PACK") ? nullptr : std::fopen(ThinPackPath, "rb");
    if (GThinPackFile) {
        // (whole lists are read: the c library's 1 KB buffer would cut each into many reads)
        std::setvbuf(GThinPackFile, nullptr, _IONBF, 0);
        char mark[4];
        DWORD count;
        if (std::fread(mark, 4, 1, GThinPackFile) == 1 && (!std::memcmp(mark, "THN1", 4) || !std::memcmp(mark, "THN2", 4)) && std::fread(&count, 4, 1, GThinPackFile) == 1 && count < 0x100000) {
            GThinPackOrdered = mark[3] == '2';
            GThinPack.resize(count);
            if (count && std::fread(GThinPack.data(), sizeof(FThinPlace), count, GThinPackFile) != count)
                GThinPack.clear();
        }
    }
    GThinCardFile = std::fopen(ThinPath, "rb");
    if (GThinCardFile) {
        std::setvbuf(GThinCardFile, nullptr, _IONBF, 0);
        std::fseek(GThinCardFile, 0, SEEK_END);
        const DWORD size = static_cast<DWORD>(std::ftell(GThinCardFile));
        for (DWORD at = 0; at + 12 <= size;) {
            FThinPlace place;
            BYTE head[12];
            std::fseek(GThinCardFile, static_cast<long>(at), SEEK_SET);
            if (std::fread(head, 12, 1, GThinCardFile) != 1)
                break;
            std::memcpy(&place.Key, head, 8);
            std::memcpy(&place.Count, head + 8, 4);
            if (place.Count > (size - at - 12) / 2)
                break;
            place.Offset = at + 12;
            GThinCard[place.Key] = place;
            at = place.Offset + place.Count * 2;
        }
    }
    std::fprintf(stderr, "thin levels: %u lists in the package, %u on the card\n", static_cast<unsigned>(GThinPack.size()), static_cast<unsigned>(GThinCard.size()));
}
// a level asks for its lists in about the order they lie in the file, and most are small: they are read through one block
static UBOOL ReadThrough(FILE* file, const char* path, DWORD offset, void* data, DWORD bytes)
{
    constexpr DWORD BlockBytes = 64 * 1024;
    static std::vector<BYTE> block;
    static const char* of; // the file it is a piece of
    static DWORD from, filled;
    if (bytes > BlockBytes / 2)
        return !std::fseek(file, static_cast<long>(offset), SEEK_SET) && std::fread(data, 1, bytes, file) == bytes;
    if (path != of || offset < from || offset + bytes > from + filled) {
        block.resize(BlockBytes);
        of = nullptr;
        if (std::fseek(file, static_cast<long>(offset), SEEK_SET))
            return 0;
        filled = static_cast<DWORD>(std::fread(block.data(), 1, BlockBytes, file));
        from = offset;
        if (filled < bytes)
            return 0;
        of = path;
    }
    std::memcpy(data, &block[offset - from], bytes);
    return 1;
}
static UBOOL FindThinKept(QWORD key, std::vector<WORD>& indices, UBOOL& bOrdered)
{
    bOrdered = 0;
    const auto read = [&indices](FILE*& file, const char* path, const FThinPlace& place) -> UBOOL {
        indices.resize(place.Count);
        if (!place.Count)
            return 1;
        for (INT attempt = 0; attempt < 2; attempt++) {
            if (attempt) {
                // (a suspend takes the open file)
                if (file)
                    std::fclose(file);
                if ((file = std::fopen(path, "rb")))
                    std::setvbuf(file, nullptr, _IONBF, 0);
            }
            if (file && ReadThrough(file, path, place.Offset, indices.data(), place.Count * 2))
                return 1;
        }
        indices.clear();
        return 0;
    };
    const auto found = std::lower_bound(GThinPack.begin(), GThinPack.end(), key, [](const FThinPlace& place, QWORD wanted) { return place.Key < wanted; });
    if (found != GThinPack.end() && found->Key == key && read(GThinPackFile, ThinPackPath, *found)) {
        bOrdered = GThinPackOrdered;
        return 1;
    }
    const auto kept = GThinCard.find(key);
    return kept != GThinCard.end() && read(GThinCardFile, ThinPath, kept->second);
}
static void KeepThin(QWORD key, const std::vector<WORD>& indices)
{
    FILE* const file = std::fopen(ThinPath, "ab");
    if (!file)
        return;
    std::fseek(file, 0, SEEK_END);
    const DWORD count = static_cast<DWORD>(indices.size()), at = static_cast<DWORD>(std::ftell(file));
    const bool good = std::fwrite(&key, 8, 1, file) == 1 && std::fwrite(&count, 4, 1, file) == 1 && (!count || std::fwrite(indices.data(), 2, count, file) == count);
    if (std::fclose(file) || !good)
        return;
    GThinCard[key] = {key, at + 12, count};
    if (!GThinCardFile)
        if ((GThinCardFile = std::fopen(ThinPath, "rb")))
            std::setvbuf(GThinCardFile, nullptr, _IONBF, 0);
}

// steps lie within the bound of a ramp, so every level makes a ramp of them, and a line runs over the stairs where the level changes.
// EDAY_THIN_STAIRS=1: thinned as the others
static UBOOL IsStaircase(const UStaticMesh* mesh)
{
    static const UBOOL bOff = std::getenv("EDAY_THIN_STAIRS") != nullptr;
    const FString name = mesh->GetName();
    const std::string plain(*name, *name + name.Len());
    return !bOff && (plain.find("Stair") != std::string::npos || plain.find("stair") != std::string::npos);
}

static void MakeThinLevels(FStaticMeshRenderData& model, const UStaticMesh* owner)
{
    static const FLOAT percent = std::getenv("EDAY_THIN_ERROR") ? static_cast<FLOAT>(std::atof(std::getenv("EDAY_THIN_ERROR"))) : 1.5f;
    static const UBOOL bOff = std::getenv("EDAY_THIN") && std::atoi(std::getenv("EDAY_THIN")) == 0;
    constexpr INT LeastTriangles = 96, MostVertices = 16000;
    FStaticMeshVertexArray& vertices = model.VertexBuffer.Vertices;
    const FLOAT radius = owner->Bounds.SphereRadius;
    // (a packed array no longer has the layout read below)
    if (bOff || !vertices.Num() || !(radius > 0.f) || model.VertexBuffer.NumTexCoords < 1 || vertices.IsPacked())
        return;
    static const UBOOL bLightOff = std::getenv("EDAY_THIN_LIGHTMAP") && std::atoi(std::getenv("EDAY_THIN_LIGHTMAP")) == 0;
    const INT lightPair = !bLightOff && owner->LightMapCoordinateIndex > 0 && owner->LightMapCoordinateIndex < static_cast<INT>(model.VertexBuffer.NumTexCoords)
                              ? owner->LightMapCoordinateIndex : 0;
    const UBOOL bStairs = IsStaircase(owner);
    LoadThinKept();
    const auto start = std::chrono::steady_clock::now();
    UBOOL bAny = 0;
    for (INT e = 0; e < model.Elements.Num(); e++) {
        FStaticMeshElement& element = model.Elements(e);
        const INT first = element.MinVertexIndex, count = element.MaxVertexIndex - element.MinVertexIndex + 1;
        if (element.NumTriangles < LeastTriangles || count < 3 || count > MostVertices || first < 0 || element.MaxVertexIndex >= vertices.Num()
            || element.FirstIndex < 0 || element.FirstIndex + element.NumTriangles * 3 > model.IndexBuffer.Indices.Num() || FindThinLevel(&element) || FindThinLevel(&element, 1) || FindThinLevel(&element, 2))
            continue;
        // the element's own vertices, counted from its first. the texture coordinates weigh as much as a move across the mesh.
        // the light map's coordinates are a second pair: its pieces lie apart in an atlas, and a face across two of them reads
        // what lies between. EDAY_THIN_LIGHTMAP=0: the first pair alone
        const INT othersEach = lightPair > 0 ? 4 : 2;
        std::vector<FLOAT> places(static_cast<size_t>(count) * 3), others(static_cast<size_t>(count) * othersEach);
        for (INT i = 0; i < count; i++) {
            const FStaticMeshVertex& vertex = vertices(first + i);
            places[i * 3] = vertex.Position.X;
            places[i * 3 + 1] = vertex.Position.Y;
            places[i * 3 + 2] = vertex.Position.Z;
            others[i * othersEach] = vertex.UVs[0].X * radius;
            others[i * othersEach + 1] = vertex.UVs[0].Y * radius;
            if (lightPair > 0) {
                others[i * othersEach + 2] = vertex.UVs[lightPair].X * radius;
                others[i * othersEach + 3] = vertex.UVs[lightPair].Y * radius;
            }
        }
        std::vector<uint32_t> indices(static_cast<size_t>(element.NumTriangles) * 3);
        UBOOL bInside = 1;
        for (size_t i = 0; i < indices.size(); i++) {
            const INT index = model.IndexBuffer.Indices(element.FirstIndex + static_cast<INT>(i)) - first;
            bInside = bInside && index >= 0 && index < count;
            indices[i] = static_cast<uint32_t>(index);
        }
        if (!bInside)
            continue;
        // (by its triangles, its first and last place and the bound: the same element in any level's file)
        QWORD key = 0xcbf29ce484222325ull;
        const auto mix = [&key](const void* data, size_t bytes) {
            for (size_t i = 0; i < bytes; i++)
                key = (key ^ static_cast<const BYTE*>(data)[i]) * 0x100000001b3ull;
        };
        mix(&model.IndexBuffer.Indices(element.FirstIndex), indices.size() * sizeof(WORD));
        mix(places.data(), 12);
        mix(&places[places.size() - 3], 12);
        GThinTotals.Elements++;
        GThinTotals.Before += element.NumTriangles;
        // each level is thinned from the one before it and measured against it: the next ones are 3.3 and 10 times as coarse as the
        // first, and in the last, a few pixels high, faces may cross a seam. EDAY_THIN_LEVELS=n: fewer
        static const INT levels = std::getenv("EDAY_THIN_LEVELS") ? std::min(std::max(std::atoi(std::getenv("EDAY_THIN_LEVELS")), 1), ThinLevelCount) : ThinLevelCount;
        constexpr FLOAT coarser[ThinLevelCount] = {1.f, 3.3333f, 10.f};
        static const UBOOL bMakes = std::getenv("EDAY_THIN_MAKE") != nullptr;
        UBOOL bMade = 0;
        // (the list a level starts from, counted from the element's first vertex)
        std::vector<uint32_t> source = indices;
        for (INT level = 0; level < levels; level++) {
            const FLOAT bound = percent * coarser[level];
            mix(&bound, sizeof(bound));
            // (the last byte counts up when the thinning itself changes, and the number in the file's name with it)
            const BYTE marks[2] = {static_cast<BYTE>(level), static_cast<BYTE>(lightPair > 0 ? 3 : 2)};
            mix(marks, sizeof(marks));
            std::vector<WORD> list;
            UBOOL bOrdered = 0;
            if (FindThinKept(key, list, bOrdered)) {
                GThinTotals.Found++;
            } else if (!bMakes) {
                GThinTotals.Missing++;
                break;
            } else {
                GThinTotals.MadeHere++;
                port::SimplifyMesh mesh;
                mesh.Positions = places.data();
                mesh.Attributes = others.data();
                mesh.AttributeCount = static_cast<uint32_t>(othersEach);
                mesh.AttributeStride = static_cast<uint32_t>(othersEach) * 4;
                mesh.VertexCount = static_cast<uint32_t>(count);
                mesh.Indices = source.data();
                mesh.IndexCount = static_cast<uint32_t>(source.size());
                // (a mesh with baked light keeps its seams in every level: across one, a face reads the atlas between two pieces)
                mesh.CrossSeams = level == ThinLevelCount - 1 && lightPair <= 0;
                const FLOAT distance = radius * bound * 0.01f;
                const std::vector<uint32_t> thin = port::SimplifyWithin(mesh, distance);
                // (worth another draw list entry only when a quarter of it went)
                if (thin.size() >= 3 && thin.size() * 4 <= source.size() * 3)
                    for (const uint32_t index : thin)
                        list.push_back(static_cast<WORD>(index + static_cast<uint32_t>(first)));
                KeepThin(key, list);
            }
            if (list.empty()) {
                GThinTotals.After[level] += static_cast<DWORD>(source.size() / 3);
                continue;
            }
            const INT firstIndex = model.IndexBuffer.Indices.Num();
            for (const WORD index : list)
                model.IndexBuffer.Indices.AddItem(index);
            element.Thin[level] = {firstIndex, static_cast<INT>(list.size() / 3), bOrdered, bStairs};
            GThinTotals.Flat += bStairs;
            GThinTotals.After[level] += static_cast<DWORD>(list.size() / 3);
            bMade = 1;
            source.resize(list.size());
            for (size_t i = 0; i < list.size(); i++)
                source[i] = static_cast<uint32_t>(list[i]) - static_cast<uint32_t>(first);
        }
        bAny = bAny || bMade;
    }
    // (the list grew by single indices: the room it took ahead would stay with the mesh)
    if (bAny)
        model.IndexBuffer.Indices.Shrink();
    GThinTotals.Micros += static_cast<DWORD>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
    GThinTotals.Meshes++;
    if (GThinTotals.Meshes % 50 == 0)
        std::fprintf(stderr, "thin levels so far: %u of stairs passed over, %u meshes (%u lists found, %u made here, %u elements whole as the package has none), %u elements tried, %u triangles to %u, then %u, then %u, %u ms\n", static_cast<unsigned>(GThinTotals.Flat), static_cast<unsigned>(GThinTotals.Meshes),
                     static_cast<unsigned>(GThinTotals.Found), static_cast<unsigned>(GThinTotals.MadeHere), static_cast<unsigned>(GThinTotals.Missing),
                     static_cast<unsigned>(GThinTotals.Elements), static_cast<unsigned>(GThinTotals.Before), static_cast<unsigned>(GThinTotals.After[0]),
                     static_cast<unsigned>(GThinTotals.After[1]), static_cast<unsigned>(GThinTotals.After[2]), static_cast<unsigned>(GThinTotals.Micros / 1000));
}

// the gpu's vertex stage meets a vertex again for every triangle that names it unless it was named a moment ago. the lists of
// each element, and of its thinned level, are put in an order that names the same vertices again soon.
// EDAY_KEEP_INDEX_ORDER=1: the disc's order
static struct {
    DWORD Lists, Found, Indices, MissesBefore, MissesAfter, Micros;
} GOrderTotals;
static void OrderIndexLists(FStaticMeshRenderData& model)
{
    static const UBOOL bOff = std::getenv("EDAY_KEEP_INDEX_ORDER") != nullptr;
    // dev aid (EDAY_COUNT_MISSES=1): what the order gains. the counting takes time of its own at every load
    static const UBOOL bCounts = std::getenv("EDAY_COUNT_MISSES") != nullptr;
    TArray<WORD>& indices = model.IndexBuffer.Indices;
    if (bOff || !indices.Num())
        return;
    const auto start = std::chrono::steady_clock::now();
    const auto order = [&](INT firstIndex, INT triangles, INT firstVertex, INT lastVertex) {
        if (triangles < 8 || firstIndex < 0 || firstIndex + triangles * 3 > indices.Num() || firstVertex < 0 || lastVertex < firstVertex)
            return;
        WORD* const list = &indices(firstIndex);
        const DWORD count = static_cast<DWORD>(triangles) * 3;
        if (bCounts)
            GOrderTotals.MissesBefore += port::VertexCacheMisses(list, count);
        GOrderTotals.Lists++;
        GOrderTotals.Indices += count;
        // (a long list's order is in the package, by what the list holds: working it out takes milliseconds)
        QWORD key = 0x9ae16a3b2f90404full;
        std::vector<WORD> kept;
        const UBOOL bLong = triangles >= 128;
        if (bLong) {
            LoadThinKept();
            for (DWORD i = 0; i < count; i++)
                key = (key ^ list[i]) * 0x100000001b3ull;
            UBOOL bOrdered;
            if (FindThinKept(key, kept, bOrdered) && kept.size() == count) {
                const auto [low, high] = std::minmax_element(kept.begin(), kept.end());
                if (*low >= firstVertex && *high <= lastVertex) {
                    std::memcpy(list, kept.data(), count * sizeof(WORD));
                    GOrderTotals.Found++;
                    if (bCounts)
                        GOrderTotals.MissesAfter += port::VertexCacheMisses(list, count);
                    return;
                }
            }
        }
        port::OrderForVertexCache(list, count, static_cast<DWORD>(firstVertex), static_cast<DWORD>(lastVertex - firstVertex + 1));
        static const UBOOL bMakes = std::getenv("EDAY_THIN_MAKE") != nullptr;
        if (bLong && bMakes)
            KeepThin(key, std::vector<WORD>(list, list + count));
        if (bCounts)
            GOrderTotals.MissesAfter += port::VertexCacheMisses(list, count);
    };
    for (INT e = 0; e < model.Elements.Num(); e++) {
        const FStaticMeshElement& element = model.Elements(e);
        order(element.FirstIndex, element.NumTriangles, element.MinVertexIndex, element.MaxVertexIndex);
        for (INT level = 0; level < ThinLevelCount; level++)
            if (const FThinLevel* const thin = FindThinLevel(&element, level); thin && !thin->bOrdered)
                order(thin->FirstIndex, thin->NumTriangles, element.MinVertexIndex, element.MaxVertexIndex);
    }
    GOrderTotals.Micros += static_cast<DWORD>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
    static DWORD meshes;
    if (++meshes % 50 == 0)
        std::fprintf(stderr, "index order so far: %u lists (%u from the package), %u indices, vertices brought in %u before and %u after (16 remembered), %u ms\n",
                     static_cast<unsigned>(GOrderTotals.Lists), static_cast<unsigned>(GOrderTotals.Found), static_cast<unsigned>(GOrderTotals.Indices), static_cast<unsigned>(GOrderTotals.MissesBefore),
                     static_cast<unsigned>(GOrderTotals.MissesAfter), static_cast<unsigned>(GOrderTotals.Micros / 1000));
}

// a vertex on the disc is 36 bytes with one pair of texture coordinates and 44 with two: a float for shadow volumes the game
// does not make, and two floats for every pair. packed here once after loading: the float goes, and a pair whose values all lie
// within the range becomes two half floats (a step of 1/1024 at most below 2, 1/512 below 4). a pair with larger values (a
// surface tiled many times) stays as floats. EDAY_VERTEX_FLOATS=1: as on the disc, EDAY_PACK_UV_RANGE=n: the range (4)
static struct {
    DWORD Meshes, BytesBefore, BytesAfter, HalfPairs, FloatPairs, Kept, Micros;
} GPackTotals;
static WORD HalfFromFloat(FLOAT value)
{
    DWORD bits;
    std::memcpy(&bits, &value, sizeof(bits));
    const DWORD sign = bits >> 16 & 0x8000;
    const INT exponent = static_cast<INT>(bits >> 23 & 0xff) - 112;
    DWORD mantissa = (bits & 0x7fffff) | 0x800000;
    if (exponent >= 31)
        return static_cast<WORD>(sign | 0x7bff);
    if (exponent <= 0) {
        if (exponent < -10)
            return static_cast<WORD>(sign);
        // (below the smallest whole number: rounded to the nearest step)
        const INT shift = 14 - exponent;
        return static_cast<WORD>(sign | ((mantissa + (1u << (shift - 1))) >> shift));
    }
    // rounded to the nearest; a carry out of the mantissa runs into the exponent, which is the next number up
    return static_cast<WORD>(sign | ((static_cast<DWORD>(exponent) << 10 | (mantissa >> 13 & 0x3ff)) + (mantissa >> 12 & 1)));
}
static void PackVertices(FStaticMeshVertexBuffer& buffer)
{
    static const UBOOL bOff = std::getenv("EDAY_VERTEX_FLOATS") != nullptr;
    static const FLOAT range = std::getenv("EDAY_PACK_UV_RANGE") ? static_cast<FLOAT>(std::atof(std::getenv("EDAY_PACK_UV_RANGE"))) : 4.f;
    FStaticMeshVertexArray& vertices = buffer.Vertices;
    const INT count = vertices.Num(), pairs = buffer.NumTexCoords, oldStride = buffer.Stride;
    constexpr INT oldTangents = 0x10, oldPairs = 0x1c, newTangents = 0xc, newPairs = 0x18;
    // (the float is needed where shadow volumes are made, and a layout that is not the disc's is left alone)
    if (bOff || NeedsShadowVolumes() || vertices.IsPacked() || !count || pairs < 0 || pairs > MAX_TEXCOORDS || oldStride != oldPairs + pairs * 8
        || vertices.GetStride() != oldStride) {
        GPackTotals.Kept += !bOff && count > 0;
        return;
    }
    const auto start = std::chrono::steady_clock::now();
    const BYTE* const from = vertices.GetData();
    BYTE halfPairs = 0, offsets[MAX_TEXCOORDS] = {};
    INT newStride = newPairs;
    for (INT pair = 0; pair < pairs; pair++) {
        UBOOL bWithin = 1;
        for (INT i = 0; i < count && bWithin; i++) {
            FLOAT uv[2];
            std::memcpy(uv, from + i * oldStride + oldPairs + pair * 8, sizeof(uv));
            // (written so that a value that is not a number fails)
            bWithin = std::fabs(uv[0]) <= range && std::fabs(uv[1]) <= range;
        }
        offsets[pair] = static_cast<BYTE>(newStride);
        if (bWithin)
            halfPairs |= static_cast<BYTE>(1 << pair);
        newStride += bWithin ? 4 : 8;
        (bWithin ? GPackTotals.HalfPairs : GPackTotals.FloatPairs)++;
    }
    BYTE* const packed = static_cast<BYTE*>(GMalloc->PhysicalAlloc(count * newStride, 1));
    if (!packed) {
        GPackTotals.Kept++;
        return;
    }
    for (INT i = 0; i < count; i++) {
        const BYTE* const in = from + i * oldStride;
        BYTE* const out = packed + i * newStride;
        std::memcpy(out, in, 12);
        std::memcpy(out + newTangents, in + oldTangents, 12);
        for (INT pair = 0; pair < pairs; pair++) {
            const BYTE* const uvIn = in + oldPairs + pair * 8;
            if (halfPairs >> pair & 1) {
                FLOAT uv[2];
                std::memcpy(uv, uvIn, sizeof(uv));
                const WORD halves[2] = {HalfFromFloat(uv[0]), HalfFromFloat(uv[1])};
                std::memcpy(out + offsets[pair], halves, sizeof(halves));
            } else
                std::memcpy(out + offsets[pair], uvIn, 8);
        }
    }
    vertices.TakePacked(packed, newStride, newTangents, offsets, halfPairs);
    buffer.Stride = newStride;
    GPackTotals.BytesBefore += static_cast<DWORD>(count * oldStride);
    GPackTotals.BytesAfter += static_cast<DWORD>(count * newStride);
    GPackTotals.Micros += static_cast<DWORD>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
    if (++GPackTotals.Meshes % 50 == 0)
        std::fprintf(stderr, "packed vertices so far: %u meshes, %u KB to %u KB, pairs as halves %u, as floats %u (past %.1f), meshes left as they were %u, %u ms\n",
                     static_cast<unsigned>(GPackTotals.Meshes), static_cast<unsigned>(GPackTotals.BytesBefore / 1024), static_cast<unsigned>(GPackTotals.BytesAfter / 1024),
                     static_cast<unsigned>(GPackTotals.HalfPairs), static_cast<unsigned>(GPackTotals.FloatPairs), static_cast<double>(range),
                     static_cast<unsigned>(GPackTotals.Kept), static_cast<unsigned>(GPackTotals.Micros / 1000));
}
#endif

void FStaticMeshRenderData::InitResources(const UStaticMesh* owner)
{
#if defined(__vita__)
    // (the thinning reads the vertices as the disc has them, so the packing comes after it)
    {
        STAGE_SCOPE("game: meshes' thin levels");
        MakeThinLevels(*this, owner);
    }
    {
        STAGE_SCOPE("game: meshes' lists ordered and vertices packed");
        OrderIndexLists(*this);
        PackVertices(VertexBuffer);
    }
#endif
    BeginInitResource(&IndexBuffer);
    if (WireframeIndexBuffer.Indices.Num())
        BeginInitResource(&WireframeIndexBuffer);
    BeginInitResource(&VertexBuffer);

    const INT stride = VertexBuffer.Stride;
    const FStaticMeshVertexArray& layout = VertexBuffer.Vertices;
    FLocalVertexFactory::FDataType data;
    data.Position = Component(VertexBuffer, 0, stride, VET_Float3);
    for (INT i = 0; i < 3; i++)
        data.TangentBasis[i] = Component(VertexBuffer, layout.GetTangentOffset() + i * 4, stride, VET_PackedNormal);
    const auto texCoord = [&](INT i) { return Component(VertexBuffer, layout.GetUVOffset(i), stride, layout.IsHalfPair(i) ? VET_Half2 : VET_Float2); };
    for (INT i = 0; i < VertexBuffer.NumTexCoords; i++)
        data.TextureCoordinates[data.NumTextureCoordinates++] = texCoord(i);
    if (owner->LightMapCoordinateIndex >= 0 && owner->LightMapCoordinateIndex < VertexBuffer.NumTexCoords)
        data.LightMapCoordinate = texCoord(owner->LightMapCoordinateIndex);
    SetVertexFactoryData(&VertexFactory, data);
    BeginInitResource(&VertexFactory);

    if (NeedsShadowVolumes()) {
        FLocalShadowVertexFactory::FDataType shadow;
        shadow.Position = Component(VertexBuffer, 0, stride, VET_Float3);
        shadow.ShadowExtrusion = Component(VertexBuffer, 0xc, stride, VET_Float1);
        SetVertexFactoryData(&ShadowVertexFactory, shadow);
        BeginInitResource(&ShadowVertexFactory);
    }
}

void USkeletalMesh::PostLoad()
{
    Super::PostLoad();
    TIndirectArray<FStaticLODModel>& models = reinterpret_cast<TIndirectArray<FStaticLODModel>&>(LODModels);
    if (LODInfo.Num() != models.Num()) {
        LODInfo.Empty();
        LODInfo.AddZeroed(models.Num());
        for (INT i = 0; i < LODInfo.Num(); i++)
            LODInfo(i).LODHysteresis = 0.02f;
    }
    if (Linker && GetLinkerVersion() < 0xce) {
        // the other levels of such old files have no list of the bones they need
        if (LODInfo.Num() > 1) {
            LODInfo.Remove(1, LODInfo.Num() - 1);
            models.Remove(1, models.Num() - 1);
        }
        TArray<BYTE>& bones = models(0).RequiredBones;
        bones.AddZeroed(RefSkeleton.Num());
        for (INT i = 0; i < bones.Num(); i++)
            bones(i) = static_cast<BYTE>(i);
    }
    InitResources();
    CalculateInvRefMatrices();
    if (IsCPUSkinned())
        for (INT i = 0; i < models.Num(); i++)
            models(i).VertexBufferGPUSkin.bUsedByCPU = 1;

    TMap<FName, INT>& indices = reinterpret_cast<TMap<FName, INT>&>(NameIndexMap);
    if (!indices.Num()) {
        indices.Empty();
        const TArray<FMeshBone>& skeleton = ::RefSkeleton(this);
        for (INT i = 0; i < skeleton.Num(); i++)
            if (skeleton(i).Name != NAME_None)
                indices.Set(skeleton(i).Name, i);
    }
}
void USkeletalMesh::InitResources()
{
    TIndirectArray<FStaticLODModel>& models = reinterpret_cast<TIndirectArray<FStaticLODModel>&>(LODModels);
    for (INT i = 0; i < models.Num(); i++) {
        BeginInitResource(&models(i).IndexBuffer);
        if (!IsCPUSkinned())
            BeginInitResource(&models(i).VertexBufferGPUSkin);
    }
}
// the device has room for 75 bones in a draw call
UBOOL USkeletalMesh::IsCPUSkinned() const
{
    if (bForceCPUSkinning)
        return 1;
#if defined(__vita__)
    // dev switch: bones applied on the cpu, the mesh drawn with the short vertex programs of static meshes. off until the log says how
    // much of a frame's indices is skinned, and until the pack holds those programs for the characters' materials
    static const UBOOL bOnCpu = std::getenv("EDAY_CPU_SKIN") != nullptr;
    if (bOnCpu)
        return 1;
#endif
    const auto& models = reinterpret_cast<const TIndirectArray<FStaticLODModel>&>(LODModels);
    if (models.Num())
        for (INT i = 0; i < models(0).Chunks.Num(); i++)
            if (models(0).Chunks(i).BoneMap.Num() > 75)
                return 1;
    return 0;
}
void USkeletalMesh::CalculateInvRefMatrices()
{
    const TArray<FMeshBone>& skeleton = ::RefSkeleton(this);
    if (RefBasesInvMatrix.Num() == skeleton.Num())
        return;
    RefBasesInvMatrix.Empty(skeleton.Num());
    TArray<FMatrix> bases;
    for (INT i = 0; i < skeleton.Num(); i++) {
        FMatrix base = MakeQuatMatrix(skeleton(i).BonePos.Orientation, skeleton(i).BonePos.Position);
        if (i > 0)
            base = base * bases(skeleton(i).ParentIndex);
        bases.AddItem(base);
        RefBasesInvMatrix.AddItem(MatrixInverse(base));
    }
}

void UModel::PostLoad()
{
    Super::PostLoad();
    constexpr QWORD loadFlags = 3ull << 52;
    if ((Outer->ObjectFlags & loadFlags) == loadFlags) {
        ObjectFlags |= loadFlags;
        Polys->ObjectFlags |= loadFlags;
    }
    if (!HasAnyFlags(RF_ClassDefaultObject)) {
        InitResources();
        if (!Edges.Num())
            BuildShadowData();
    }
}
void UModel::InitResources()
{
    WaitForFence(ReleaseResourcesFence);
    BeginInitResource(&VertexBuffer);

    constexpr INT stride = 0x28;
    FLocalVertexFactory::FDataType data;
    data.Position = Component(VertexBuffer, 0, stride, VET_Float3);
    for (INT i = 0; i < 3; i++)
        data.TangentBasis[i] = Component(VertexBuffer, 0xc + i * 4, stride, VET_PackedNormal);
    data.TextureCoordinates[data.NumTextureCoordinates++] = Component(VertexBuffer, 0x18, stride, VET_Float2);
    data.LightMapCoordinate = Component(VertexBuffer, 0x20, stride, VET_Float2);
    SetVertexFactoryData(&VertexFactory, data);
    BeginInitResource(&VertexFactory);
    if (NeedsShadowVolumes())
        BeginInitResource(&ShadowVertexBuffer);
}
// the edges of the nodes that throw a shadow, each with the nodes at its two sides
void UModel::BuildShadowData()
{
    if (!NeedsShadowVolumes())
        return;
    Edges.Empty();
    TMap<INT, INT> edgesFrom; // by the first point
    for (INT n = 0; n < Nodes.Num(); n++) {
        const FBspNode& node = Nodes(n);
        if (Surfs(node.iSurf).PolyFlags & 0x100)
            continue;
        for (INT v = 0; v < node.NumVertices; v++) {
            const INT from = Verts(node.iVertPool + v).pVertex;
            const INT to = Verts(node.iVertPool + (v + 1) % node.NumVertices).pVertex;
            // the neighbour runs along the same edge the other way
            TArray<INT> candidates;
            edgesFrom.MultiFind(to, candidates);
            INT i = 0;
            while (i < candidates.Num() && !(Edges(candidates(i)).Vertices[1] == from && Edges(candidates(i)).Faces[1] == -1))
                i++;
            if (i < candidates.Num()) {
                Edges(candidates(i)).Faces[1] = n;
                continue;
            }
            edgesFrom.AddPair(from, Edges.AddItem(FMeshEdge{ { from, to }, { n, -1 } }));
        }
    }
}

// lines drawn for debugging that were saved with an actor
void ULevel::PostLoad()
{
    Super::PostLoad();
    for (INT i = 0; i < Actors.Num(); i++) {
        if (!Actors(i))
            continue;
        TArray<UActorComponent*>& components = Actors(i)->Components;
        for (INT k = 0; k < components.Num(); k++)
            if (Cast<ULineBatchComponent>(components(k)))
                components.Remove(k--);
    }
}
