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
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <mutex>
#include <string>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/processmgr.h>
#include <thread>

#include "PortCondition.h"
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
constexpr FLOAT TrustReach = 300.f;   // and one farther than this gets whole meshes: what it sees no node can answer for
constexpr FLOAT CutsceneReach = 200.f; // a cutscene camera's place speaks for one this near only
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
constexpr DWORD MostResident = 16 * 1024 * 1024;
DWORD GBakeSerial = 1; // goes up with every file: what the scene's things remember of the last one is void
DWORD GMap;

// the path nodes of the levels in the world
std::mutex GNodeLock;
TArray<FVector> GNodePlaces; // from the game thread
DWORD GNodeSerial, GNodeMap, GTakenSerial;
struct FNode {
    FVector Place;
    INT Done; // -1 for one the file does not know
    bool bCamera; // the file's own, where a cutscene's camera was
};
TArray<FNode> GNodes;

// a mesh of the scene that has a record
// (what every look at the copies needs stands here: the meshes themselves are not in the cache)
struct FSeenCopy {
    FStaticMesh* Mesh;
    INT Record; // its number
    DWORD Set;  // the record's
    FVector Origin;
    FLOAT From, To; // the distances it is drawn between
    FSeenIndexBuffer* List;
    // what the mesh had before the list was put in
    const FIndexBuffer* OwnBuffer;
    DWORD OwnFirst, OwnCount;
    INT ListCell;   // the cell the list was made for
    DWORD ListSame; // which bits it was made from
    bool bTwins;   // several records have its key: the right one is still to be found
    bool bSettled; // its triangles are those of its record
    bool bRefused; // they are those of none
    INT Piece;     // its level's place in GPieces
};
TArray<FSeenCopy> GCopies;
// a streamed level with meshes of the baked kind in the scene now, and how many of them have a record
struct FPiece {
    FName Name;
    INT Live, LiveKnown;
};
TArray<FPiece> GPieces;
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
    DWORD BadAt = 0;          // the frame of that: it is asked for again later, a suspend can cost one read
    const FLevelBakePart* Parts = nullptr; // of the page lists are made from
} GPages;
// the reader. the asking thread writes the request while it is not Busy, the reader while it is
struct {
    std::mutex Lock;
    port::Condition Wake; // (the library's can lose a wake, and no page would come again)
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
            GPages.BadAt = GFrame;
            std::fprintf(stderr, "level bake: THE PAGE OF CELL %d COULD NOT BE READ, all is drawn whole there\n", asked);
        }
    }
    if (GPages.Cell[other] == cell)
        return true;
    if (GPages.Bad != cell || GFrame - GPages.BadAt > 300)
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
    DWORD Frames, With, Hidden, Unknown, Floors, Far, Outside, Waited, Met, MetKnown;
} GCounts;
DWORD GListBytes, GRefused, GNoRecord;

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
bool IsFloor(const FBoxSphereBounds& bounds);
DWORD GFloorsWhole;
bool KeepsAllAsFloor(const FStaticMesh* mesh)
{
    // a floor keeps all its triangles: the ground a low wall hides from every node is seen by a camera that stands higher or
    // elsewhere. EDAY_FLOOR_LISTS=1: floors take lists as other meshes do
    static const bool floorLists = Setting("EDAY_FLOOR_LISTS", 0) != 0;
    return !floorLists && IsFloor(mesh->PrimitiveSceneInfo->Bounds);
}
INT PieceOf(const FStaticMesh* mesh)
{
    static INT last;
    const FName name = mesh->PrimitiveSceneInfo->LevelName;
    if (last < GPieces.Num() && GPieces(last).Name == name)
        return last;
    for (last = 0; last < GPieces.Num(); last++)
        if (GPieces(last).Name == name)
            return last;
    return last = GPieces.AddItem({name, 0, 0});
}
// a counted mesh leaves the scene: the same questions as when it came
void NotePieceLeft(const FStaticMesh* mesh)
{
    if (!GBake.Head || !IsBakedKind(mesh) || KeepsAllAsFloor(mesh))
        return;
    FPiece& piece = GPieces(PieceOf(mesh));
    piece.Live = std::max(piece.Live - 1, 0);
    if (mesh->SeenCopy >= 0)
        piece.LiveKnown = std::max(piece.LiveKnown - 1, 0);
}
void AddCopy(FStaticMesh* mesh)
{
    if (!GBake.Head || mesh->SeenCopy >= 0 || !IsBakedKind(mesh))
        return;
    if (KeepsAllAsFloor(mesh)) {
        GFloorsWhole++;
        return;
    }
    GCounts.Met++;
    const INT piece = PieceOf(mesh);
    GPieces(piece).Live++;
    const FLevelBakeCopy* const record = FindRecord(GBake.Copies, GBake.Head->Copies, CopyKey(mesh->PrimitiveSceneInfo->Bounds, mesh->FirstIndex, mesh->NumPrimitives));
    if (!record || record->Triangles != mesh->NumPrimitives)
        return;
    GCounts.MetKnown++;
    GPieces(piece).LiveKnown++;
    const bool twins = record + 1 != GBake.Copies + GBake.Head->Copies && record[1].Key == record->Key;
    mesh->SeenCopy = GCopies.AddItem({mesh, static_cast<INT>(record - GBake.Copies), record->Set, mesh->PrimitiveSceneInfo->Bounds.Origin,
                                      std::sqrt(std::max(mesh->MinDrawDistanceSquared, 0.f)), std::sqrt(std::min(mesh->MaxDrawDistanceSquared, 1.e12f)), nullptr, nullptr, 0, 0, -1, 0,
                                      twins, false, false, piece});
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

// a mesh's own indices, with what they count from. null when they cannot be had
const WORD* GetIndices(const FStaticMesh& mesh, FOccluderTriangles& from)
{
    return mesh.NumPrimitives && mesh.PrimitiveSceneInfo->Proxy->GetOccluder(mesh, from) && !from.b32Bit && mesh.FirstIndex + mesh.NumPrimitives * 3 <= static_cast<DWORD>(from.NumIndices)
               ? static_cast<const WORD*>(from.Indices) + mesh.FirstIndex
               : nullptr;
}
// finds which of the records with its key a copy is, by its indices and by where its first triangle stands. the bits of a record
// are for one order of one part's triangles: with any other they would leave holes, so a copy that is none of them stays whole.
// EDAY_BAKE_ANY_PLACE=1: the first record of the key does, as long as the indices agree
void SettleCopy(FSeenCopy& copy)
{
    static const bool anyPlace = Setting("EDAY_BAKE_ANY_PLACE", 0) != 0;
    const FStaticMesh& mesh = *copy.Mesh;
    copy.bTwins = false;
    FOccluderTriangles from;
    const WORD* const indices = GetIndices(mesh, from);
    const DWORD count = mesh.NumPrimitives, sum = indices ? SumOfIndices(indices, count * 3) : 0;
    DWORD place = 0;
    const auto corner = [&](DWORD i) { return from.Vertices + size_t(indices[i] + static_cast<DWORD>(from.BaseVertex)) * static_cast<size_t>(from.Stride); };
    if (indices)
        place = PlaceOf(mesh.LocalToWorld, corner(0), corner(1), corner(2));
    const QWORD key = GBake.Copies[copy.Record].Key;
    const FLevelBakeCopy* moved = nullptr;
    INT found = -1;
    for (DWORD i = static_cast<DWORD>(copy.Record); indices && i < GBake.Head->Copies && GBake.Copies[i].Key == key && found < 0; i++) {
        const FLevelBakeCopy& record = GBake.Copies[i];
        if (record.Triangles != count)
            continue;
        const bool here = anyPlace || IsSamePlace(record.Place, place);
        if (here && record.IndexSum == sum)
            found = static_cast<INT>(i);
        else if (here)
            moved = &record;
    }
    if (found >= 0) {
        copy.Record = found;
        copy.Set = GBake.Copies[found].Set;
        copy.bSettled = true;
        return;
    }
    copy.bRefused = true;
    // (a part whose neighbour alone has a record is no fault. one at its record's place with other indices is)
    if (indices && !moved) {
        GNoRecord++;
        return;
    }
    if (++GRefused <= 48) {
        const FLevelBakeCopy& record = moved ? *moved : GBake.Copies[copy.Record];
        std::fprintf(stderr, "bake refused %08x: record %08x%08x at %.0f %.0f %.0f, %u triangles from index %u (the file has %u), sum %08x for %08x, place %08x for %08x\n", static_cast<unsigned>(GMap),
                     static_cast<unsigned>(key >> 32), static_cast<unsigned>(key), copy.Origin.X, copy.Origin.Y, copy.Origin.Z, static_cast<unsigned>(count), static_cast<unsigned>(mesh.FirstIndex),
                     static_cast<unsigned>(record.Triangles), static_cast<unsigned>(sum), static_cast<unsigned>(record.IndexSum), static_cast<unsigned>(place), static_cast<unsigned>(record.Place));
    }
}

// the mesh's own index list with the triangles left out that no node of the cell saw. the mesh has its own range back
void MakeList(FSeenCopy& copy, INT place)
{
    const FStaticMesh& mesh = *copy.Mesh;
    FOccluderTriangles from;
    const DWORD first = mesh.FirstIndex, count = mesh.NumPrimitives;
    const WORD* const indices = GetIndices(mesh, from);
    if (!indices) {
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
    GPieces.Empty();
    FreeRetired(true);
    GCell = -1;
    GPartOf.Empty();
    GCopyNodes.Empty();
    GNodes.Empty();
    ForgetThings();
    GOutside = true;
    LetPagesGo();
    GBake.Head = nullptr;
    GBakeSerial++;
    GRefused = GNoRecord = GCounts.Met = GCounts.MetKnown = 0;
}
// the file's memory is one piece of up to 3 MB. it is taken once, for the largest file of the package, and kept: after hours of play
// there may be no such piece when a checkpoint has been loaded
void KeepRoom(DWORD bytes)
{
    static bool looked;
    if (!looked) {
        looked = true;
        if (DIR* const folder = opendir("app0:bake")) {
            while (const dirent* const entry = readdir(folder)) {
                FLevelBakeHead head = {};
                std::FILE* const file = std::strncmp(entry->d_name, "bake-", 5) ? nullptr : std::fopen((std::string("app0:bake/") + entry->d_name).c_str(), "rb");
                if (!file)
                    continue;
                if (std::fread(&head, 1, sizeof(head), file) == sizeof(head) && head.Magic == LevelBakeMagic && head.Version == LevelBakeVersion && head.Resident < MostResident)
                    bytes = std::max(bytes, head.Resident);
                std::fclose(file);
            }
            closedir(folder);
        }
    }
    if (static_cast<DWORD>(GBake.Bytes.Num()) >= bytes)
        return;
    GBake.Bytes.Empty();
    GBake.Bytes.AddZeroed(static_cast<INT>(bytes));
    std::fprintf(stderr, "level bake: %u KB kept for the files\n", static_cast<unsigned>(bytes / 1024));
}
void LoadMap(FScene& scene, DWORD map)
{
    CENSUS_SCOPE("render/occlusion", "level bake: file read");
    LetGo();
    KeepRoom(0);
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
    // (the c library's buffer is 1 KB on the vita, and a large read goes through it a piece at a time)
    std::setvbuf(file, nullptr, _IONBF, 0);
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
        && head.Resident >= sizeof(head) && head.Resident <= static_cast<DWORD>(size) && head.Resident < MostResident && head.LargestPage < 4 * 1024 * 1024;
    if (good) {
        std::rewind(file);
        KeepRoom(head.Resident);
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
// a node's record by its place. the tour's places carry two digits: a node at the edge of a key's cube may stand in the next one
const FLevelBakeNode* FindNode(const FVector& place)
{
    if (const FLevelBakeNode* const node = FindRecord(GBake.Nodes, GBake.Head->Nodes, NodeKey(place)))
        return node;
    constexpr FLOAT Rounding = 0.01f;
    for (INT i = 0; i < 27; i++) {
        const FVector near = MakeVector(place.X + static_cast<FLOAT>(i % 3 - 1) * Rounding, place.Y + static_cast<FLOAT>(i / 3 % 3 - 1) * Rounding, place.Z + static_cast<FLOAT>(i / 9 - 1) * Rounding);
        if (NodeKey(near) != NodeKey(place))
            if (const FLevelBakeNode* const node = FindRecord(GBake.Nodes, GBake.Head->Nodes, NodeKey(near)))
                return node;
    }
    return nullptr;
}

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
    DWORD known = 0, unknown = 0;
    for (INT i = 0; i < GNodePlaces.Num(); i++) {
        const FLevelBakeNode* const node = FindNode(GNodePlaces(i));
        // (the map that holds the chapters has one start for players, at the origin and in no level: it speaks for nothing)
        if (!node && GNodePlaces(i).X == 0.f && GNodePlaces(i).Y == 0.f && GNodePlaces(i).Z == 0.f)
            continue;
        known += node != nullptr;
        GNodes.AddItem({GNodePlaces(i), node ? static_cast<INT>(node->Done) : -1, false});
        if (!node && unknown++ < 4)
            std::fprintf(stderr, "level bake: no path node in the file at %.2f %.2f %.2f\n", GNodePlaces(i).X, GNodePlaces(i).Y, GNodePlaces(i).Z);
    }
    const INT paths = GNodes.Num();
    const auto part = [](QWORD key, INT shift) { return (static_cast<FLOAT>(static_cast<INT>(static_cast<DWORD>(key >> shift) << 11) >> 11) + 0.5f) * 16.f; };
    for (DWORD i = 0; i < GBake.Head->Nodes; i++)
        if (const FLevelBakeNode& node = GBake.Nodes[i]; node.Camera)
            GNodes.AddItem({MakeVector(part(node.Key, 0), part(node.Key, 21), part(node.Key, 42)), static_cast<INT>(node.Done), true});
    std::fprintf(stderr, "level bake: %u of %d path nodes in the world are in the file, and %d places of cutscene cameras\n", static_cast<unsigned>(known), paths, GNodes.Num() - paths);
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
        if (GNodes(i).bCamera && distance > CutsceneReach * CutsceneReach)
            continue;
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
// the camera stands in the cell of its lists: the page of the one it walks to is read before it gets there.
// EDAY_BAKE_AHEAD=<frames>: how far ahead, 0 for none
void ReadAhead(const FVector& eye)
{
    constexpr DWORD Every = 8;
    static const INT ahead = Setting("EDAY_BAKE_AHEAD", 40);
    static FVector last;
    if (ahead <= 0 || GFrame % Every)
        return;
    const FVector step = {eye.X - last.X, eye.Y - last.Y, eye.Z - last.Z};
    last = eye;
    const FLOAT size = std::sqrt(step.X * step.X + step.Y * step.Y + step.Z * step.Z), times = static_cast<FLOAT>(ahead) / static_cast<FLOAT>(Every);
    // (a cut, or a camera that stands)
    if (size < 8.f || size > 500.f)
        return;
    const FVector there = {eye.X + step.X * times, eye.Y + step.Y * times, eye.Z + step.Z * times};
    FLOAT nearest = OutsideReach * OutsideReach;
    INT node = -1;
    for (INT i = 0; i < GNodes.Num(); i++) {
        const FLOAT distance = DistanceSquaredTo(GNodes(i).Place, there);
        if (distance < nearest) {
            nearest = distance;
            node = GNodes(i).Done;
        }
    }
    if (node < 0)
        return;
    if (const INT cell = static_cast<INT>(GBake.Done[node].Cell); cell != GCell && GPages.Bad != cell)
        HasPage(cell);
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

// the places the camera is at, for the next bake to look from (scratch/hwseen.py reads the lines): one for each cube of 64 units
// that it comes to, twelve to a line. EDAY_BAKE_EYES=0: none
void NoteEye(const FVector& eye)
{
    static const bool on = Setting("EDAY_BAKE_EYES", 1) != 0;
    static DWORD met[4096], map; // by hash: a place that lost its slot is only told again
    static char line[400];
    static INT length, count;
    const auto tell = [] {
        if (count)
            std::fprintf(stderr, "bake eyes %08x:%s\n", static_cast<unsigned>(map), line);
        length = count = 0;
    };
    if (!on)
        return;
    if (map != GMap) {
        tell();
        map = GMap;
        std::memset(met, 0, sizeof(met));
    }
    const auto step = [](FLOAT place) { return static_cast<DWORD>(static_cast<INT>(std::floor(place * (1.f / 64.f)))); };
    const DWORD hash = (step(eye.X) * 73856093u ^ step(eye.Y) * 19349663u ^ step(eye.Z) * 83492791u) | 1u;
    DWORD& slot = met[(hash * 2654435761u) >> 20];
    if (slot == hash)
        return;
    slot = hash;
    char place[128];
    const INT size = std::snprintf(place, sizeof(place), " %.0f %.0f %.0f;", eye.X, eye.Y, eye.Z);
    // a camera thrown far out of the world has too many digits for the line, and nothing is baked there
    if (size < 0 || size > 32)
        return;
    std::memcpy(line + length, place, static_cast<size_t>(size) + 1);
    length += size;
    if (++count == 12)
        tell();
}

// up to six of the pieces a question picks, by name, and how many there are
template <class T>
DWORD NamePieces(char* text, size_t room, T picks)
{
    DWORD count = 0;
    size_t at = 0;
    text[0] = 0;
    for (INT i = 0; i < GPieces.Num(); i++) {
        if (!picks(i) || count++ >= 6)
            continue;
        const FString name = GPieces(i).Name.ToString();
        if (at && at + 2 < room) {
            text[at++] = ',';
            text[at++] = ' ';
        }
        for (INT c = 0; c < name.Len() && at + 1 < room; c++)
            text[at++] = static_cast<char>((*name)[c]);
        text[at] = 0;
    }
    return count;
}

void Report()
{
    DWORD lists = 0, own = 0, kept = 0, wanted = 0;
    // by piece: whether one of its copies was in the world of a node around the camera
    static TArray<BYTE> here;
    here.Empty(GPieces.Num());
    here.AddZeroed(GPieces.Num());
    const bool asks = !GOutside && GCopyNodes.Num();
    for (INT i = 0; i < GCopies.Num(); i++) {
        const FSeenCopy& copy = GCopies(i);
        if (asks && GSetKnown(static_cast<INT>(copy.Set)))
            here(copy.Piece) = 1;
        wanted += !GOutside && GCopyNodes.Num() && GSetKnown(static_cast<INT>(copy.Set)) && GCell >= 0 && GPartOf(copy.Record) != -1;
        if (!copy.List || copy.Mesh->IndexBuffer != copy.List)
            continue;
        lists++;
        own += copy.OwnCount;
        kept += copy.Mesh->NumPrimitives;
    }
    std::fprintf(stderr, "level bake in %u frames: %u things hidden a frame in %u frames, %u unknown, %u floors left alone; %u of %u meshes met have a record, %u with a list from here, "
                         "%u drawn by their lists (%u of %u triangles, %u KB), %u REFUSED for other triangles, %u whose neighbour alone has a record; outside the baked space in %u (%u too far from its places); %u pages read, whole while waiting for one in %u; %u floors met keep all their triangles\n",
                 static_cast<unsigned>(GCounts.Frames), static_cast<unsigned>(GCounts.With ? GCounts.Hidden / GCounts.With : 0), static_cast<unsigned>(GCounts.With),
                 static_cast<unsigned>(GCounts.With ? GCounts.Unknown / GCounts.With : 0), static_cast<unsigned>(GCounts.With ? GCounts.Floors / GCounts.With : 0),
                 static_cast<unsigned>(GCounts.MetKnown), static_cast<unsigned>(GCounts.Met), static_cast<unsigned>(wanted), static_cast<unsigned>(lists),
                 static_cast<unsigned>(kept), static_cast<unsigned>(own), static_cast<unsigned>(GListBytes / 1024), static_cast<unsigned>(GRefused), static_cast<unsigned>(GNoRecord),
                 static_cast<unsigned>(GCounts.Outside), static_cast<unsigned>(GCounts.Far), static_cast<unsigned>(GPagesRead), static_cast<unsigned>(GCounts.Waited), static_cast<unsigned>(GFloorsWhole));
    // the gaps of a bake by name: a piece the tour never wrote, and one it wrote but not for the nodes around the camera
    char bare[256], elsewhere[256];
    const DWORD bareCount = NamePieces(bare, sizeof(bare), [](INT i) { return GPieces(i).Live > 0 && !GPieces(i).LiveKnown; });
    const DWORD elsewhereCount = asks ? NamePieces(elsewhere, sizeof(elsewhere), [](INT i) { return GPieces(i).LiveKnown > 0 && !here(i); }) : 0;
    if (bareCount || elsewhereCount)
        std::fprintf(stderr, "level bake gaps: %u pieces loaded without a record for any mesh (%s); %u with records that no node here was done with (%s)\n",
                     static_cast<unsigned>(bareCount), bare, static_cast<unsigned>(elsewhereCount), elsewhereCount ? elsewhere : "");
    const DWORD met = GCounts.Met, known = GCounts.MetKnown;
    GCounts = {};
    GCounts.Met = met;
    GCounts.MetKnown = known;
}

}

bool IsBakedKind(const FStaticMesh* mesh)
{
    return mesh && mesh->PrimitiveSceneInfo && mesh->PrimitiveSceneInfo->bStatic && mesh->DepthPriorityGroup == SDPG_World && mesh->Type == PT_TriangleList
        && !mesh->UseDynamicData && !mesh->bWireframe && !mesh->bPastBake && mesh->IndexBuffer && mesh->MaterialInstance;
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
    if (leaves) {
        NotePieceLeft(mesh);
        RemoveCopy(mesh);
    }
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

// far static things that no node around the camera saw are hidden. it is asked before anything else of the thing is looked at
UBOOL FSceneRenderer::AsksBakedVisibility(const FViewInfo& view)
{
    if (view.ViewOriginW <= 0.f || BakeTourOn())
        return 0;
    TakeNodes(*Scene);
    if (!GBake.Head || !HidesThings())
        return 0;
    static TArray<DWORD> around;
    FLOAT nearest;
    if (!NodesAround(view.ViewOrigin, ThingReach, around, nearest) || !around.Num()) {
        if (GThingsValid)
            ForgetThings();
        return 0;
    }
    if (!GThingsValid || !IsSame(around, GThingNodes)) {
        GThingNodes = around;
        AskThings(*Scene);
    }
    GCounts.With++;
    return 1;
}
UBOOL FSceneRenderer::IsHiddenByBake(const FViewInfo& view, const FPrimitiveSceneInfo* primitive, const FScene::FPlace& place)
{
    const FLOAT reach = place.Radius + KeepNear;
    if (!place.bStatic || DistanceSquaredTo(place.Origin, view.ViewOrigin) < reach * reach)
        return 0;
    const BYTE said = AskThing(*primitive);
    if (said == ThingUnknown)
        GCounts.Unknown++;
    if (said != ThingHidden || primitive->Proxy->GetDepthPriorityGroup(&view) != SDPG_World)
        return 0;
    if (IsFloor(primitive->Bounds)) {
        GCounts.Floors++;
        return 0;
    }
    GCounts.Hidden++;
    return 1;
}

// once a frame when its visibility is settled: the copies' lists against where the camera is
void LevelBakeStep(FScene& scene, const FViewInfo& view)
{
    if (view.ViewOriginW <= 0.f)
        return;
    if (BakeTourOn())
        return BakeTourStep(scene, view);
    NoteEye(view.ViewOrigin);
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
    // (a hole is worse than a slow spot. the log names the place, which the next bake takes in. EDAY_BAKE_TRUST=n: the distance)
    static const FLOAT trust = static_cast<FLOAT>(Setting("EDAY_BAKE_TRUST", static_cast<INT>(TrustReach)));
    const bool far = node >= 0 && nearest > trust * trust;
    if (far) {
        around.Empty();
        static DWORD told;
        static FVector last{1.e9f, 0.f, 0.f};
        GCounts.Far++;
        if (told < 60 && DistanceSquaredTo(last, view.ViewOrigin) > 200.f * 200.f) {
            told++;
            last = view.ViewOrigin;
            std::fprintf(stderr, "bake: no place near the camera at %.0f %.0f %.0f, the nearest is %.0f units off: drawn whole\n", static_cast<double>(last.X), static_cast<double>(last.Y),
                         static_cast<double>(last.Z), static_cast<double>(std::sqrt(nearest)));
        }
    }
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
        if (cell == GCell)
            ReadAhead(view.ViewOrigin);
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
        if (copy.bTwins)
            SettleCopy(copy);
        const bool known = !outside && GSetKnown(static_cast<INT>(copy.Set));
        if (copy.List && !(known && holds(copy.ListCell)))
            PutOwnBack(copy);
        const INT place = known && !copy.bRefused && cellHolds && GCell >= 0 ? GPartOf(copy.Record) : -1;
        // (without a list and with none to make: most of them)
        if (!copy.List && place == -1)
            continue;
        const FLOAT distance = std::sqrt(DistanceSquaredTo(copy.Origin, view.ViewOrigin)), from = copy.From, to = copy.To;
        if (copy.List && (distance > to + ListLeave || distance < from - ListLeave)) {
            DropList(copy);
            continue;
        }
        if (!known || copy.bRefused || !cellHolds)
            continue;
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
                makes--;
                if (!copy.bSettled)
                    SettleCopy(copy);
                if (copy.bRefused)
                    continue;
                DropList(copy);
                MakeList(copy, place);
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
