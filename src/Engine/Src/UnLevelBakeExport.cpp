// port (vita): the tour's file for tools/level_bake (UnBakeTour.h): geo-<map>-<n>.bin, a tour's run each. a mesh and a thing are
// written once, when they are first met, and get the next number; a batch then names its nodes, meshes and things
#include "UnScenePrivate.h"

#if defined(__vita__)
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unistd.h>
#include <unordered_map>
#include <vector>

#include "UnBakeTour.h"
#include "UnMaterial.h"

namespace {

constexpr DWORD FileMagic = 0x314f4547; // "GEO1"
enum : DWORD { RECORD_Mesh = 1, RECORD_Thing, RECORD_Batch };

std::mutex GLock;
std::vector<FTourNode> GBatch; // from the game thread
DWORD GSerial, GMap;
std::atomic<DWORD> GDone{0};
std::atomic<bool> GSave{false};

std::FILE* GFile;
DWORD GFileMap;
std::unordered_map<QWORD, DWORD> GMeshes;
std::unordered_map<DWORD, DWORD> GThings;
std::vector<BYTE> GRecord;

template <class T>
void Put(const T& value)
{
    const BYTE* const from = reinterpret_cast<const BYTE*>(&value);
    GRecord.insert(GRecord.end(), from, from + sizeof(T));
}
void Write(DWORD type)
{
    const DWORD head[2] = {type, static_cast<DWORD>(GRecord.size())};
    if (std::fwrite(head, sizeof(head), 1, GFile) != 1 || std::fwrite(GRecord.data(), 1, GRecord.size(), GFile) != GRecord.size())
        std::fprintf(stderr, "tour: A WRITE FAILED\n");
    GRecord.clear();
}

void Open(DWORD map)
{
    if (GFile && GFileMap == map)
        return;
    if (GFile)
        std::fclose(GFile);
    GMeshes.clear();
    GThings.clear();
    GFileMap = map;
    char path[96];
    for (INT n = 0;; n++) {
        std::snprintf(path, sizeof(path), "ux0:data/emergenceday/geo-%08x-%d.bin", static_cast<unsigned>(map), n);
        std::FILE* const there = std::fopen(path, "rb");
        if (!there)
            break;
        std::fclose(there);
    }
    GFile = std::fopen(path, "wb");
    if (!GFile) {
        std::fprintf(stderr, "tour: NO FILE %s\n", path);
        std::abort();
    }
    const DWORD head[4] = {FileMagic, 1, map, 0};
    std::fwrite(head, sizeof(head), 1, GFile);
}

// a mesh's own indices, null when they cannot be had
const WORD* GetIndices(const FStaticMesh& mesh, FOccluderTriangles& from)
{
    const DWORD count = mesh.NumPrimitives;
    return count && count <= 400000 && mesh.PrimitiveSceneInfo->Proxy->GetOccluder(mesh, from) && !from.b32Bit && mesh.FirstIndex + count * 3 <= static_cast<DWORD>(from.NumIndices)
               ? static_cast<const WORD*>(from.Indices) + mesh.FirstIndex
               : nullptr;
}
// what a mesh is in the tour's list: its key with its indices and its place, as parts of the level's surfaces can share a key
QWORD FullKey(const FStaticMesh& mesh, QWORD key)
{
    FOccluderTriangles from;
    const WORD* const indices = GetIndices(mesh, from);
    if (!indices)
        return key;
    const auto corner = [&](DWORD i) { return from.Vertices + size_t(indices[i] + static_cast<DWORD>(from.BaseVertex)) * static_cast<size_t>(from.Stride); };
    for (DWORD i = 0; i < 3; i++)
        if (indices[i] + static_cast<DWORD>(from.BaseVertex) >= static_cast<DWORD>(from.NumVertices))
            return key;
    const QWORD place = static_cast<QWORD>(PlaceOf(mesh.LocalToWorld, corner(0), corner(1), corner(2))) << 32;
    return ((key ^ place) * 0x9e3779b97f4a7c15ull ^ SumOfIndices(indices, mesh.NumPrimitives * 3)) * 0x9e3779b97f4a7c15ull;
}

// the mesh's triangles in world space. no points when they cannot be had: such a mesh gets no record in the bake
void WriteMesh(const FStaticMesh& mesh, QWORD key)
{
    const DWORD count = mesh.NumPrimitives;
    FOccluderTriangles from;
    DWORD low = 0xffffffffu, high = 0;
    const WORD* indices = GetIndices(mesh, from);
    if (indices) {
        for (DWORD i = 0; i < count * 3; i++) {
            low = std::min<DWORD>(low, indices[i]);
            high = std::max<DWORD>(high, indices[i]);
        }
        if (high < low || high + static_cast<DWORD>(from.BaseVertex) >= static_cast<DWORD>(from.NumVertices))
            indices = nullptr;
    }
    const FMaterial* const material = mesh.MaterialInstance->GetMaterial();
    const FBoxSphereBounds& bounds = mesh.PrimitiveSceneInfo->Bounds;
    const DWORD points = indices ? high - low + 1 : 0;
    Put(key);
    Put(count);
    Put(points);
    Put(indices ? SumOfIndices(indices, count * 3) : 0u);
    Put(static_cast<DWORD>(!material->IsMasked() && material->GetBlendMode() == BLEND_Opaque));
    Put(static_cast<INT>(material->IsTwoSided() ? 0 : mesh.ReverseCulling ? -1 : 1));
    Put(bounds.Origin);
    Put(bounds.BoxExtent);
    Put(bounds.SphereRadius);
    Put(std::sqrt(std::max(mesh.MinDrawDistanceSquared, 0.f)));
    Put(std::sqrt(std::min(mesh.MaxDrawDistanceSquared, 1.e12f)));
    const FMatrix& m = mesh.LocalToWorld;
    for (DWORD i = 0; i < points; i++) {
        FLOAT p[3];
        std::memcpy(p, from.Vertices + size_t(low + i + static_cast<DWORD>(from.BaseVertex)) * static_cast<size_t>(from.Stride), sizeof(p));
        Put(p[0] * m.XPlane.X + p[1] * m.YPlane.X + p[2] * m.ZPlane.X + m.WPlane.X);
        Put(p[0] * m.XPlane.Y + p[1] * m.YPlane.Y + p[2] * m.ZPlane.Y + m.WPlane.Y);
        Put(p[0] * m.XPlane.Z + p[1] * m.YPlane.Z + p[2] * m.ZPlane.Z + m.WPlane.Z);
    }
    for (DWORD i = 0; points && i < count * 3; i++)
        Put(static_cast<WORD>(indices[i] - low));
    Write(RECORD_Mesh);
}

void WriteBatch(const FScene& scene, const FViewInfo& view, const std::vector<FTourNode>& batch)
{
    std::vector<DWORD> meshes, things;
    for (FSetBitIterator it = scene.StaticMeshes.Iterate(); it; ++it) {
        const FStaticMesh* const mesh = scene.StaticMeshes(*it);
        if (!IsBakedKind(mesh))
            continue;
        const QWORD key = CopyKey(mesh->PrimitiveSceneInfo->Bounds, mesh->FirstIndex, mesh->NumPrimitives);
        const auto made = GMeshes.try_emplace(FullKey(*mesh, key), static_cast<DWORD>(GMeshes.size()));
        if (made.second)
            WriteMesh(*mesh, key);
        meshes.push_back(made.first->second);
    }
    for (FSetBitIterator it = scene.Primitives.Iterate(); it; ++it) {
        const FPrimitiveSceneInfo* const primitive = scene.Primitives(*it);
        if (!primitive || !primitive->bStatic || primitive->Proxy->GetDepthPriorityGroup(&view) != SDPG_World)
            continue;
        const DWORD key = ThingKey(primitive->Bounds);
        const auto made = GThings.try_emplace(key, static_cast<DWORD>(GThings.size()));
        if (made.second) {
            Put(key);
            Put(primitive->Bounds.Origin);
            Put(primitive->Bounds.BoxExtent);
            Put(primitive->Bounds.SphereRadius);
            Write(RECORD_Thing);
        }
        things.push_back(made.first->second);
    }
    Put(static_cast<DWORD>(batch.size()));
    Put(static_cast<DWORD>(meshes.size()));
    Put(static_cast<DWORD>(things.size()));
    for (const FTourNode& node : batch)
        Put(node);
    for (const DWORD number : meshes)
        Put(number);
    for (const DWORD number : things)
        Put(number);
    Write(RECORD_Batch);
}

}

