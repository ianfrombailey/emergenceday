// port (vita): what the level's baked file (UnBakeTour.h) leaves out of a frame.
// things: near a path node, a static thing that is far and that none of the nodes around the camera saw is not drawn.
// triangles: a level is built of shared meshes whose backs, undersides and buried parts are never on screen, and the gpu pays
// for every triangle it is given. the nodes are gathered in cells, and a placed copy is drawn with an index list of the
// triangles that the cell around the camera sees, and their neighbours. a cell knows the nodes around it as well, so the next
// cell's lists are made while the last one's still hold. levels stream: a node speaks only for what was in the world when its
// pictures were taken. a camera away from every node, and a level without a file, draw everything whole.
// EDAY_NO_BAKED_VISIBILITY: things stay. EDAY_SEEN=0: triangles stay
#include "UnScenePrivate.h"

#if defined(__vita__)
#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/processmgr.h>
#include <thread>

#include "PortThread.h"
#include "PortCensus.h"
#include "PortStages.h"
#include "UnBakeTour.h"
#include "UnMaterial.h"

// an index list of the triangles of a copy that stay
class FSeenIndexBuffer final : public FIndexBuffer {
public:
    TArray<WORD> Indices;
    // what the indices count from, as the buffer they were taken out of says for their range (the level's own surfaces)
    INT BaseVertex = 0;
    INT GetBaseVertex(INT) const override { return BaseVertex; }
    void InitRHI() override
    {
        SetBufferRHI(IndexBufferRHI, RHICreateIndexBuffer(sizeof(WORD), static_cast<DWORD>(Indices.Num()) * sizeof(WORD), Indices.GetData()).Reference);
    }
};

namespace {

constexpr FLOAT ThingReach = 500.f;   // the nodes this near to the camera speak for things
constexpr FLOAT CameraReach = 400.f;  // and these for triangles: all of them have to be in the file
constexpr FLOAT OutsideReach = 900.f; // a camera farther than this from every node is outside the baked space
constexpr FLOAT KeepNear = 600.f;     // a thing this near is never hidden
constexpr FLOAT ListReach = 400.f, ListLeave = 1500.f; // a copy gets its list this far before its range, and loses it this far behind

INT Setting(const char* name, INT fallback) { return std::getenv(name) ? std::atoi(std::getenv(name)) : fallback; }

// the level's file up to its pages, read once and used as it lies
struct {
    TArray<BYTE> Bytes;
    const FLevelBakeHead* Head = nullptr; // null without a file
    const FLevelBakeNode* Nodes;
    const FLevelBakeDone* Done;
    const BYTE* Sets;
    const FLevelBakeThing* Things;
    const FLevelBakeCopy* Copies;
    const FLevelBakeCell* Cells;
    const BYTE* Seen;
    char Path[64];

