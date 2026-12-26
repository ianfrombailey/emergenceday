// port (vita): the triangles of the placed static meshes that no place a player can stand shows, left out of the draws.
// the gpu pays for every triangle it is given, and a level is built of shared meshes whose backs, undersides and buried parts
// are never on screen. from eye points around every path node the static world is drawn as id pictures on the cpu (the
// triangle's number with a depth test, PortIdPictures.h), in the rendering thread's idle time, a few meshes at a go. every
// placed copy keeps a bit for each of its triangles that some eye point saw. when all the nodes its near range can be drawn
// from are done, the copy gets an index list of its seen triangles and their neighbours, and is drawn with that. a camera
// away from every finished node draws the whole lists again. what a script can move is in no picture and gets no list.
// the package brings the finished files of the levels (UnBakeTour.h): then only places a camera is met at far from every node
// are looked at here, and the card's file holds what that added.
// EDAY_SEEN=0: off
#include "UnScenePrivate.h"

#if defined(__vita__)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <mutex>
#include <vector>

#include "PortStages.h"
#include "PortCensus.h"
#include "PortIdPictures.h"
#include "PortLookedSets.h"
#include "UnBakeTour.h"
#include "UnMaterial.h"

namespace {

constexpr FLOAT EyeUp = 100.f;      // an eye point above its node: the camera's pivot
constexpr FLOAT EyeOut = 170.f;     // and four around it, as far as the camera's boom reaches
constexpr FLOAT EyeOutUp = 110.f;
constexpr FLOAT RangeMargin = 400.f; // added to a mesh's near range for the eye points that count for it
constexpr FLOAT OutsideReach = 900.f; // a camera farther than this from every finished node is outside the baked space
constexpr DWORD SliceTriangles = 1500; // of a mesh drawn into the pictures in one go
constexpr FLOAT ListReach = 2000.f;    // a copy gets its list when the nodes this near it are done (EDAY_SEEN_LIST_REACH)
constexpr FLOAT LearnReach = 400.f;    // a camera farther than this from every node is a place of its own (a cinematic's camera)
constexpr FLOAT CameraReach = 600.f;   // the nodes this near the camera speak for it: all of them have to be done (EDAY_SEEN_CAMERA_REACH)
constexpr size_t MostLearned = 512;
constexpr FLOAT WallGap = 25.f;        // an eye point beside a node stays this far before a wall, as the camera does
constexpr FLOAT LeastOut = 50.f;       // and is left out when the wall is nearer than this
constexpr DWORD FileMagic = 0x4e454553, FileVersion = 8;

INT Setting(const char* name, INT fallback) { return std::getenv(name) ? std::atoi(std::getenv(name)) : fallback; }
bool IsOn()
{
    static const bool on = Setting("EDAY_SEEN", 1) != 0;
    return on;
}

// an index list of a copy's seen triangles
class FSeenIndexBuffer final : public FIndexBuffer {
public:
    std::vector<WORD> Indices;
    // what the indices count from, as the buffer they were taken out of says for their range (the level's own surfaces)
    INT BaseVertex = 0;
    INT GetBaseVertex(INT) const override { return BaseVertex; }
    void InitRHI() override
    {
        SetBufferRHI(IndexBufferRHI, RHICreateIndexBuffer(sizeof(WORD), static_cast<DWORD>(Indices.size() * sizeof(WORD)), Indices.data()).Reference);
    }
};

// a placed copy's near element: its triangles' bits, and its list once it has one
struct FSection {
    DWORD NumTriangles = 0, Seen = 0;
    DWORD ListSeen = 0; // Seen when the list was made
    std::vector<BYTE> Bits; // a bit a triangle
    FSeenIndexBuffer* List = nullptr;
    std::vector<BYTE> Kept; // a bit a triangle: in the list (only kept for the check from the camera)
    bool bFinal = false;  // every node that counts for it is done
    bool bNoGain = false; // final, and too few triangles to leave out
    // what the scene's mesh had before the list was put in (good while that mesh lives)
    const FIndexBuffer* OwnBuffer = nullptr;
    DWORD OwnFirst = 0, OwnCount = 0;
    DWORD Stamp = 0; // the scan that last met it
    // the nodes whose pictures were taken while this copy was in the scene, a set of their numbers (NodeNumber). levels
    // stream in: a node that was done before the copy came knows nothing of it
    DWORD Looked = 0;
    bool bOwn = false;   // holds more than the package's file does: goes to the card
    bool bWhole = false; // the package's file has no list for it: always drawn whole, no bits are kept
};

// a node's number for the copies' bits, the same for good (it goes into the file)
std::unordered_map<QWORD, DWORD> GNodeNumbers;
port::LookedSets GSets;
DWORD NodeNumber(QWORD node) { return GNodeNumbers.try_emplace(node, static_cast<DWORD>(GNodeNumbers.size())).first->second; }
bool LookedBy(const FSection& section, QWORD node) { return GSets.Has(section.Looked, NodeNumber(node)); }
void NoteLooked(FSection& section, QWORD node)
{
    if (section.bWhole)
        return;
    const DWORD set = GSets.With(section.Looked, NodeNumber(node));
    section.bOwn = section.bOwn || set != section.Looked;
    section.Looked = set;
}
// the finished nodes around the camera, those whose pictures stand for them (SeenTrianglesFrame)
std::vector<QWORD> GCameraNodes;
QWORD SectionKey(const FStaticMesh& mesh, DWORD first, DWORD count)
{
    QWORD hash = 0xcbf29ce484222325ull;
    const FBoxSphereBounds& bounds = mesh.PrimitiveSceneInfo->Bounds;
    const FLOAT values[6] = {bounds.Origin.X, bounds.Origin.Y, bounds.Origin.Z, bounds.BoxExtent.X, bounds.BoxExtent.Y, bounds.BoxExtent.Z};
    const auto mix = [&](const void* data, size_t size) {
        for (size_t i = 0; i < size; i++)
            hash = (hash ^ static_cast<const BYTE*>(data)[i]) * 0x100000001b3ull;
    };
    mix(values, sizeof(values));
    mix(&first, sizeof(first));
    mix(&count, sizeof(count));
    return hash;
}

std::vector<FVector> GNodes;
// camera places met far from every path node, kept with the map's file: they stand at the end of GNodes (from GPathNodes on)
// and are eye points as they are, not a pawn's height above a floor
std::vector<FVector> GLearned;
size_t GPathNodes;
std::unordered_map<QWORD, QWORD> GDoneNodes; // a finished node and the node whose pictures stand for it (itself, or one close by)
DWORD GNearSerial = 1; // goes up when a mesh that can have a list joins or leaves the scene
std::vector<FVector> GDonePlaces; // the nodes pictures were taken from in this session (the ones near them are done with them)
std::unordered_map<QWORD, FSection> GSections;
DWORD GMap, GScan;
bool GLoaded, GOutside, GDirty = true;

// the package's file for the map: read once and left packed, a copy's part is taken out when the copy is met
struct {
    std::vector<BYTE> Bytes;
    struct FEntry {
        QWORD Key;
        DWORD Triangles, Set, At; // where its bits are
    };
    std::vector<FEntry> Entries; // by key
    std::unordered_set<QWORD> Nodes; // the nodes done in it: these are not looked at again here
    DWORD Stamp = 0;
    bool bHas = false;
} GShipped;

void CountSeen(FSection& section)
{
    section.Seen = 0;
    for (const BYTE bits : section.Bits)
        section.Seen += static_cast<DWORD>(__builtin_popcount(bits));
}
// a copy's record, null when there is none
FSection* Find(QWORD key)
{
    if (const auto found = GSections.find(key); found != GSections.end())
        return &found->second;
    const auto entry = std::lower_bound(GShipped.Entries.begin(), GShipped.Entries.end(), key, [](const auto& a, QWORD b) { return a.Key < b; });
    if (entry == GShipped.Entries.end() || entry->Key != key)
        return nullptr;
    FSection& section = GSections[key];
    section.NumTriangles = entry->Triangles;
    section.Bits.assign(GShipped.Bytes.begin() + entry->At, GShipped.Bytes.begin() + entry->At + (entry->Triangles + 7) / 8);
    section.Looked = entry->Set;
    GSets.Join(entry->Set);
    CountSeen(section);
    return &section;
}
// a copy's record for writing into: a new one when there is none
FSection& Take(QWORD key)
{
    if (FSection* const section = Find(key))
        return *section;
    FSection& section = GSections[key];
    section.bWhole = GShipped.bHas;
    return section;
}

// an eye point in work, with all that belongs to one thread's pictures
struct FWork {
    bool bActive = false;
    bool bWanted = true;  // the pictures are free: the rendering thread may list the next eye point's meshes
    DWORD Serial = 0;     // goes up when the eye point in hand is given up
    FVector At;           // the eye point
    bool bHasNode = false;
    FVector Node;         // the node in hand
    bool bLearned = false; // a camera's place, not a node's
    size_t Tour = 0;      // its place in the tour's batch
    INT Eye = 0;
    FLOAT Out[4] = {};    // how far each way beside the node is free, found by the first eye point's pictures
    struct FItem {
        const FStaticMesh* Mesh;
        QWORD Key;
        DWORD FirstId, First, Count;
        FLOAT Near;
        bool bHides;
        INT Drops;             // the side that is not drawn (IdPictures::Draw)
        FLOAT Low[3], High[3]; // its box
    };
    std::vector<FItem> Items;
    size_t Cursor = 0;
    DWORD Slice = 0;    // triangles of the mesh at the cursor that are drawn already
    bool bPlaced = false;
    bool bTested = false;
    bool bSmall = false;    // the last pass: the triangles the pictures are too coarse for
    std::vector<BYTE> Seen; // a byte a triangle of the items
    std::vector<QWORD> Looked; // the copies in the scene around the node in hand, noted when all its eye points are done
    bool bCheck = false;    // pictures from the camera itself, to find a triangle a list leaves out that shows
    FVector CheckEye;
    port::IdPictures Pictures;
    std::vector<FLOAT> Places;
    std::vector<uint32_t> Corners;
    explicit FWork(uint32_t size) : Pictures(size) {}
};
INT Side()
{
    static const INT side = std::clamp(Setting("EDAY_SEEN_SIZE", 256), 64, 1024);
    return side;
}
// one in play, several for a tour (EDAY_TOUR_WORKERS)
std::vector<std::unique_ptr<FWork>> GWorkers;

// the tour's batch of nodes
struct FTourItem {
    FVector Place;
    BYTE State; // 0 waits, 1 in hand, 2 done
};
std::vector<FTourItem> GTour;
// the pictures are drawn by a thread of the lowest priority, on whatever core has nothing better to do. it draws without the
// lock (its own memory only) and takes it to read a mesh or to write down what an eye point saw. listing the scene's meshes and
// everything about the lists is the rendering thread's. EDAY_SEEN_THREAD=0: no thread, a part of the rendering thread's idle time
std::mutex GBakeLock;
bool OnThread()
{
    static const bool on = Setting("EDAY_SEEN_THREAD", 1) != 0;
    return on;
}

struct {
    DWORD Eyes, Micros, Lists, ListBytes, OutsideFrames, Frames, Restarts, Small, Again;
    DWORD Learned; // camera places learned since the last report
    DWORD Checks, CheckMet, CheckLeftOut; // pictures from the camera, triangles of listed copies met in them, and those their lists lack
} GCounts;

// a mesh that stands still in the world: the only kind that is drawn into the pictures and gets a list. each of a copy's
// ranges of distance (its own triangles near, its thinned ones farther off) is a mesh of its own here, with its own bits
bool IsNearStatic(const FStaticMesh* mesh)
{
    return mesh && mesh->PrimitiveSceneInfo && mesh->PrimitiveSceneInfo->bStatic && mesh->DepthPriorityGroup == SDPG_World && mesh->Type == PT_TriangleList
        && !mesh->UseDynamicData && !mesh->bWireframe && mesh->IndexBuffer && mesh->MaterialInstance;
}
// the distances its middle is drawn between
void RangeOf(const FStaticMesh& mesh, FLOAT& from, FLOAT& to)
{
    from = std::sqrt(std::max(mesh.MinDrawDistanceSquared, 0.f));
    to = std::sqrt(std::min(mesh.MaxDrawDistanceSquared, 1.e12f));
}
// the copy a list in the scene belongs to (its key is worked out from the mesh's own range, which the list replaced)
// (only the rendering thread changes or reads this one)
struct FListed {
    QWORD Key;
    const FIndexBuffer* OwnBuffer;
    DWORD OwnFirst, OwnCount;
};
std::unordered_map<const FIndexBuffer*, FListed> GListKeys;
QWORD KeyOf(const FStaticMesh& mesh, const FIndexBuffer*& buffer, DWORD& first, DWORD& count)
{
    if (const auto listed = GListKeys.find(mesh.IndexBuffer); listed != GListKeys.end()) {
        buffer = listed->second.OwnBuffer;
        first = listed->second.OwnFirst;
        count = listed->second.OwnCount;
        return listed->second.Key;
    }
    buffer = mesh.IndexBuffer;
    first = mesh.FirstIndex;
    count = mesh.NumPrimitives;
    return SectionKey(mesh, first, count);
}

const char* FilePath(char (&path)[96])
{
    std::snprintf(path, sizeof(path), "ux0:data/emergenceday/seen-%08x.bin", static_cast<unsigned>(GMap));
    return path;
}
// written by a thread of its own: the card can hold a write for a tenth of a second. the new file is whole before the old one
// goes, so a game closed in the middle of it loses nothing
std::vector<BYTE> GSaveBytes;
std::atomic<int> GSaving{0};
char GSavePath[96];
int SaveThread(SceSize, void*)
{
    char fresh[104];
    std::snprintf(fresh, sizeof(fresh), "%s.new", GSavePath);
    if (std::FILE* const file = std::fopen(fresh, "wb")) {
        bool whole = std::fwrite(GSaveBytes.data(), 1, GSaveBytes.size(), file) == GSaveBytes.size();
        whole = std::fclose(file) == 0 && whole;
        if (whole) {
            sceIoRemove(GSavePath);
            sceIoRename(fresh, GSavePath);
        } else {
            sceIoRemove(fresh);
        }
    }
    std::vector<BYTE>().swap(GSaveBytes);
    GSaving.store(0);
    return sceKernelExitDeleteThread(0);
}
void Save()
{
    if (GSaving.exchange(1))
        return;
    std::vector<BYTE>& out = GSaveBytes;
    out.clear();
    const auto put = [&](const void* data, size_t size) { out.insert(out.end(), static_cast<const BYTE*>(data), static_cast<const BYTE*>(data) + size); };
    // (by key, as the package's file is searched)
    std::vector<std::pair<QWORD, const FSection*>> sections;
    for (const auto& entry : GSections)
        if (entry.second.Looked && !entry.second.bWhole && (entry.second.bOwn || !GShipped.bHas))
            sections.push_back({entry.first, &entry.second});
    std::sort(sections.begin(), sections.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::unordered_map<DWORD, DWORD> sets; // a set and its place in the file, from 1 on
    std::vector<DWORD> order;
    for (const auto& entry : sections)
        if (sets.try_emplace(entry.second->Looked, static_cast<DWORD>(order.size()) + 1).second)
            order.push_back(entry.second->Looked);
    const DWORD head[8] = {FileMagic, FileVersion, GShipped.Stamp, static_cast<DWORD>(GDoneNodes.size()), static_cast<DWORD>(GLearned.size()),
                           static_cast<DWORD>(GNodeNumbers.size()), static_cast<DWORD>(order.size()), static_cast<DWORD>(sections.size())};
    put(head, sizeof(head));
    for (const auto& node : GDoneNodes) {
        put(&node.first, sizeof(QWORD));
        put(&node.second, sizeof(QWORD));
    }
    for (const FVector& place : GLearned)
        put(&place, sizeof(FLOAT) * 3);
    for (const auto& node : GNodeNumbers) {
        put(&node.first, sizeof(QWORD));
        put(&node.second, sizeof(DWORD));
    }
    for (const DWORD set : order) {
        const std::vector<uint8_t>& bits = GSets.Bits(set);
        const DWORD size = static_cast<DWORD>(bits.size());
        put(&size, sizeof(size));
        put(bits.data(), size);
    }
    for (const auto& entry : sections) {
        const DWORD values[2] = {entry.second->NumTriangles, sets[entry.second->Looked]};
        put(&entry.first, sizeof(QWORD));
        put(values, sizeof(values));
        put(entry.second->Bits.data(), entry.second->Bits.size());
    }
    char path[96];
    std::snprintf(GSavePath, sizeof(GSavePath), "%s", FilePath(path));
    const SceUID thread = sceKernelCreateThread("seen triangles save", SaveThread, 0x10000100, 256 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    if (thread < 0 || sceKernelStartThread(thread, 0, nullptr) < 0)
        GSaving.store(0);
}
// takes a file's contents in. the package's copies stay packed, the card's are put on top of them
bool TakeFile(const std::vector<BYTE>& bytes, bool shipped)
{
    size_t at = 0;
    const auto get = [&](void* to, size_t size) {
        if (size > bytes.size() - at)
            return false;
        std::memcpy(to, bytes.data() + at, size);
        at += size;
        return true;
    };
    DWORD head[8] = {};
    // (what the card holds goes with the package's file it was added to)
    if (!get(head, sizeof(head)) || head[0] != FileMagic || head[1] != FileVersion || (!shipped && head[2] != GShipped.Stamp))
        return false;
    for (DWORD i = 0; i < head[3]; i++) {
        QWORD node[2];
        if (!get(node, sizeof(node)))
            return false;
        GDoneNodes[node[0]] = node[1];
        if (shipped)
            GShipped.Nodes.insert(node[1]);
    }
    for (DWORD i = 0; i < head[4]; i++) {
        FLOAT place[3];
        if (!get(place, sizeof(place)))
            return false;
        if (GLearned.size() < MostLearned) {
            GLearned.push_back(MakeVector(place[0], place[1], place[2]));
            GNodes.push_back(GLearned.back());
        }
    }
    for (DWORD i = 0; i < head[5]; i++) {
        QWORD node;
        DWORD number;
        if (!get(&node, sizeof(node)) || !get(&number, sizeof(number)))
            return false;
        GNodeNumbers[node] = number;
    }
    std::vector<DWORD> sets(1, 0);
    for (DWORD i = 0; i < head[6]; i++) {
        DWORD size;
        if (!get(&size, sizeof(size)) || size > 8192 || size > bytes.size() - at)
            return false;
        sets.push_back(GSets.Add(std::vector<uint8_t>(bytes.begin() + static_cast<std::ptrdiff_t>(at), bytes.begin() + static_cast<std::ptrdiff_t>(at + size))));
        GSets.Join(sets.back());
        at += size;
    }
    std::unordered_map<QWORD, DWORD> joined; // two sets and the one that holds both
    for (DWORD i = 0; i < head[7]; i++) {
        QWORD key;
        DWORD values[2];
        if (!get(&key, sizeof(key)) || !get(values, sizeof(values)) || values[0] > 400000 || values[1] >= sets.size() || (values[0] + 7) / 8 > bytes.size() - at)
            return false;
        const size_t size = (values[0] + 7) / 8;
        const DWORD set = sets[values[1]];
        if (shipped) {
            GShipped.Entries.push_back({key, values[0], set, static_cast<DWORD>(at)});
        } else {
            FSection& section = Take(key);
            if (!section.bWhole && (!section.NumTriangles || section.NumTriangles == values[0])) {
                section.NumTriangles = values[0];
                section.Bits.resize(size, 0);
                for (size_t b = 0; b < size; b++)
                    section.Bits[b] |= bytes[at + b];
                CountSeen(section);
                DWORD now = set;
                if (section.Looked && section.Looked != set) {
                    const auto both = joined.try_emplace(QWORD(section.Looked) << 32 | set, 0);
                    if (both.second) {
                        both.first->second = GSets.Union(section.Looked, set);
                        GSets.Join(both.first->second);
                    }
                    now = both.first->second;
                }
                GSets.Join(now);
                GSets.Leave(section.Looked);
                section.Looked = now;
                section.bOwn = true;
            }
        }
        at += size;
    }
    // (the package's sets stay for the copies that are still to come)
    if (!shipped) {
        for (size_t i = 1; i < sets.size(); i++)
            GSets.Leave(sets[i]);
        for (const auto& both : joined)
            GSets.Leave(both.second);
    }
    return true;
}
void Load()
{
    GLoaded = true;
    if (!BakeTourOn()) {
        GShipped.Bytes = ReadShippedBake("seen", GMap);
        DWORD stamp = 0;
        if (GShipped.Bytes.size() >= 12)
            std::memcpy(&stamp, GShipped.Bytes.data() + 8, sizeof(stamp));
        const bool taken = !GShipped.Bytes.empty() && TakeFile(GShipped.Bytes, true);
        if (!taken)
            GShipped.Entries.clear();
        if (taken) {
            GShipped.bHas = true;
            GShipped.Stamp = stamp;
            std::fprintf(stderr, "bake triangles: the package's file taken, %u nodes, %u copies with a list, %u KB\n", static_cast<unsigned>(GDoneNodes.size()),
                         static_cast<unsigned>(GShipped.Entries.size()), static_cast<unsigned>(GShipped.Bytes.size() / 1024));
        }
    }
    char path[96];
    std::FILE* file = std::fopen(FilePath(path), "rb");
    if (!file) {
        // (closed between the old file's end and the new one's name)
        char fresh[104];
        std::snprintf(fresh, sizeof(fresh), "%s.new", path);
        file = std::fopen(fresh, "rb");
    }
    if (!file)
        return;
    std::vector<BYTE> bytes;
    std::fseek(file, 0, SEEK_END);
    bytes.resize(static_cast<size_t>(std::max(std::ftell(file), 0l)));
    std::rewind(file);
    const bool whole = std::fread(bytes.data(), 1, bytes.size(), file) == bytes.size();
    std::fclose(file);
    if (whole && TakeFile(bytes, false))
        std::fprintf(stderr, "bake triangles: file taken, %u nodes done, %u camera places learned, %u copies with seen triangles\n",
                     static_cast<unsigned>(GDoneNodes.size()), static_cast<unsigned>(GLearned.size()), static_cast<unsigned>(GSections.size()));
}

void DropLists()
{
    for (auto& entry : GSections)
        if (entry.second.List) {
            entry.second.List->Release();
            delete entry.second.List;
            entry.second.List = nullptr;
        }
    GListKeys.clear();
}

INT EyesANode()
{
    static const INT eyes = std::clamp(Setting("EDAY_SEEN_EYES", 3), 1, 5);
    return eyes;
}
const FLOAT Ways[4][2] = {{1.f, 0.f}, {-1.f, 0.f}, {0.f, 1.f}, {0.f, -1.f}};
// which way beside its node an eye point lies (with fewer than all four, the pair used turns a quarter from one node to the next)
INT WayOf(const FVector& node, INT eye, bool learned)
{
    const INT turn = !learned && EyesANode() < 5 ? static_cast<INT>(NodeKey(node) >> 4 & 1) * 2 : 0;
    return (eye - 1 + turn) & 3;
}
// (a learned place is where a camera stood: itself, and a step to each side for a camera that drifts)
FVector EyeOf(const FVector& node, INT eye, bool learned, FLOAT out = 0.f)
{
    if (eye == 0)
        return learned ? node : MakeVector(node.X, node.Y, node.Z + EyeUp);
    const FLOAT* const way = Ways[WayOf(node, eye, learned)];
    return MakeVector(node.X + way[0] * out, node.Y + way[1] * out, learned ? node.Z : node.Z + EyeOutUp);
}
// how far each way is free before a wall, by the pictures from the node itself: a point behind a wall would show the back of
// the level, which no camera sees
void FindFreeWays(FWork& w)
{
    const FLOAT wanted = w.bLearned ? 60.f : EyeOut, up = w.bLearned ? 0.f : EyeOutUp - EyeUp;
    for (INT i = 0; i < 4; i++) {
        const FLOAT direction[3] = {Ways[i][0] * wanted, Ways[i][1] * wanted, up};
        const FLOAT free = w.Pictures.Distance(direction) - WallGap;
        w.Out[i] = free >= wanted ? wanted : free >= LeastOut ? free : 0.f;
    }
}

FLOAT Reach()
{
    static const FLOAT reach = static_cast<FLOAT>(Setting("EDAY_SEEN_LIST_REACH", static_cast<INT>(ListReach)));
    return reach;
}

// the scene's near static meshes this eye point counts for, nearest first, each with its numbers
void ListItems(FWork& w, const FScene& scene, const FVector& eye)
{
    w.Items.clear();
    const bool notes = !w.bCheck && w.Eye == 0;
    if (notes)
        w.Looked.clear();
    GScan++;
    for (FSetBitIterator it = scene.StaticMeshes.Iterate(); it; ++it) {
        const FStaticMesh* const mesh = scene.StaticMeshes(*it);
        if (!IsNearStatic(mesh))
            continue;
        const FIndexBuffer* buffer = nullptr;
        DWORD first = 0, count = 0;
        const QWORD key = KeyOf(*mesh, buffer, first, count);
        const FBoxSphereBounds& bounds = mesh->PrimitiveSceneInfo->Bounds;
        const FLOAT x = bounds.Origin.X - eye.X, y = bounds.Origin.Y - eye.Y, z = bounds.Origin.Z - eye.Z;
        const FLOAT distance = std::sqrt(x * x + y * y + z * z);
        // (whatever its range: Apply asks this of every node near the copy)
        if (notes)
            w.Looked.push_back(key);
        // (drawn between two distances of its middle. within the margin of them a camera near this eye point may draw it, so
        // it is looked at; it hides other things only where this eye point itself would draw it: a copy's near and thinned
        // triangles lie on each other)
        FLOAT from, to;
        RangeOf(*mesh, from, to);
        if (!count || count > 400000 || distance > to + RangeMargin || distance < from - RangeMargin)
            continue;
        const bool exact = distance >= from && distance < to;
        const FMaterial* const material = mesh->MaterialInstance->GetMaterial();
        const FVector &o = bounds.Origin, &e = bounds.BoxExtent;
        w.Items.push_back({mesh, key, 0, first, count, distance - bounds.SphereRadius, exact && !material->IsMasked() && material->GetBlendMode() == BLEND_Opaque,
                               material->IsTwoSided() ? 0 : mesh->ReverseCulling ? -1 : 1,
                               {o.X - e.X, o.Y - e.Y, o.Z - e.Z}, {o.X + e.X, o.Y + e.Y, o.Z + e.Z}});
        FSection& section = Take(key);
        if (section.NumTriangles != count) {
            section.NumTriangles = count;
            if (!section.bWhole)
                section.Bits.assign((count + 7) / 8, 0);
            section.Seen = 0;
        }
        section.Stamp = GScan;
    }
    // what hides first, nearest first: the rest is only looked at against the finished pictures
    std::sort(w.Items.begin(), w.Items.end(), [](const FWork::FItem& a, const FWork::FItem& b) { return a.bHides != b.bHides ? a.bHides : a.Near < b.Near; });
    DWORD ids = 0;
    for (FWork::FItem& item : w.Items) {
        item.FirstId = ids;
        ids += item.Count;
    }
    w.Seen.assign(ids, 0);
    w.Cursor = 0;
    w.Slice = 0;
    w.bPlaced = false;
    w.bTested = false;
    w.bSmall = false;
}

// a mesh's triangles in world space for the pictures. false when its vertices cannot be had
bool Place(FWork& w, const FWork::FItem& item)
{
    const FStaticMesh& mesh = *item.Mesh;
    FOccluderTriangles from;
    FMeshElement own = mesh;
    const FSection* const section = Find(item.Key);
    if (section && section->List && mesh.IndexBuffer == section->List)
        own.IndexBuffer = section->OwnBuffer;
    own.FirstIndex = item.First;
    own.NumPrimitives = item.Count;
    if (!mesh.PrimitiveSceneInfo->Proxy->GetOccluder(own, from) || from.b32Bit || item.First + item.Count * 3 > static_cast<DWORD>(from.NumIndices))
        return false;
    const WORD* const indices = static_cast<const WORD*>(from.Indices) + item.First;
    DWORD low = 0xffffffffu, high = 0;
    for (DWORD i = 0; i < item.Count * 3; i++) {
        low = std::min<DWORD>(low, indices[i]);
        high = std::max<DWORD>(high, indices[i]);
    }
    if (high + static_cast<DWORD>(from.BaseVertex) >= static_cast<DWORD>(from.NumVertices))
        return false;
    const DWORD points = high - low + 1;
    w.Places.resize(size_t(points) * 3);
    const FMatrix& m = mesh.LocalToWorld;
    for (DWORD i = 0; i < points; i++) {
        FLOAT p[3];
        std::memcpy(p, from.Vertices + size_t(low + i + static_cast<DWORD>(from.BaseVertex)) * static_cast<size_t>(from.Stride), sizeof(p));
        w.Places[i * 3] = p[0] * m.XPlane.X + p[1] * m.YPlane.X + p[2] * m.ZPlane.X + m.WPlane.X;
        w.Places[i * 3 + 1] = p[0] * m.XPlane.Y + p[1] * m.YPlane.Y + p[2] * m.ZPlane.Y + m.WPlane.Y;
        w.Places[i * 3 + 2] = p[0] * m.XPlane.Z + p[1] * m.YPlane.Z + p[2] * m.ZPlane.Z + m.WPlane.Z;
    }
    w.Corners.resize(size_t(item.Count) * 3);
    for (DWORD i = 0; i < item.Count * 3; i++)
        w.Corners[i] = indices[i] - low;
    return true;
}

// the proof that the lists leave out nothing that shows: now and then the pictures are taken from the camera itself, and every
// triangle met in them that belongs to a copy drawn by its list has to be in that list. one that is not is a hole on the
// screen: it is counted, its copy named, and it goes into the copy's bits. EDAY_SEEN_CHECK=n: a picture from the camera after
// every n eye points (16, 0: none)
INT CheckEvery()
{
    static const INT every = Setting("EDAY_SEEN_CHECK", 16);
    return every;
}
// the first left out triangle of a copy as the camera sees it: a narrow one was missed by the pictures, a wide one is hidden
// from every eye point near and shows from between them
void TellLeftOut(FWork& w, const FWork::FItem& item)
{
    const auto found = GSections.find(item.Key);
    if (found == GSections.end() || !Place(w, item))
        return;
    const FVector eye = w.CheckEye;
    FLOAT nearest = 1e30f;
    for (size_t i = 0; i < GNodes.size(); i++) {
        const FVector at = EyeOf(GNodes[i], 0, i >= static_cast<size_t>(GPathNodes));
        nearest = std::min(nearest, (at.X - eye.X) * (at.X - eye.X) + (at.Y - eye.Y) * (at.Y - eye.Y) + (at.Z - eye.Z) * (at.Z - eye.Z));
    }
    const FLOAT texel = 1.5707964f / static_cast<FLOAT>(Side());
    for (DWORD t = 0; t < item.Count; t++) {
        if (!w.Seen[item.FirstId + t] || found->second.Kept[t / 8] >> (t % 8) & 1)
            continue;
        const FLOAT* const a = &w.Places[size_t(w.Corners[t * 3]) * 3];
        const FLOAT* const b = &w.Places[size_t(w.Corners[t * 3 + 1]) * 3];
        const FLOAT* const c = &w.Places[size_t(w.Corners[t * 3 + 2]) * 3];
        const auto between = [](const FLOAT* p, const FLOAT* q) { return (p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2]); };
        const FLOAT edge = std::sqrt(std::max(between(a, b), std::max(between(b, c), between(c, a))));
        const FLOAT ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], wx = c[0] - a[0], wy = c[1] - a[1], wz = c[2] - a[2];
        const FLOAT x = a[0] - eye.X, y = a[1] - eye.Y, z = a[2] - eye.Z, far = std::max(std::sqrt(x * x + y * y + z * z), 1.f);
        const FLOAT facing = std::fabs((uy * wz - uz * wy) * x + (uz * wx - ux * wz) * y + (ux * wy - uy * wx) * z);
        std::fprintf(stderr, "seen-triangle check: triangle %u at %.0f %.0f %.0f, %.0f away: %.1f texels long, %.2f across; the nearest eye point is %.0f from the camera\n",
                     static_cast<unsigned>(t), a[0], a[1], a[2], far, edge / far / texel, facing / (far * far * std::max(edge, 0.001f)) / texel, std::sqrt(nearest));
        return;
    }
}
void FinishCheck(FWork& w)
{
    w.Pictures.Mark(w.Seen.data(), static_cast<uint32_t>(w.Seen.size()));
    DWORD met = 0, leftOut = 0;
    const FWork::FItem* worst = nullptr;
    DWORD worstCount = 0;
    for (const FWork::FItem& item : w.Items) {
        const auto found = GSections.find(item.Key);
        if (found == GSections.end() || !found->second.List || item.Mesh->IndexBuffer != found->second.List || found->second.Kept.size() * 8 < item.Count)
            continue;
        DWORD here = 0;
        for (DWORD t = 0; t < item.Count; t++)
            if (w.Seen[item.FirstId + t]) {
                met++;
                if (found->second.Kept[t / 8] >> (t % 8) & 1)
                    continue;
                here++;
                // (it goes into the copy's bits: the mesh is drawn whole until its list is made again with it)
                BYTE& bits = found->second.Bits[t / 8];
                if (!(bits >> (t % 8) & 1)) {
                    bits |= static_cast<BYTE>(1u << (t % 8));
                    found->second.Seen++;
                    found->second.bFinal = found->second.bNoGain = false;
                    found->second.bOwn = true;
                    GDirty = true;
                }
            }
        leftOut += here;
        if (here > worstCount) {
            worstCount = here;
            worst = &item;
        }
    }
    GCounts.Checks++;
    GCounts.CheckMet += met;
    GCounts.CheckLeftOut += leftOut;
    if (worst) {
        const FBoxSphereBounds& bounds = worst->Mesh->PrimitiveSceneInfo->Bounds;
        std::fprintf(stderr, "seen-triangle check: from the camera at %.0f %.0f %.0f, %u triangles show that their lists leave out; most in the copy at %.0f %.0f %.0f "
                             "(%u of its %u)\n",
                     w.CheckEye.X, w.CheckEye.Y, w.CheckEye.Z, static_cast<unsigned>(leftOut), bounds.Origin.X, bounds.Origin.Y, bounds.Origin.Z,
                     static_cast<unsigned>(worstCount), static_cast<unsigned>(worst->Count));
        TellLeftOut(w, *worst);
    }
    w.bCheck = false;
    w.bActive = false;
}

// the eye point's pictures are done: what they show goes into the copies' bits
void FinishEye(FWork& w)
{
    if (w.bCheck)
        return FinishCheck(w);
    w.Pictures.Mark(w.Seen.data(), static_cast<uint32_t>(w.Seen.size()));
    for (const FWork::FItem& item : w.Items) {
        FSection* const section = Find(item.Key);
        if (!section || section->bWhole || section->NumTriangles != item.Count)
            continue;
        for (DWORD t = 0; t < item.Count; t++)
            if (w.Seen[item.FirstId + t] && !(section->Bits[t / 8] >> (t % 8) & 1)) {
                section->Bits[t / 8] |= static_cast<BYTE>(1u << (t % 8));
                section->Seen++;
                // (a copy with a list that gains a triangle gets its list made again)
                section->bFinal = section->bNoGain = false;
                section->bOwn = true;
            }
    }
    GCounts.Eyes++;
    if (w.Eye == 0)
        FindFreeWays(w);
    do
        w.Eye++;
    while (w.Eye < EyesANode() && w.Out[WayOf(w.Node, w.Eye, w.bLearned)] <= 0.f);
    if (w.Eye >= EyesANode()) {
        const QWORD node = NodeKey(w.Node);
        GDoneNodes[node] = node;
        for (const QWORD key : w.Looked)
            NoteLooked(Take(key), node);
        GDirty = true;
        w.Eye = 0;
        w.bHasNode = false;
        if (BakeTourOn()) {
            GTour[w.Tour].State = 2;
        } else {
            GDonePlaces.push_back(w.Node);
            // (after some nodes, or some minutes with a new one: a session that ends takes little work with it)
            static size_t savedNodes;
            static QWORD savedAt;
            const QWORD now = sceKernelGetProcessTimeWide();
            if (GDoneNodes.size() < savedNodes || GDoneNodes.size() >= savedNodes + 16 || now - savedAt > 120000000) {
                savedNodes = GDoneNodes.size();
                savedAt = now;
                Save();
            }
        }
    }
    w.bActive = false;
}

// the tour's next node, any that waits
bool PickTourNode(FWork& w)
{
    for (size_t i = 0; i < GTour.size(); i++)
        if (!GTour[i].State) {
            GTour[i].State = 1;
            w.Tour = i;
            w.Node = GTour[i].Place;
            w.bLearned = false;
            w.bHasNode = true;
            return true;
        }
    return false;
}

// the next unfinished node, the nearest to the camera
bool PickNode(FWork& w, const FVector& camera)
{
    if (BakeTourOn())
        return PickTourNode(w);
    FLOAT nearest = 1.e30f;
    bool found = false;
    for (size_t i = 0; i < GNodes.size(); i++) {
        if (GDoneNodes.count(NodeKey(GNodes[i])))
            continue;
        // (path and cover nodes stand in clusters: what one saw, the ones beside it see)
        bool covered = false;
        QWORD by = 0;
        for (const FVector& done : GDonePlaces)
            if (StandsFor(done, GNodes[i])) {
                covered = true;
                by = NodeKey(done);
                break;
            }
        if (covered) {
            GDoneNodes[NodeKey(GNodes[i])] = by;
            GDirty = true;
            continue;
        }
        const FLOAT x = GNodes[i].X - camera.X, y = GNodes[i].Y - camera.Y, z = GNodes[i].Z - camera.Z;
        if (const FLOAT distance = x * x + y * y + z * z; distance < nearest) {
            nearest = distance;
            w.Node = GNodes[i];
            w.bLearned = i >= GPathNodes;
            found = true;
        }
    }
    w.bHasNode = found;
    return found;
}

// a final copy's index list: its seen triangles and those that share an edge with one (a guard against slivers and cracks)
void MakeList(FSection& section, const WORD* indices, const FOccluderTriangles& from)
{
    const DWORD count = section.NumTriangles;
    std::vector<BYTE> keep(count, 0);
    std::unordered_set<DWORD> edges;
    const auto edge = [](WORD a, WORD b) { return a < b ? DWORD(a) << 16 | b : DWORD(b) << 16 | a; };
    // (corners at one place are one corner: at a seam and a hard edge each side has vertices of its own, and there the next
    // side of a thing comes into view first)
    std::unordered_map<DWORD, DWORD> corners; // a vertex and the first one at its place
    {
        std::unordered_map<QWORD, DWORD> places;
        for (DWORD i = 0; i < count * 3; i++) {
            const DWORD vertex = static_cast<DWORD>(indices[i]);
            if (corners.count(vertex))
                continue;
            const DWORD at = vertex + static_cast<DWORD>(from.BaseVertex);
            if (at >= static_cast<DWORD>(from.NumVertices)) {
                corners[vertex] = vertex;
                continue;
            }
            DWORD bits[3];
            std::memcpy(bits, from.Vertices + size_t(at) * static_cast<size_t>(from.Stride), sizeof(bits));
            QWORD hash = 0xcbf29ce484222325ull;
            for (DWORD part : bits)
                hash = (hash ^ (part == 0x80000000u ? 0u : part)) * 0x100000001b3ull;
            corners[vertex] = places.try_emplace(hash, vertex).first->second;
        }
    }
    for (DWORD t = 0; t < count; t++)
        if (section.Bits[t / 8] >> (t % 8) & 1) {
            keep[t] = 1;
            for (INT k = 0; k < 3; k++)
                edges.insert(edge(corners[indices[t * 3 + k]], corners[indices[t * 3 + (k + 1) % 3]]));
        }
    DWORD kept = 0;
    for (DWORD t = 0; t < count; t++) {
        for (INT k = 0; k < 3 && !keep[t]; k++)
            keep[t] = edges.count(edge(corners[indices[t * 3 + k]], corners[indices[t * 3 + (k + 1) % 3]])) != 0;
        kept += keep[t];
    }
    static const INT least = Setting("EDAY_SEEN_MIN_SAVING", 20);
    static const bool dropped = Setting("EDAY_SEEN_SHOW_DROPPED", 0) != 0;
    if (!kept || (count - kept) * 100 < count * static_cast<DWORD>(least)) {
        section.bNoGain = true;
        return;
    }
    FSeenIndexBuffer* const list = new FSeenIndexBuffer;
    // (dev aid: the triangles left out instead, to look for one that shows)
    for (DWORD t = 0; t < count; t++)
        if ((keep[t] != 0) != dropped)
            list->Indices.insert(list->Indices.end(), indices + t * 3, indices + t * 3 + 3);
    if (list->Indices.empty()) {
        delete list;
        section.bNoGain = true;
        return;
    }
    // (for the check from the camera: which triangles the list holds)
    if (CheckEvery() > 0) {
        section.Kept.assign((count + 7) / 8, 0);
        for (DWORD t = 0; t < count; t++)
            if (keep[t])
                section.Kept[t / 8] |= static_cast<BYTE>(1u << (t % 8));
    }
    list->Init();
    section.List = list;
    GCounts.Lists++;
    GCounts.ListBytes += static_cast<DWORD>(list->Indices.size() * sizeof(WORD));
}

// the scene's meshes against the copies' state: lists made for those that became final, put in or taken out
void Apply(FScene& scene, bool outside)
{
    CENSUS_SCOPE("render/occlusion", "seen triangles: lists made and put into the scene's meshes");
    STAGE_SCOPE("render: triangle lists looked after");
    std::unordered_set<QWORD> again; // nodes to take pictures from once more
    for (FSetBitIterator it = scene.StaticMeshes.Iterate(); it; ++it) {
        FStaticMesh* const mesh = scene.StaticMeshes(*it);
        if (!IsNearStatic(mesh))
            continue;
        const FIndexBuffer* buffer = nullptr;
        DWORD first = 0, count = 0;
        const QWORD key = KeyOf(*mesh, buffer, first, count);
        FSection* const found = Find(key);
        if (!found || found->bWhole || found->NumTriangles != count)
            continue;
        FSection& section = *found;
        const bool listed = section.List && mesh->IndexBuffer == section.List;
        // a copy gets its list when every node near it that it can be drawn from is done. a node farther off that shows more
        // of it later takes the list away, and a new one is made here: a list never lacks what a finished node saw, and a
        // camera is only ever taken as inside at a finished node. (waiting for every node the copy can be drawn from meant
        // the whole level for most copies)
        if (!section.bFinal && !outside) {
            const FBoxSphereBounds& bounds = mesh->PrimitiveSceneInfo->Bounds;
            FLOAT rangeFrom, rangeTo;
            RangeOf(*mesh, rangeFrom, rangeTo);
            const FLOAT far = std::min(rangeTo + RangeMargin + EyeOut, Reach() + bounds.SphereRadius), near = std::max(rangeFrom - RangeMargin - EyeOut, 0.f);
            bool all = !GNodes.empty();
            for (size_t i = 0; i < GNodes.size() && all; i++) {
                const FLOAT x = GNodes[i].X - bounds.Origin.X, y = GNodes[i].Y - bounds.Origin.Y, z = GNodes[i].Z - bounds.Origin.Z;
                const FLOAT distance = x * x + y * y + z * z;
                if (distance > far * far || distance < near * near)
                    continue;
                const auto done = GDoneNodes.find(NodeKey(GNodes[i]));
                all = done != GDoneNodes.end();
                // (done before this copy was in the scene: its pictures are taken again)
                if (all && !LookedBy(section, done->second)) {
                    all = false;
                    if (!GShipped.Nodes.count(done->second))
                        again.insert(done->second);
                }
            }
            if (!all)
                continue;
            section.bFinal = true;
            // (its bits changed since the list was made: the old one goes. unchanged, the list stays)
            if (section.List && section.ListSeen != section.Seen) {
                if (listed) {
                    mesh->IndexBuffer = section.OwnBuffer;
                    mesh->FirstIndex = section.OwnFirst;
                    mesh->NumPrimitives = section.OwnCount;
                }
                GListKeys.erase(section.List);
                section.List->Release();
                delete section.List;
                section.List = nullptr;
            }
            FOccluderTriangles from;
            FMeshElement own = *mesh;
            own.IndexBuffer = buffer;
            own.FirstIndex = first;
            own.NumPrimitives = count;
            const bool kept = section.List != nullptr;
            if (kept)
                ;
            else if (mesh->PrimitiveSceneInfo->Proxy->GetOccluder(own, from) && !from.b32Bit && first + count * 3 <= static_cast<DWORD>(from.NumIndices))
                MakeList(section, static_cast<const WORD*>(from.Indices) + first, from);
            else
                section.bNoGain = true;
            if (section.List && !kept) {
                section.ListSeen = section.Seen;
                section.List->BaseVertex = buffer->GetBaseVertex(static_cast<INT>(first));
                section.OwnBuffer = buffer;
                section.OwnFirst = first;
                section.OwnCount = count;
                GListKeys[section.List] = {key, buffer, first, count};
            }
        }
        if (!section.List)
            continue;
        const bool nowListed = mesh->IndexBuffer == section.List;
        // (what the camera can see from here, its nodes saw: but only of the copies that were there when they looked)
        bool whole = outside;
        for (size_t i = 0; i < GCameraNodes.size() && !whole; i++)
            if (!LookedBy(section, GCameraNodes[i])) {
                whole = true;
                if (!GShipped.Nodes.count(GCameraNodes[i]))
                    again.insert(GCameraNodes[i]);
            }
        // (and a list made before one of them looked may lack what it saw)
        whole = whole || section.ListSeen != section.Seen;
        if (!whole && !nowListed) {
            // (a mesh that came back into the scene has its own range again)
            section.OwnBuffer = mesh->IndexBuffer;
            section.OwnFirst = mesh->FirstIndex;
            section.OwnCount = mesh->NumPrimitives;
            GListKeys[section.List] = {key, section.OwnBuffer, section.OwnFirst, section.OwnCount};
            mesh->IndexBuffer = section.List;
            mesh->FirstIndex = 0;
            mesh->NumPrimitives = static_cast<DWORD>(section.List->Indices.size() / 3);
        } else if (whole && nowListed) {
            mesh->IndexBuffer = section.OwnBuffer;
            mesh->FirstIndex = section.OwnFirst;
            mesh->NumPrimitives = section.OwnCount;
        }
    }
    for (const QWORD node : again) {
        for (auto at = GDoneNodes.begin(); at != GDoneNodes.end();)
            at = at->second == node ? GDoneNodes.erase(at) : std::next(at);
        GDonePlaces.erase(std::remove_if(GDonePlaces.begin(), GDonePlaces.end(), [&](const FVector& place) { return NodeKey(place) == node; }), GDonePlaces.end());
        GCounts.Again++;
    }
}

void Report()
{
    QWORD all = 0, seen = 0, finalAll = 0, finalSeen = 0;
    DWORD finals = 0, lists = 0;
    for (const auto& entry : GSections) {
        const FSection& section = entry.second;
        if (section.Stamp != GScan)
            continue;
        all += section.NumTriangles;
        seen += section.Seen;
        if (section.bFinal) {
            finals++;
            finalAll += section.NumTriangles;
            finalSeen += section.Seen;
        }
        lists += section.List != nullptr;
    }
    std::fprintf(stderr,
                 "bake triangles: %u of %u nodes done (%u of them camera places learned, %u new), %u eye points at %.1f ms each; %llu of %llu triangles seen so far in the copies around; %u copies with their near nodes done: %llu of "
                 "%llu never seen; %u lists in use (%u KB of indices made); %u small triangles kept unmet; begun again %u times for a mesh that came or went, %u nodes looked at again; checked from the camera %u times: %u triangles of listed copies met, %u of them LEFT OUT by their lists; outside the baked space %u of %u frames\n",
                 static_cast<unsigned>(GDoneNodes.size()), static_cast<unsigned>(GNodes.size()), static_cast<unsigned>(GLearned.size()),
                 static_cast<unsigned>(GCounts.Learned), static_cast<unsigned>(GCounts.Eyes),
                 GCounts.Eyes ? GCounts.Micros / 1000. / GCounts.Eyes : 0., static_cast<unsigned long long>(seen), static_cast<unsigned long long>(all),
                 static_cast<unsigned>(finals), static_cast<unsigned long long>(finalAll - finalSeen), static_cast<unsigned long long>(finalAll),
                 static_cast<unsigned>(lists), static_cast<unsigned>(GCounts.ListBytes / 1024), static_cast<unsigned>(GCounts.Small), static_cast<unsigned>(GCounts.Restarts), static_cast<unsigned>(GCounts.Again), static_cast<unsigned>(GCounts.Checks), static_cast<unsigned>(GCounts.CheckMet), static_cast<unsigned>(GCounts.CheckLeftOut),
                 static_cast<unsigned>(GCounts.OutsideFrames),
                 static_cast<unsigned>(GCounts.Frames));
    GCounts.Eyes = GCounts.Micros = GCounts.OutsideFrames = GCounts.Frames = GCounts.Small = GCounts.Restarts = GCounts.Again = GCounts.Checks = GCounts.CheckMet = GCounts.CheckLeftOut = GCounts.Learned = 0;
}

// the eye point in hand is given up. its node begins again later, unless only the check from the camera was in hand
void GiveUp(FWork& w, bool keepNode)
{
    if (!keepNode) {
        if (w.bHasNode && BakeTourOn() && w.Tour < GTour.size() && GTour[w.Tour].State == 1)
            GTour[w.Tour].State = 0;
        w.bHasNode = false;
        w.Eye = 0;
    }
    w.bActive = w.bCheck = false;
    w.Serial++;
}

// everything of another map goes
void TakeMap(DWORD mapId)
{
    if (mapId == GMap)
        return;
    if (GLoaded && !GDoneNodes.empty() && !BakeTourOn())
        Save();
    DropLists();
    GSections.clear();
    GDoneNodes.clear();
    GDonePlaces.clear();
    GLearned.clear();
    GNodeNumbers.clear();
    GCameraNodes.clear();
    GSets.Clear();
    GShipped.Bytes = {};
    GShipped.Entries = {};
    GShipped.Nodes.clear();
    GShipped.Stamp = 0;
    GShipped.bHas = false;
    GMap = mapId;
    GLoaded = false;
}

}