bool BakeTourOn()
{
    static const bool on = std::getenv("EDAY_TOUR") != nullptr;
    return on;
}
bool IsTourUndrawn()
{
    static const bool undrawn = BakeTourOn() && !std::getenv("EDAY_TOUR_DRAWS");
    return undrawn;
}
void SetTourBatch(const std::vector<FTourNode>& batch, DWORD mapId)
{
    const std::lock_guard<std::mutex> lock(GLock);
    GBatch = batch;
    GMap = mapId;
    GSerial++;
}
bool IsTourBatchDone()
{
    const std::lock_guard<std::mutex> lock(GLock);
    return GDone.load() == GSerial;
}
void SaveTourFiles() { GSave.store(true); }
bool AreTourFilesSaved() { return !GSave.load(); }

void BakeTourStep(const FScene& scene, const FViewInfo& view)
{
    std::vector<FTourNode> batch;
    DWORD serial;
    {
        const std::lock_guard<std::mutex> lock(GLock);
        serial = GSerial;
        if (serial != GDone.load()) {
            batch = GBatch;
            Open(GMap);
        }
    }
    if (!batch.empty())
        WriteBatch(scene, view, batch);
    GDone.store(serial);
    if (GSave.load()) {
        if (GFile) {
            std::fflush(GFile);
            fsync(fileno(GFile));
        }
        GSave.store(false);
    }
}
#endif