    bool Has(DWORD set, DWORD done) const { return Sets[set * Head->SetBytes + done / 8] >> (done % 8) & 1; }
} GBake;
DWORD GBakeSerial = 1; // goes up with every file: what the scene's things remember of the last one is void
DWORD GMap;

// the path nodes of the levels in the world
std::mutex GNodeLock;
TArray<FVector> GNodePlaces; // from the game thread
DWORD GNodeSerial, GNodeMap, GTakenSerial;
struct FNode {
    FVector Place;
    INT Done; // -1 for one the file does not know
};
TArray<FNode> GNodes;

// a mesh of the scene that has a record
struct FSeenCopy {
    FStaticMesh* Mesh;
    const FLevelBakeCopy* Record;
    FSeenIndexBuffer* List;
    // what the mesh had before the list was put in
    const FIndexBuffer* OwnBuffer;
    DWORD OwnFirst, OwnCount;
    INT ListCell;   // the cell the list was made for
    DWORD ListSame; // which bits it was made from
    bool bRefused; // its triangles are not those of the file
};
TArray<FSeenCopy> GCopies;
// lists out of use that the gpu may still read
struct FRetired {
    FSeenIndexBuffer* List;
    DWORD Frame;
};
TArray<FRetired> GRetired;
DWORD GFrame;

// what the nodes around the camera say
enum : BYTE { ThingUnknown, ThingSeen, ThingHidden };
TArray<DWORD> GThingNodes, GCopyNodes; // their numbers, sorted
TArray<BYTE> GThingSays;               // by thing
TArray<BYTE> GSetKnown;                // by set: whether all of GCopyNodes are in it
INT GCell = -1;                        // the cell lists are made for
TArray<INT> GPartOf;                   // by copy record: its part in that cell, -1 for none, or
constexpr INT PartUnseen = -2;         // nothing of it is seen: one triangle stays, a list is never empty
constexpr DWORD SameUnseen = ~0u;

// the cells' pages: the one lists are made from and the one being read, both as large as the largest
struct {
    TArray<BYTE> Bytes[2];
    INT Cell[2] = {-1, -1};
    INT Now = 0;
    INT Asked = -1, Bad = -1; // the cell the reader has, and the last one that could not be read
    const FLevelBakePart* Parts = nullptr; // of the page lists are made from
} GPages;
// the reader. the asking thread writes the request while it is not Busy, the reader while it is
struct {
    std::mutex Lock;
    std::condition_variable Wake;
    std::atomic<bool> Busy{false};
    bool Started = false, Good = false;
    const char* Path;
    DWORD At, Bytes;
    BYTE* To;
} GReader;
DWORD GPagesRead;

void ReaderMain()
{
    port::SetThread("level bake pages", port::FilePriority);
    for (;;) {
        {
            std::unique_lock<std::mutex> lock(GReader.Lock);
            GReader.Wake.wait(lock, [] { return GReader.Busy.load(std::memory_order_acquire); });
        }
        // (opened for every page: a file does not outlast the console's sleep)
        const SceUID file = sceIoOpen(GReader.Path, SCE_O_RDONLY, 0);
        DWORD have = 0;
        if (file >= 0) {
            while (have < GReader.Bytes) {
                const int got = sceIoPread(file, GReader.To + have, GReader.Bytes - have, GReader.At + have);
                if (got <= 0)
                    break;
                have += static_cast<DWORD>(got);
            }
            sceIoClose(file);
        }
        GReader.Good = have == GReader.Bytes;
        GReader.Busy.store(false, std::memory_order_release);
    }
}
void AskPage(INT cell)
{
    const FLevelBakeCell& of = GBake.Cells[cell];
    const INT other = 1 - GPages.Now;
    GPages.Asked = cell;
    GPages.Cell[other] = -1;
    if (!GReader.Started) {
        GReader.Started = true;
        std::thread(ReaderMain).detach();
    }
    {
        const std::lock_guard<std::mutex> lock(GReader.Lock);
        GReader.Path = GBake.Path;
        GReader.At = of.Page;
        GReader.Bytes = of.Bytes;
        GReader.To = &GPages.Bytes[other](0);
        GReader.Busy.store(true, std::memory_order_release);
    }
    GReader.Wake.notify_one();
}
DWORD GetPartsOffset() { return ((GBake.Head->Copies + 7) / 8 + 7) & ~7u; }
// whether a page just read holds what its cell says
bool IsPageWhole(const BYTE* page, const FLevelBakeCell& of)
{
    const DWORD first = GetPartsOffset();
    if (first + of.Parts * sizeof(FLevelBakePart) > of.Bytes)
        return false;
    const auto* const parts = reinterpret_cast<const FLevelBakePart*>(page + first);
    for (DWORD i = 0; i < of.Parts; i++)
        if (parts[i].Copy >= GBake.Head->Copies || parts[i].At > of.Bytes || (GBake.Copies[parts[i].Copy].Triangles + 7) / 8 > of.Bytes - parts[i].At)
            return false;
    return true;
}
// true when the cell's page is in memory. asks for it otherwise, once the reader is free
bool HasPage(INT cell)
{
    if (GReader.Busy.load(std::memory_order_acquire))
        return false;
    const INT other = 1 - GPages.Now;
    if (GPages.Asked >= 0) {
        const INT asked = GPages.Asked;
        GPages.Asked = -1;
        if (GReader.Good && IsPageWhole(&GPages.Bytes[other](0), GBake.Cells[asked])) {
            GPages.Cell[other] = asked;
            GPagesRead++;
        } else {
            GPages.Bad = asked;
            std::fprintf(stderr, "level bake: THE PAGE OF CELL %d COULD NOT BE READ, all is drawn whole there\n", asked);
        }
    }
    if (GPages.Cell[other] == cell)
        return true;
    if (GPages.Bad != cell)
        AskPage(cell);
    return false;
}
void LetPagesGo()
{
    while (GReader.Busy.load(std::memory_order_acquire))
        sceKernelDelayThread(500);
    for (INT i = 0; i < 2; i++) {
        GPages.Bytes[i].Empty();
        GPages.Cell[i] = -1;
    }
    GPages.Now = 0;
    GPages.Asked = GPages.Bad = -1;
    GPages.Parts = nullptr;
}
bool GThingsValid, GOutside = true, GCopiesChanged;

struct {
    DWORD Frames, With, Hidden, Unknown, Floors, Outside, Waited, Met, MetKnown;
} GCounts;
DWORD GListBytes, GRefused;

bool HidesThings()
{
    static const bool on = std::getenv("EDAY_NO_BAKED_VISIBILITY") == nullptr;
    return on;
}
bool HidesTriangles()
{
    static const bool on = Setting("EDAY_SEEN", 1) != 0;
    return on;
}
FLOAT DistanceSquaredTo(const FVector& a, const FVector& b)
{
    const FLOAT x = a.X - b.X, y = a.Y - b.Y, z = a.Z - b.Z;
    return x * x + y * y + z * z;
}
// the record with a key in a sorted part of the file
template <class T, class K>
const T* FindRecord(const T* first, DWORD count, K key)
{
    const T* const at = std::lower_bound(first, first + count, key, [](const T& a, K b) { return a.Key < b; });
    return at != first + count && at->Key == key ? at : nullptr;
}

// the texture streamer's: the things those nodes did not see, by the middle of their bounds, sorted
std::mutex GUnseenLock;
TArray<QWORD> GUnseen;
std::atomic<DWORD> GUnseenAsked{0}, GUnseenPassed{0}, GUnseenVersion{0};
QWORD PlaceKey(const FVector& place)
{
    const auto part = [](FLOAT value) { return static_cast<QWORD>(static_cast<INT>(std::floor(value / 8.f)) & 0x1fffff); };
    return part(place.X) | part(place.Y) << 21 | part(place.Z) << 42;
}
void SetUnseen(const TArray<QWORD>& unseen)
{
    const std::lock_guard<std::mutex> guard(GUnseenLock);
    if (!unseen.Num() && !GUnseen.Num())
        return;
    GUnseen = unseen;
    GUnseenVersion.fetch_add(1, std::memory_order_release);
}
void ForgetThings()
{
    GThingsValid = false;
    GThingNodes.Empty(GThingNodes.Num());
    SetUnseen({});
}

// ---- the copies' lists

void PutOwnBack(FSeenCopy& copy)
{
    if (!copy.List || copy.Mesh->IndexBuffer != copy.List)
        return;
    copy.Mesh->IndexBuffer = copy.OwnBuffer;
    copy.Mesh->FirstIndex = copy.OwnFirst;
    copy.Mesh->NumPrimitives = copy.OwnCount;
}
void DropList(FSeenCopy& copy)
{
    if (!copy.List)
        return;
    PutOwnBack(copy);
    GRetired.AddItem({copy.List, GFrame});
    copy.List = nullptr;
}
void FreeRetired(bool all)
{
    INT kept = 0;
    for (INT i = 0; i < GRetired.Num(); i++) {
        const FRetired old = GRetired(i);
        if (!all && GFrame - old.Frame < 4) {
            GRetired(kept++) = old;
            continue;
        }
        GListBytes -= static_cast<DWORD>(old.List->Indices.Num()) * sizeof(WORD);
        old.List->Release();
        delete old.List;
    }
    GRetired.Remove(kept, GRetired.Num() - kept);
}
void AddCopy(FStaticMesh* mesh)
{
    if (!GBake.Head || mesh->SeenCopy >= 0 || !IsBakedKind(mesh))
        return;
    GCounts.Met++;
    const FLevelBakeCopy* const record = FindRecord(GBake.Copies, GBake.Head->Copies, CopyKey(mesh->PrimitiveSceneInfo->Bounds, mesh->FirstIndex, mesh->NumPrimitives));
    if (!record || record->Triangles != mesh->NumPrimitives)
        return;
    GCounts.MetKnown++;
    mesh->SeenCopy = GCopies.AddItem({mesh, record, nullptr, nullptr, 0, 0, -1, 0, false});
    GCopiesChanged = true;
}
void RemoveCopy(FStaticMesh* mesh)
{
    const INT at = mesh->SeenCopy;
    if (at < 0)
        return;
    DropList(GCopies(at));
    mesh->SeenCopy = -1;
    const INT last = GCopies.Num() - 1;
    if (at != last) {
        GCopies(at) = GCopies(last);
        GCopies(at).Mesh->SeenCopy = at;
    }
    GCopies.Remove(last);
}

// the mesh's own index list with the triangles left out that no node of the cell saw. the mesh has its own range back
void MakeList(FSeenCopy& copy, INT place)
{
    const FStaticMesh& mesh = *copy.Mesh;
    const FLevelBakeCopy& record = *copy.Record;
    FOccluderTriangles from;
    const DWORD first = mesh.FirstIndex, count = mesh.NumPrimitives;
    const WORD* const indices = mesh.PrimitiveSceneInfo->Proxy->GetOccluder(mesh, from) && !from.b32Bit && first + count * 3 <= static_cast<DWORD>(from.NumIndices)
                                    ? static_cast<const WORD*>(from.Indices) + first
                                    : nullptr;
    // (the bits are for one order of the triangles: another one would leave holes)
    if (!indices || SumOfIndices(indices, count * 3) != record.IndexSum) {
        copy.bRefused = true;
        GRefused++;
        return;
    }
    static const bool dropped = Setting("EDAY_SEEN_SHOW_DROPPED", 0) != 0; // dev aid: what is left out instead
    const FLevelBakePart part = place == PartUnseen ? FLevelBakePart{0, 1, 0, SameUnseen} : GPages.Parts[place];
    const BYTE* const bits = &GPages.Bytes[GPages.Now](0) + part.At;
    const auto stays = [&](DWORD t) { return place == PartUnseen ? t == 0 : (bits[t / 8] >> (t % 8) & 1) != 0; };
    const DWORD looked = place == PartUnseen && !dropped ? 1 : count;
    FSeenIndexBuffer* const list = new FSeenIndexBuffer;
    list->Indices.Empty(static_cast<INT>((dropped ? count - part.Kept : part.Kept) * 3));
    for (DWORD t = 0; t < looked; t++)
        if (stays(t) != dropped)
            for (DWORD k = 0; k < 3; k++)
                list->Indices.AddItem(indices[t * 3 + k]);
    if (!list->Indices.Num()) {
        delete list;
        copy.bRefused = true;
        return;
    }
    list->BaseVertex = mesh.IndexBuffer->GetBaseVertex(static_cast<INT>(first));
    list->Init();
    copy.List = list;
    copy.OwnBuffer = mesh.IndexBuffer;
    copy.OwnFirst = first;
    copy.OwnCount = count;
    copy.ListCell = GCell;
    copy.ListSame = part.Same;
    GListBytes += static_cast<DWORD>(list->Indices.Num()) * sizeof(WORD);
}

// ---- the file

void LetGo()
{
    for (INT i = 0; i < GCopies.Num(); i++) {
        DropList(GCopies(i));
        GCopies(i).Mesh->SeenCopy = -1;
    }
    GCopies.Empty();
    FreeRetired(true);
    GCell = -1;
    GPartOf.Empty();
    GCopyNodes.Empty();
    GNodes.Empty();
    ForgetThings();
    GOutside = true;
    LetPagesGo();
    GBake.Head = nullptr;
    GBake.Bytes.Empty();
    GBakeSerial++;
    GRefused = GCounts.Met = GCounts.MetKnown = 0;
}
void LoadMap(FScene& scene, DWORD map)
{
    CENSUS_SCOPE("render/occlusion", "level bake: file read");
    LetGo();
    GMap = map;
    char path[64];
    std::snprintf(path, sizeof(path), "app0:bake/bake-%08x.bin", static_cast<unsigned>(map));
    std::FILE* file = std::fopen(path, "rb");
    if (!file) {
        // (dev: one that is not in the package yet)
        std::snprintf(path, sizeof(path), "ux0:data/emergenceday/bake-%08x.bin", static_cast<unsigned>(map));
        file = std::fopen(path, "rb");
    }
    if (!file) {
        std::fprintf(stderr, "level bake: none for this map (%08x), all is drawn whole\n", static_cast<unsigned>(map));
        return;
    }
    std::fseek(file, 0, SEEK_END);
    const long size = std::ftell(file);
    std::rewind(file);
    FLevelBakeHead head = {};
    size_t at = 0;
    const auto take = [&at](size_t bytes) {
        const size_t start = at;
        at += (bytes + 7) & ~size_t(7);
        return start;
    };
    bool good = std::fread(&head, 1, sizeof(head), file) == sizeof(head) && head.Magic == LevelBakeMagic && head.Version == LevelBakeVersion
        && head.Resident >= sizeof(head) && head.Resident <= static_cast<DWORD>(size) && head.Resident < 16 * 1024 * 1024 && head.LargestPage < 4 * 1024 * 1024;
    if (good) {
        std::rewind(file);
        GBake.Bytes.AddZeroed(static_cast<INT>(head.Resident));
        good = std::fread(&GBake.Bytes(0), 1, head.Resident, file) == head.Resident;
    }
    std::fclose(file);
    if (good) {
        const BYTE* const bytes = &GBake.Bytes(0);
        take(sizeof(head));
        GBake.Nodes = reinterpret_cast<const FLevelBakeNode*>(bytes + take(head.Nodes * sizeof(FLevelBakeNode)));
        GBake.Done = reinterpret_cast<const FLevelBakeDone*>(bytes + take(head.Done * sizeof(FLevelBakeDone)));
        GBake.Sets = bytes + take(size_t(head.Sets) * head.SetBytes);
        GBake.Things = reinterpret_cast<const FLevelBakeThing*>(bytes + take(head.Things * sizeof(FLevelBakeThing)));
        GBake.Copies = reinterpret_cast<const FLevelBakeCopy*>(bytes + take(head.Copies * sizeof(FLevelBakeCopy)));
        GBake.Cells = reinterpret_cast<const FLevelBakeCell*>(bytes + take(head.Cells * sizeof(FLevelBakeCell)));
        GBake.Seen = bytes + take(head.SeenBytes);
        good = at == head.Resident;
        for (DWORD i = 0; i < head.Cells && good; i++)
            good = GBake.Cells[i].Bytes <= head.LargestPage && GBake.Cells[i].Page <= static_cast<DWORD>(size) && GBake.Cells[i].Bytes <= static_cast<DWORD>(size) - GBake.Cells[i].Page;
    }
    if (!good) {
        std::fprintf(stderr, "level bake: %s IS NOT WHOLE, not used\n", path);
        GBake.Bytes.Empty();
        return;
    }
    GBake.Head = reinterpret_cast<const FLevelBakeHead*>(&GBake.Bytes(0));
    std::memcpy(GBake.Path, path, sizeof(path));
    for (TArray<BYTE>& page : GPages.Bytes)
        page.AddZeroed(static_cast<INT>(std::max<DWORD>(head.LargestPage, 1)));
    for (FSetBitIterator it = scene.StaticMeshes.Iterate(); it; ++it)
        if (FStaticMesh* const mesh = scene.StaticMeshes(*it))
            if (HidesTriangles())
                AddCopy(mesh);
    std::fprintf(stderr, "level bake: %s, %u KB in memory with room for two pages of %u: %u nodes (%u with pictures), %u things, %u copies with lists in %u cells; %u of %u meshes in the scene have one\n", path,
                 static_cast<unsigned>((head.Resident + head.LargestPage * 2) / 1024), static_cast<unsigned>(head.LargestPage / 1024), static_cast<unsigned>(head.Nodes), static_cast<unsigned>(head.Done), static_cast<unsigned>(head.Things),
                 static_cast<unsigned>(head.Copies), static_cast<unsigned>(head.Cells), static_cast<unsigned>(GCounts.MetKnown), static_cast<unsigned>(GCounts.Met));
}
// the nodes the game thread handed over
void TakeNodes(FScene& scene)
{
    DWORD map;
    {
        const std::lock_guard<std::mutex> lock(GNodeLock);
        if (GNodeSerial == GTakenSerial)
            return;
        GTakenSerial = GNodeSerial;
        map = GNodeMap;
    }
    if (map != GMap)
        LoadMap(scene, map);
    GNodes.Empty(GNodes.Num());
    if (!GBake.Head)
        return;
    const std::lock_guard<std::mutex> lock(GNodeLock);
    DWORD known = 0;
    for (INT i = 0; i < GNodePlaces.Num(); i++) {
        const FLevelBakeNode* const node = FindRecord(GBake.Nodes, GBake.Head->Nodes, NodeKey(GNodePlaces(i)));
        known += node != nullptr;
        GNodes.AddItem({GNodePlaces(i), node ? static_cast<INT>(node->Done) : -1});
    }
    std::fprintf(stderr, "level bake: %u of %d path nodes in the world are in the file\n", static_cast<unsigned>(known), GNodes.Num());
}

// the finished nodes within a reach of the camera, sorted, each once. false when one there has no pictures: it could see more
// than the others did. at: the nearest finished node of all
bool NodesAround(const FVector& camera, FLOAT reach, TArray<DWORD>& around, FLOAT& nearest, INT* at = nullptr)
{
    around.Empty(around.Num());
    bool all = true;
    nearest = 1.e30f;
    for (INT i = 0; i < GNodes.Num(); i++) {
        const FLOAT distance = DistanceSquaredTo(GNodes(i).Place, camera);
        if (distance < nearest) {
            nearest = distance;
            if (at)
                *at = GNodes(i).Done;
        }
        if (distance > reach * reach)
            continue;
        if (GNodes(i).Done < 0)
            all = false;
        else
            around.AddItem(static_cast<DWORD>(GNodes(i).Done));
    }
    if (around.Num()) {
        std::sort(&around(0), &around(0) + around.Num());
        const INT count = static_cast<INT>(std::unique(&around(0), &around(0) + around.Num()) - &around(0));
        around.Remove(count, around.Num() - count);
    }
    return all;
}
bool IsSame(const TArray<DWORD>& a, const TArray<DWORD>& b)
{
    return a.Num() == b.Num() && (!a.Num() || std::memcmp(&a(0), &b(0), static_cast<size_t>(a.Num()) * sizeof(DWORD)) == 0);
}
// by set: whether all of these nodes are in it
void AskSets(const TArray<DWORD>& nodes, TArray<BYTE>& known)
{
    known.Empty(known.Num());
    known.AddZeroed(static_cast<INT>(GBake.Head->Sets));
    for (DWORD set = 0; set < GBake.Head->Sets; set++) {
        bool all = true;
        for (INT i = 0; i < nodes.Num() && all; i++)
            all = GBake.Has(set, nodes(i));
        known(static_cast<INT>(set)) = all;
    }
}

BYTE AskThing(const FPrimitiveSceneInfo& primitive)
{
    if (primitive.BakeSerial != GBakeSerial) {
        primitive.BakeSerial = GBakeSerial;
        const FLevelBakeThing* const thing = FindRecord(GBake.Things, GBake.Head->Things, ThingKey(primitive.Bounds));
        primitive.BakeThing = thing ? static_cast<INT>(thing - GBake.Things) : -1;
    }
    return primitive.BakeThing < 0 ? static_cast<BYTE>(ThingUnknown) : GThingSays(primitive.BakeThing);
}
// a floor is never hidden: a low wall hides the ground behind it from a man's height, and a camera that stands higher sees it.
// a floor: a thing far wider than it is high
bool IsFloor(const FBoxSphereBounds& bounds) { return bounds.BoxExtent.Z * 6.f < std::max(bounds.BoxExtent.X, bounds.BoxExtent.Y); }

// a thing is hidden when all of the nodes were done with it in the world and none saw it
void AskThings(const FScene& scene)
{
    CENSUS_SCOPE("render/occlusion", "level bake: things asked about at new nodes");
    static TArray<BYTE> known;
    AskSets(GThingNodes, known);
    const INT things = static_cast<INT>(GBake.Head->Things);
    GThingSays.Empty(things);
    GThingSays.AddZeroed(things);
    for (INT i = 0; i < things; i++)
        GThingSays(i) = known(static_cast<INT>(GBake.Things[i].Set)) ? ThingHidden : ThingUnknown;
    for (INT i = 0; i < GThingNodes.Num(); i++) {
        const FLevelBakeDone& done = GBake.Done[GThingNodes(i)];
        const BYTE *at = GBake.Seen + done.At, *const end = at + done.Bytes;
        DWORD number = 0;
        while (at < end) {
            DWORD step = 0;
            for (INT shift = 0; at < end; shift += 7) {
                const BYTE part = *at++;
                step |= static_cast<DWORD>(part & 0x7f) << shift;
                if (!(part & 0x80))
                    break;
            }
            number += step;
            if (number < static_cast<DWORD>(things) && GThingSays(static_cast<INT>(number)) == ThingHidden)
                GThingSays(static_cast<INT>(number)) = ThingSeen;
        }
    }
    GThingsValid = true;
    TArray<QWORD> unseen;
    for (FSetBitIterator it = scene.Primitives.Iterate(); it; ++it) {
        const FPrimitiveSceneInfo* const primitive = scene.Primitives(*it);
        if (primitive && primitive->bStatic && !IsFloor(primitive->Bounds) && AskThing(*primitive) == ThingHidden)
            unseen.AddItem(PlaceKey(primitive->Bounds.Origin));
    }
    if (unseen.Num())
        std::sort(&unseen(0), &unseen(0) + unseen.Num());
    SetUnseen(unseen);
}

void Report()
{
    DWORD lists = 0, own = 0, kept = 0, wanted = 0;
    for (INT i = 0; i < GCopies.Num(); i++) {
        const FSeenCopy& copy = GCopies(i);
        wanted += !GOutside && GCopyNodes.Num() && GSetKnown(static_cast<INT>(copy.Record->Set)) && GCell >= 0 && GPartOf(static_cast<INT>(copy.Record - GBake.Copies)) != -1;
        if (!copy.List || copy.Mesh->IndexBuffer != copy.List)
            continue;
        lists++;
        own += copy.OwnCount;
        kept += copy.Mesh->NumPrimitives;
    }
    std::fprintf(stderr, "level bake in %u frames: %u things hidden a frame in %u frames, %u unknown, %u floors left alone; %u of %u meshes met have a record, %u with a list from here, "
                         "%u drawn by their lists (%u of %u triangles, %u KB), %u REFUSED for other triangles; outside the baked space in %u; %u pages read, whole while waiting for one in %u\n",
                 static_cast<unsigned>(GCounts.Frames), static_cast<unsigned>(GCounts.With ? GCounts.Hidden / GCounts.With : 0), static_cast<unsigned>(GCounts.With),
                 static_cast<unsigned>(GCounts.With ? GCounts.Unknown / GCounts.With : 0), static_cast<unsigned>(GCounts.With ? GCounts.Floors / GCounts.With : 0),
                 static_cast<unsigned>(GCounts.MetKnown), static_cast<unsigned>(GCounts.Met), static_cast<unsigned>(wanted), static_cast<unsigned>(lists),
                 static_cast<unsigned>(kept), static_cast<unsigned>(own), static_cast<unsigned>(GListBytes / 1024), static_cast<unsigned>(GRefused),
                 static_cast<unsigned>(GCounts.Outside), static_cast<unsigned>(GPagesRead), static_cast<unsigned>(GCounts.Waited));
    const DWORD met = GCounts.Met, known = GCounts.MetKnown;
    GCounts = {};
    GCounts.Met = met;
    GCounts.MetKnown = known;
}

}