// a mesh joins the scene or is about to leave it. the node in hand begins again when the mesh is one its pictures are taken
// with (its list of them holds pointers) or one that should have been there. things that move come and go every frame and
// are none of its business
void SeenTrianglesMeshChanged(const FStaticMesh* mesh, bool leaves)
{
    if (!IsOn() || !IsNearStatic(mesh))
        return;
    const std::lock_guard<std::mutex> guard(GBakeLock);
    GNearSerial++;
    for (const std::unique_ptr<FWork>& worker : GWorkers) {
        FWork& w = *worker;
        if (!w.bActive && !w.bHasNode)
            continue;
        bool touched = false;
        if (leaves) {
            for (const FWork::FItem& item : w.Items)
                touched = touched || item.Mesh == mesh;
        }
        if (!touched && !w.bCheck && w.bHasNode) {
            const FBoxSphereBounds& bounds = mesh->PrimitiveSceneInfo->Bounds;
            const FLOAT x = bounds.Origin.X - w.Node.X, y = bounds.Origin.Y - w.Node.Y, z = bounds.Origin.Z - w.Node.Z, reach = Reach() + bounds.SphereRadius;
            touched = x * x + y * y + z * z < reach * reach;
        }
        if (touched) {
            GiveUp(w, w.bCheck);
            GCounts.Restarts++;
        }
    }
}

// a scene mesh with the range of its own index buffer, whether a list stands in its place or not: a mesh's proxy hands out
// its triangles by its own buffer and knows nothing of a list (the level's surfaces read the list as their own kind of buffer)
void SeenTrianglesOwnRange(const FStaticMesh& mesh, FMeshElement& own)
{
    own = mesh;
    if (GListKeys.empty())
        return;
    const FIndexBuffer* buffer = nullptr;
    DWORD first = 0, count = 0;
    KeyOf(mesh, buffer, first, count);
    own.IndexBuffer = buffer;
    own.FirstIndex = first;
    own.NumPrimitives = count;
}

// the level's path nodes, as the visibility bake takes them (the rendering thread)
void SeenTrianglesNodes(const FVector* places, INT count, DWORD mapId)
{
    if (!IsOn())
        return;
    const std::lock_guard<std::mutex> guard(GBakeLock);
    for (const std::unique_ptr<FWork>& w : GWorkers)
        GiveUp(*w, false);
    TakeMap(mapId);
    GNodes.assign(places, places + count);
    GPathNodes = GNodes.size();
    GNodes.insert(GNodes.end(), GLearned.begin(), GLearned.end());
    // (other nodes, other places a camera can be: what was final is looked at again against them)
    for (auto& entry : GSections)
        entry.second.bFinal = entry.second.bNoGain = false;
    GDirty = true;
}