bool IsBakedKind(const FStaticMesh* mesh)
{
    return mesh && mesh->PrimitiveSceneInfo && mesh->PrimitiveSceneInfo->bStatic && mesh->DepthPriorityGroup == SDPG_World && mesh->Type == PT_TriangleList
        && !mesh->UseDynamicData && !mesh->bWireframe && mesh->IndexBuffer && mesh->MaterialInstance;
}

// (the game thread)
void NoteVisibilityNodes(const FVector* places, INT count, DWORD mapId)
{
    const std::lock_guard<std::mutex> lock(GNodeLock);
    GNodePlaces.Empty(count);
    for (INT i = 0; i < count; i++)
        GNodePlaces.AddItem(places[i]);
    GNodeMap = mapId;
    GNodeSerial++;
}

// a mesh joins the scene or is about to leave it (the rendering thread)
void BakedMeshChanged(FStaticMesh* mesh, bool leaves)
{
    if (leaves)
        RemoveCopy(mesh);
    else if (HidesTriangles())
        AddCopy(mesh);
}

// a scene mesh with the range of its own index buffer, whether a list stands in its place or not: a mesh's proxy hands out its
// triangles by its own buffer and knows nothing of a list
void GetOwnRange(const FStaticMesh& mesh, FMeshElement& own)
{
    own = mesh;
    if (mesh.SeenCopy < 0)
        return;
    const FSeenCopy& copy = GCopies(mesh.SeenCopy);
    if (copy.List && mesh.IndexBuffer == copy.List) {
        own.IndexBuffer = copy.OwnBuffer;
        own.FirstIndex = copy.OwnFirst;
        own.NumPrimitives = copy.OwnCount;
    }
}