// a tour's batch of nodes takes the place of the last one, which is done
void SeenTrianglesTour(const std::vector<FTourNode>& batch, DWORD mapId)
{
    const std::lock_guard<std::mutex> guard(GBakeLock);
    for (const std::unique_ptr<FWork>& w : GWorkers)
        GiveUp(*w, false);
    TakeMap(mapId);
    if (!GLoaded)
        Load();
    GTour.clear();
    for (const FTourNode& node : batch) {
        const QWORD key = NodeKey(node.Place), by = NodeKey(node.By);
        if (key == by)
            GTour.push_back({node.Place, 0});
        GDoneNodes[key] = by;
    }
}
bool SeenTrianglesTourDone()
{
    const std::lock_guard<std::mutex> guard(GBakeLock);
    return !IsOn() || std::all_of(GTour.begin(), GTour.end(), [](const FTourItem& item) { return item.State == 2; });
}
void SeenTrianglesSave()
{
    const std::lock_guard<std::mutex> guard(GBakeLock);
    Save();
}
bool SeenTrianglesSaved() { return !GSaving.load(); }

namespace {
// the next eye point and the meshes around it (the rendering thread, with the lock, while the pictures are free)
bool Arrange(FWork& w, const FScene& scene, const FVector& camera)
{
    if (!GLoaded)
        Load();
    // (the check: only while the lists are drawn, from where the camera is now)
    static DWORD sinceCheck;
    if (CheckEvery() > 0 && !GOutside && !BakeTourOn() && ++sinceCheck >= static_cast<DWORD>(CheckEvery())) {
        sinceCheck = 0;
        w.bCheck = true;
        w.CheckEye = w.At = camera;
    } else {
        if (!w.bHasNode && !PickNode(w, camera))
            return false;
        w.At = EyeOf(w.Node, w.Eye, w.bLearned, w.Eye ? w.Out[WayOf(w.Node, w.Eye, w.bLearned)] : 0.f);
    }
    const FLOAT place[3] = {w.At.X, w.At.Y, w.At.Z};
    w.Pictures.Begin(place, 8.f);
    ListItems(w, scene, w.At);
    w.bActive = true;
    w.bWanted = false;
    return true;
}

// one piece of the eye point in hand: a mesh looked at or put into world space, a part of it drawn, or the end. the lock is held
// on the way in and out, and let go while the pictures are drawn
void WorkOne(FWork& w, std::unique_lock<std::mutex>& lock)
{
    const DWORD serial = w.Serial;
    if (w.Cursor >= w.Items.size()) {
        // a triangle under two texels can lie between the texels' middles and never be met, and the screen is finer than the
        // pictures: when all is drawn, every mesh that shows is gone through once more for those (EDAY_SEEN_SMALL=0: not).
        // not for the check from the camera: it counts only what its pictures meet
        static const bool small = Setting("EDAY_SEEN_SMALL", 1) != 0;
        if (small && !w.bSmall && !w.bCheck) {
            w.bSmall = true;
            w.Cursor = 0;
            return;
        }
        FinishEye(w);
        w.bWanted = true;
        return;
    }
    const FWork::FItem item = w.Items[w.Cursor];
    if (!w.bPlaced) {
        // (the pictures' blocks are brought up to date now and then, and when what hides is all drawn)
        const bool ends = !w.bTested && (!item.bHides || w.bSmall);
        const bool coarsen = ends || (!w.bSmall && item.bHides && w.Cursor % 24 == 23);
        w.bTested = w.bTested || ends;
        lock.unlock();
        if (coarsen)
            w.Pictures.Coarsen();
        const bool hidden = w.Pictures.Hidden(item.Low, item.High);
        lock.lock();
        if (serial != w.Serial)
            return;
        if (hidden || !Place(w, item)) {
            w.Cursor++;
            return;
        }
        w.bPlaced = true;
        w.Slice = 0;
    }
    // (a mesh of many triangles goes in by parts)
    const DWORD slice = w.Slice, count = std::min(item.Count - slice, SliceTriangles);
    lock.unlock();
    const uint32_t* const corners = w.Corners.data() + size_t(slice) * 3;
    const uint32_t points = static_cast<uint32_t>(w.Places.size() / 3), ids = static_cast<uint32_t>(w.Seen.size());
    DWORD kept = 0;
    if (w.bSmall)
        kept = w.Pictures.TestSmall(w.Places.data(), corners, count * 3, item.Drops, item.FirstId + slice, w.Seen.data(), ids);
    else if (item.bHides)
        w.Pictures.Draw(w.Places.data(), sizeof(FLOAT) * 3, points, corners, count * 3, item.Drops, item.FirstId + slice, w.Seen.data(), ids);
    else
        w.Pictures.Test(w.Places.data(), sizeof(FLOAT) * 3, points, corners, count * 3, item.Drops, item.FirstId + slice, w.Seen.data(), ids);
    lock.lock();
    if (serial != w.Serial)
        return;
    GCounts.Small += kept;
    w.Slice += count;
    if (w.Slice >= item.Count) {
        w.bPlaced = false;
        w.Cursor++;
    }
}

int BakeThread(SceSize, void* argument)
{
    FWork& w = **static_cast<FWork**>(argument);
    for (;;) {
        std::unique_lock<std::mutex> lock(GBakeLock);
        if (!w.bActive) {
            // (given up or done: the pictures and the lists of the work are the rendering thread's until it has the next)
            w.bWanted = true;
            lock.unlock();
            sceKernelDelayThread(4000);
            continue;
        }
        const QWORD start = sceKernelGetProcessTimeWide();
        WorkOne(w, lock);
        GCounts.Micros += static_cast<DWORD>(sceKernelGetProcessTimeWide() - start);
    }
    return 0;
}
void MakeWorkers()
{
    if (!GWorkers.empty())
        return;
    const INT count = BakeTourOn() ? std::clamp(Setting("EDAY_TOUR_WORKERS", 6), 1, 12) : 1;
    for (INT i = 0; i < count; i++)
        GWorkers.push_back(std::make_unique<FWork>(static_cast<uint32_t>(Side())));
    if (!OnThread())
        return;
    for (const std::unique_ptr<FWork>& worker : GWorkers) {
        FWork* w = worker.get();
        const SceUID thread = sceKernelCreateThread("seen triangles", BakeThread, 0x1000011f, 256 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
        const int result = thread < 0 ? thread : sceKernelStartThread(thread, sizeof(w), &w);
        std::fprintf(stderr, "bake triangles: on a thread of its own (%x)\n", static_cast<unsigned>(result));
    }
}
}

// some of the id pictures' work, for at most so long. returns what it took (microseconds)
DWORD SeenTrianglesStep(const FScene& scene, const FViewInfo& view, DWORD budgetMicros)
{
    if (!IsOn() || OnThread() || GNodes.empty() || !budgetMicros)
        return 0;
    CENSUS_SCOPE("render/occlusion", "seen triangles: id pictures from the path nodes");
    const QWORD start = sceKernelGetProcessTimeWide();
    const auto spent = [&] { return static_cast<DWORD>(sceKernelGetProcessTimeWide() - start); };
    std::unique_lock<std::mutex> lock(GBakeLock);
    MakeWorkers();
    FWork& w = *GWorkers[0];
    while (spent() < budgetMicros) {
        if (w.bActive)
            WorkOne(w, lock);
        else if (!Arrange(w, scene, view.ViewOrigin))
            break;
    }
    const DWORD took = spent();
    GCounts.Micros += took;
    return took;
}

// once a frame: the lists against where the camera is
void SeenTrianglesFrame(FScene& scene, const FViewInfo& view)
{
    if (!IsOn() || (GNodes.empty() && !BakeTourOn()) || view.ViewOriginW <= 0.f)
        return;
    // (the bake's thread may hold the lock while it reads a mesh: nothing here is so urgent that a frame waits for it, unless
    // it was passed over a few times)
    std::unique_lock<std::mutex> lock(GBakeLock, std::try_to_lock);
    static DWORD passed;
    if (!lock.owns_lock()) {
        if (++passed < 4)
            return;
        lock.lock();
    }
    passed = 0;
    MakeWorkers();
    if (OnThread())
        for (const std::unique_ptr<FWork>& w : GWorkers)
            if (!w->bActive && w->bWanted && !Arrange(*w, scene, view.ViewOrigin))
                break;
    // (a tour only takes pictures: no lists)
    if (BakeTourOn())
        return;
    // a camera whose nearest node is not finished, or is far off, is where no picture was taken from: everything whole
    static const FLOAT cameraReach = static_cast<FLOAT>(Setting("EDAY_SEEN_CAMERA_REACH", static_cast<INT>(CameraReach)));
    static std::vector<QWORD> around;
    around.clear();
    FLOAT nearest = 1.e30f;
    bool nearestDone = false, allDone = true;
    for (size_t i = 0; i < GNodes.size(); i++) {
        const FLOAT x = GNodes[i].X - view.ViewOrigin.X, y = GNodes[i].Y - view.ViewOrigin.Y, z = GNodes[i].Z - view.ViewOrigin.Z;
        const FLOAT distance = x * x + y * y + z * z;
        if (distance > cameraReach * cameraReach && distance >= nearest)
            continue;
        const auto done = GDoneNodes.find(NodeKey(GNodes[i]));
        if (distance < nearest) {
            nearest = distance;
            nearestDone = done != GDoneNodes.end();
        }
        if (distance > cameraReach * cameraReach)
            continue;
        if (done == GDoneNodes.end())
            allDone = false;
        else
            around.push_back(done->second);
    }
    bool outside = nearest > OutsideReach * OutsideReach || !nearestDone || !allDone || around.empty();
    std::sort(around.begin(), around.end());
    around.erase(std::unique(around.begin(), around.end()), around.end());
    const bool moved = around != GCameraNodes;
    if (moved)
        GCameraNodes = around;
    // a camera far from every node (a cinematic's, a turret's): its place is learned and becomes an eye point, here and in
    // the map's file. until its pictures are done the camera there counts as outside. one place a second at most
    static DWORD sinceLearned;
    if (GLoaded && nearest > LearnReach * LearnReach && GLearned.size() < MostLearned && ++sinceLearned >= 30) {
        sinceLearned = 0;
        GLearned.push_back(view.ViewOrigin);
        GNodes.push_back(view.ViewOrigin);
        for (auto& entry : GSections)
            entry.second.bFinal = false;
        outside = true;
        GDirty = true;
        GCounts.Learned++;
    }
    GCounts.Frames++;
    GCounts.OutsideFrames += outside;
    static DWORD frames, lastMeshes;
    const DWORD meshes = GNearSerial;
    // (the scene's meshes are gone through when something changed, and now and then for those that came back)
    if (outside != GOutside || moved || GDirty || meshes != lastMeshes || ++frames % 120 == 0) {
        GOutside = outside;
        GDirty = false;
        lastMeshes = meshes;
        Apply(scene, outside);
    }
    static DWORD reports;
    if (++reports % 600 == 0)
        Report();
}
#endif