// hides the far static things that no node around the camera saw. the frame's own test comes after it and has less to do
void FSceneRenderer::HideByBakedVisibility(FViewInfo& view)
{
    if (view.ViewOriginW <= 0.f || BakeTourOn())
        return;
    TakeNodes(*Scene);
    if (!GBake.Head || !HidesThings())
        return;
    CENSUS_SCOPE("render/occlusion", "level bake: things hidden");
    static TArray<DWORD> around;
    FLOAT nearest;
    if (!NodesAround(view.ViewOrigin, ThingReach, around, nearest) || !around.Num()) {
        if (GThingsValid)
            ForgetThings();
        return;
    }
    if (!GThingsValid || !IsSame(around, GThingNodes)) {
        GThingNodes = around;
        AskThings(*Scene);
    }
    for (FSetBitIterator it(view.PrimitiveFrustumMap); it; ++it) {
        const FPrimitiveSceneInfo* const primitive = Scene->Primitives(*it);
        if (!primitive || !primitive->bStatic || !view.PrimitiveVisibilityMap.IsSet(*it) || primitive->Proxy->GetDepthPriorityGroup(&view) != SDPG_World)
            continue;
        const FBoxSphereBounds& bounds = primitive->Bounds;
        const FLOAT reach = bounds.SphereRadius + KeepNear;
        if (DistanceSquaredTo(bounds.Origin, view.ViewOrigin) < reach * reach)
            continue;
        const BYTE said = AskThing(*primitive);
        if (said == ThingUnknown) {
            GCounts.Unknown++;
        } else if (said == ThingHidden) {
            if (IsFloor(bounds)) {
                GCounts.Floors++;
                continue;
            }
            HidePrimitive(view, *it, 1);
            GCounts.Hidden++;
        }
    }
    GCounts.With++;
}

// once a frame when its visibility is settled: the copies' lists against where the camera is
void LevelBakeStep(FScene& scene, const FViewInfo& view)
{
    if (view.ViewOriginW <= 0.f)
        return;
    if (BakeTourOn())
        return BakeTourStep(scene, view);
    if (!GBake.Head)
        return;
    CENSUS_SCOPE("render/occlusion", "level bake: triangle lists looked after");
    STAGE_SCOPE("render: triangle lists looked after");
    GFrame++;
    FreeRetired(false);
    static TArray<DWORD> around;
    FLOAT nearest;
    INT node = -1;
    const bool all = NodesAround(view.ViewOrigin, CameraReach, around, nearest, &node);
    // (a camera whose nearest node is farther off than the reach: that one alone speaks for it, up to OutsideReach)
    if (!around.Num() && all && node >= 0 && nearest <= OutsideReach * OutsideReach)
        around.AddItem(static_cast<DWORD>(node));
    const bool outside = !all || !around.Num() || node < 0;
    bool changed = outside != GOutside || !IsSame(around, GCopyNodes);
    GOutside = outside;
    if (changed) {
        GCopyNodes = around;
        AskSets(GCopyNodes, GSetKnown);
    }
    GCounts.Outside += outside;
    // the lists go over to the nearest node's cell when the last one does not hold here any more, or the camera stayed for a while
    const auto holds = [](INT cell) { return cell >= 0 && GSetKnown(static_cast<INT>(GBake.Cells[cell].Set)); };
    static DWORD elsewhere;
    if (!outside) {
        const INT cell = static_cast<INT>(GBake.Done[node].Cell);
        elsewhere = cell == GCell ? 0 : elsewhere + 1;
        // (the page is asked for at the first step out of the cell, while the last one's lists still hold)
        const bool ready = cell != GCell && HasPage(cell);
        GCounts.Waited += !ready && !holds(GCell);
        if (ready && (elsewhere > 15 || !holds(GCell))) {
            GCell = cell;
            GPages.Now = 1 - GPages.Now;
            changed = true;
            GPartOf.Empty(static_cast<INT>(GBake.Head->Copies));
            GPartOf.AddZeroed(static_cast<INT>(GBake.Head->Copies));
            const FLevelBakeCell& now = GBake.Cells[cell];
            const BYTE* const unseen = &GPages.Bytes[GPages.Now](0);
            GPages.Parts = reinterpret_cast<const FLevelBakePart*>(unseen + GetPartsOffset());
            for (INT i = 0; i < GPartOf.Num(); i++)
                GPartOf(i) = unseen[i / 8] >> (i % 8) & 1 ? PartUnseen : -1;
            for (DWORD i = 0; i < now.Parts; i++)
                GPartOf(static_cast<INT>(GPages.Parts[i].Copy)) = static_cast<INT>(i);
        }
    }
    const bool cellHolds = !outside && holds(GCell);
    // all copies when something changed or lists are still to be made, else a sixteenth of them: those that come near and go far
    static const DWORD mostBytes = static_cast<DWORD>(Setting("EDAY_SEEN_LIST_KB", 6144)) * 1024u;
    static INT cursor;
    const INT count = GCopies.Num();
    INT left = changed || GCopiesChanged ? count : (count + 15) / 16;
    GCopiesChanged = false;
    INT makes = 12;
    for (; left > 0; left--) {
        if (++cursor >= count)
            cursor = 0;
        FSeenCopy& copy = GCopies(cursor);
        const bool known = !outside && GSetKnown(static_cast<INT>(copy.Record->Set));
        if (copy.List && !(known && holds(copy.ListCell)))
            PutOwnBack(copy);
        const FBoxSphereBounds& bounds = copy.Mesh->PrimitiveSceneInfo->Bounds;
        const FLOAT distance = std::sqrt(DistanceSquaredTo(bounds.Origin, view.ViewOrigin));
        const FLOAT from = std::sqrt(std::max(copy.Mesh->MinDrawDistanceSquared, 0.f)), to = std::sqrt(std::min(copy.Mesh->MaxDrawDistanceSquared, 1.e12f));
        if (copy.List && (distance > to + ListLeave || distance < from - ListLeave)) {
            DropList(copy);
            continue;
        }
        if (!known || copy.bRefused || !cellHolds)
            continue;
        const INT place = GCell >= 0 ? GPartOf(static_cast<INT>(copy.Record - GBake.Copies)) : -1;
        if (copy.List && copy.ListCell != GCell) {
            if (place == -1) {
                if (!holds(copy.ListCell))
                    DropList(copy);
            } else if ((place == PartUnseen ? SameUnseen : GPages.Parts[place].Same) == copy.ListSame) {
                copy.ListCell = GCell;
            }
        }
        if (place != -1 && (!copy.List || copy.ListCell != GCell) && distance < to + ListReach && distance > from - ListReach) {
            const DWORD kept = place == PartUnseen ? 1 : GPages.Parts[place].Kept;
            if (makes <= 0) {
                GCopiesChanged = true;
            } else if (GListBytes + kept * 6 <= mostBytes) {
                DropList(copy);
                MakeList(copy, place);
                makes--;
            }
        }
        if (copy.List && copy.Mesh->IndexBuffer != copy.List && holds(copy.ListCell)) {
            copy.Mesh->IndexBuffer = copy.List;
            copy.Mesh->FirstIndex = 0;
            copy.Mesh->NumPrimitives = static_cast<DWORD>(copy.List->Indices.Num() / 3);
        }
    }
    if (++GCounts.Frames >= 600)
        Report();
}

// the texture streamer's question (the game thread): is the thing whose bounds have this middle and radius one that the nodes
// around the camera did not see. never for one near the camera, as the hiding itself leaves those. EDAY_STREAM_UNSEEN=1: no
UBOOL IsUnseenByBakedNodes(const FVector& center, FLOAT radius, const FVector& viewOrigin)
{
    static const UBOOL bOff = std::getenv("EDAY_STREAM_UNSEEN") != nullptr;
    if (bOff)
        return 0;
    const FLOAT reach = radius + KeepNear;
    if (DistanceSquaredTo(center, viewOrigin) < reach * reach)
        return 0;
    GUnseenAsked.fetch_add(1, std::memory_order_relaxed);
    // (the asking thread's own copy, taken anew when the set changed: a lock for every instance would cost the game thread)
    static TArray<QWORD> mine;
    static DWORD have = 0;
    if (const DWORD now = GUnseenVersion.load(std::memory_order_acquire); now != have) {
        const std::lock_guard<std::mutex> guard(GUnseenLock);
        mine = GUnseen;
        have = GUnseenVersion.load(std::memory_order_relaxed);
    }
    if (!mine.Num() || !std::binary_search(&mine(0), &mine(0) + mine.Num(), PlaceKey(center)))
        return 0;
    GUnseenPassed.fetch_add(1, std::memory_order_relaxed);
    return 1;
}
// (for the streamer's line: instances asked about and passed over since the last call)
void TakeUnseenCounts(DWORD& asked, DWORD& passed)
{
    asked = GUnseenAsked.exchange(0);
    passed = GUnseenPassed.exchange(0);
}
#endif
