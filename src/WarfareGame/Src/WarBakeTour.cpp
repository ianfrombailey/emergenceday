// port (vita): the tour that bakes a whole level without playing it (UnBakeTour.h). the game is held, the level is put into the
// state each of its checkpoints asks for, and from there the streaming point goes from path node to path node: the volumes
// load what a player there would have around him, and the nodes that want the same levels are handed to the renderer together,
// which writes the static world there to the card.
// a node is done once for every set of levels near it. what it has done is kept on the card, so a tour can be carried on.
// the nodes come from a list and not from the levels in the world: a script level goes when the streaming point leaves its
// volumes, and those of its nodes that were still to come would go with it.
// the game stays held and its own look at the streaming volumes stays off: it goes by where the player stands and would take
// the tour's levels out again before the frame that writes them. the renderer checks each batch against the levels the world
// holds, and one whose scene lacks a level is asked for again.
// EDAY_TOUR=1 with a chapter's address. it needs ux0:data/emergenceday/tour-<level>.txt: a line for each checkpoint of the
// level, its package, its path and its place (tools/tour_list.py), and nodes-<level>.txt: the places of all its path nodes
// (tools/bake_cover.py)
#if defined(__vita__)
#include "UnClass.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnParticle.h"
#include "UnTickable.h"
#include "UnWorld.h"
#include "UnBakeTour.h"
#include "WarfareGameClasses.h"
#include "UnNavigation.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <psp2/kernel/processmgr.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

void FlushRenderingCommands(); // 824453f8
void SetCheckpointLevels(AWarCheckpointManager* manager, const FString& package, const FString& persistent, const FString& path); // WarCheckpoint.cpp
void HoldGame(UBOOL bHold);

namespace {

constexpr FLOAT BatchReach = 4000.f; // the nodes this near the streaming point go with it
constexpr FLOAT LevelReach = 6000.f; // a level whose things are farther than this from a node makes no other state for it
constexpr INT StatesANode = 3;       // the checkpoints nearest a node are the ones whose states it is done in
constexpr INT TriesABatch = 3;       // how often a batch whose scene was not whole is asked for again
constexpr INT StreamingOff = -1;     // the world's count of frames until it looks at the volumes: never
constexpr DWORD ProgressMagic = 0x33525554, SaveEvery = 90000000;

FLOAT DistanceSquared(const FVector& a, const FVector& b)
{
    const FLOAT x = a.X - b.X, y = a.Y - b.Y, z = a.Z - b.Z;
    return x * x + y * y + z * z;
}

class FBakeTour final : public FTickableObject {
public:
    explicit FBakeTour(AWarCheckpointManager* manager) : Manager(manager) {}
    UBOOL IsTickable() override { return 1; }
    UBOOL IsTickableWhenPaused() override { return 1; }
    void Tick(FLOAT deltaTime) override
    {
        Waited += deltaTime;
        if (!bBegun) {
            // (the chapter's own start lets the game go after a second or two)
            if (Waited < 6.f)
                return;
            bBegun = true;
            Begin();
            return;
        }
        KeepHeld();
        if (bEnded || !IsTourBatchDone())
            return;
        if (!Asked.empty() && !IsBatchWritten())
            return;
        Asked.clear();
        Tries = 0;
        for (const QWORD state : InHand)
            Done.insert(state);
        InHand.clear();
        if (bSaving) {
            if (!AreTourFilesSaved())
                return;
            bSaving = false;
            WriteProgress();
            if (bCheckpointOver) {
                bCheckpointOver = false;
                NextCheckpoint();
            }
        }
        const QWORD now = sceKernelGetProcessTimeWide();
        if (now - SavedAt > SaveEvery || bLast || bCheckpointOver) {
            SavedAt = now;
            if (bLast && Done.size() == SavedDone) {
                bEnded = true;
                std::fprintf(stderr, "tour: %s is done, %u checkpoints, %u places, %u states in all, %u batches asked for again, %u LEFT OUT as their scene was not whole\n",
                             Name.c_str(), static_cast<unsigned>(Checkpoints.size()), static_cast<unsigned>(Places.size()), static_cast<unsigned>(Done.size()),
                             static_cast<unsigned>(AskedAgain), static_cast<unsigned>(LeftOut));
                return;
            }
            SavedDone = Done.size();
            bSaving = true;
            SaveTourFiles();
            return;
        }
        // (a finished checkpoint is saved: a tour that ran out of memory begins at the next one, with its memory in one piece)
        if (!NextBatch()) {
            Finished = static_cast<DWORD>(Current) + 1;
            bCheckpointOver = true;
        }
    }

private:
    struct FCheckpoint {
        std::string Package, Path;
        FVector Place;
    };
    struct FLevelBox {
        FName Name;
        FVector Low, High;
        bool bAny = false;
    };

    // the game is held again when something let it go, and the world does not look at the volumes by itself
    void KeepHeld()
    {
        if (!GWorld->GetWorldInfo()->Pauser)
            HoldGame(1);
        GWorld->StreamingVolumeUpdateDelay = StreamingOff;
    }

    // the levels in the world that have things in the scene, as the game thread knows it
    static std::vector<FName> LevelsWithThings()
    {
        std::vector<FName> levels;
        for (INT i = 0; i < GWorld->Levels.Num(); i++) {
            const FSceneCount count = CountInScene(GWorld->Levels(i));
            if (count.MeshesIn + count.SurfacesIn > 0)
                levels.push_back(GWorld->Levels(i)->GetOutermost()->GetFName());
        }
        return levels;
    }

    // (a batch that makes no state only names nodes: what the scene holds does not matter to it)
    void AskBatch() { SetTourBatch(Asked, MapId, InHand.empty() ? std::vector<FName>() : LevelsWithThings()); }

    // whether the renderer wrote the batch. when its scene lacked a level the levels are brought in anew and it is asked for
    // again; after some tries its states are left open for the next run and the tour goes on
    bool IsBatchWritten()
    {
        std::vector<FName> missing;
        if (WasTourBatchWhole(missing))
            return true;
        std::string names;
        for (size_t i = 0; i < missing.size() && i < 6; i++)
            names += (i ? ", " : "") + Lower(missing[i].ToString());
        if (++Tries > TriesABatch) {
            LeftOut++;
            std::fprintf(stderr, "tour: A BATCH IS LEFT OUT at %.0f %.0f %.0f, %u states: the scene still lacks %u levels (%s)\n", At.X, At.Y, At.Z,
                         static_cast<unsigned>(InHand.size()), static_cast<unsigned>(missing.size()), names.c_str());
            InHand.clear();
            return true;
        }
        AskedAgain++;
        std::fprintf(stderr, "tour: the scene lacked %u levels at %.0f %.0f %.0f (%s), try %d\n", static_cast<unsigned>(missing.size()), At.X, At.Y, At.Z, names.c_str(), Tries);
        KeepHeld();
        BringLevels();
        AskBatch();
        return false;
    }

    void Begin()
    {
        KeepHeld();
        MapId = GetBakedMapId();
        const TArray<ULevelStreaming*>& streaming = GWorld->GetWorldInfo()->StreamingLevels;
        for (INT i = 0; i < streaming.Num(); i++)
            if (const ULevelStreamingPersistent* const level = Cast<ULevelStreamingPersistent>(streaming(i))) {
                Persistent = level->PackageName.ToString();
                break;
            }
        for (INT i = 0; i < Persistent.Len(); i++)
            Name += static_cast<char>((*Persistent)[i] | ((*Persistent)[i] >= 'A' && (*Persistent)[i] <= 'Z' ? 0x20 : 0));
        const std::string path = "ux0:data/emergenceday/tour-" + Name + ".txt";
        if (std::FILE* const file = std::fopen(path.c_str(), "r")) {
            char package[128], object[256];
            FLOAT x, y, z;
            while (std::fscanf(file, "%127s %255s %f %f %f", package, object, &x, &y, &z) == 5)
                Checkpoints.push_back({package, object, {x, y, z}});
            std::fclose(file);
        }
        if (std::FILE* const file = std::fopen(("ux0:data/emergenceday/nodes-" + Name + ".txt").c_str(), "r")) {
            FVector node;
            while (std::fscanf(file, "%f %f %f", &node.X, &node.Y, &node.Z) == 3)
                Nodes.push_back(node);
            std::fclose(file);
        }
        ReadProgress();
        std::fprintf(stderr, "tour: %s (%08x), %u checkpoints, %u nodes, carried on from %u states of %u places\n", Name.c_str(), static_cast<unsigned>(MapId),
                     static_cast<unsigned>(Checkpoints.size()), static_cast<unsigned>(Nodes.size()), static_cast<unsigned>(Done.size()),
                     static_cast<unsigned>(Places.size()));
        SavedAt = sceKernelGetProcessTimeWide();
        Current = static_cast<size_t>(Finished) - 1;
        NextCheckpoint();
    }

    static std::string Lower(const FString& text)
    {
        std::string lower;
        for (INT i = 0; i < text.Len(); i++)
            lower += static_cast<char>((*text)[i] | ((*text)[i] >= 'A' && (*text)[i] <= 'Z' ? 0x20 : 0));
        return lower;
    }

    static FString Wide(const std::string& text)
    {
        std::basic_string<TCHAR> wide(text.begin(), text.end());
        return FString(wide.c_str());
    }

    void NextCheckpoint()
    {
        Visited.clear();
        Volumes = 0;
        if (++Current >= Checkpoints.size()) {
            bLast = true;
            SavedDone = static_cast<size_t>(-1);
            return;
        }
        const FCheckpoint& checkpoint = Checkpoints[Current];
        FlushRenderingCommands();
        SetCheckpointLevels(Manager, Wide(checkpoint.Package), Persistent, Wide(checkpoint.Path));
        GWorld->StreamingVolumeUpdateDelay = StreamingOff;
        At = checkpoint.Place;
        FindLevelBoxes();
        std::fprintf(stderr, "tour: checkpoint %u of %u, %s, %d levels in the world, %u states so far, %.0f s\n", static_cast<unsigned>(Current + 1),
                     static_cast<unsigned>(Checkpoints.size()), checkpoint.Path.c_str(), GWorld->Levels.Num(), static_cast<unsigned>(Done.size()),
                     static_cast<DOUBLE>(sceKernelGetProcessTimeWide()) / 1000000.);
    }

    // whether this checkpoint is one of the few nearest a place
    bool IsOfThisCheckpoint(const FVector& place) const
    {
        const FLOAT own = DistanceSquared(place, Checkpoints[Current].Place);
        INT nearer = 0;
        for (const FCheckpoint& checkpoint : Checkpoints)
            nearer += DistanceSquared(place, checkpoint.Place) < own;
        return nearer < StatesANode;
    }

    struct FSceneCount {
        INT Meshes = 0, MeshesIn = 0, Surfaces = 0, SurfacesIn = 0, Killed = 0, Hidden = 0, Loose = 0;
        // (one that is hidden or has no mesh is not expected in the scene)
        void Add(const UPrimitiveComponent* component, INT& all, INT& in)
        {
            if (component->HiddenGame) {
                Hidden++;
                return;
            }
            all++;
            in += component->SceneInfo != nullptr;
            Loose += !component->bAttached;
            Killed += component->IsPendingKill() != 0;
        }
        bool IsWhole() const { return Meshes == MeshesIn && Surfaces == SurfacesIn; }
    };
    static FSceneCount CountInScene(const ULevel* level)
    {
        FSceneCount count;
        for (INT a = 0; a < level->Actors.Num(); a++) {
            const AActor* const actor = level->Actors(a);
            for (INT c = 0; actor && actor->bStatic && !actor->bDeleteMe && c < actor->Components.Num(); c++)
                if (const UStaticMeshComponent* const mesh = Cast<UStaticMeshComponent>(actor->Components(c)); mesh && mesh->StaticMesh)
                    count.Add(mesh, count.Meshes, count.MeshesIn);
        }
        for (INT c = 0; c < level->ModelComponents.Num(); c++)
            if (level->ModelComponents(c))
                count.Add(level->ModelComponents(c), count.Surfaces, count.SurfacesIn);
        return count;
    }
    // a level in the world whose meshes are not in the scene would be missing from the tour's file without a word: it is put in
    // again, and the log says of every level what it had
    void PutLevelsInScene()
    {
        bool bRepaired = false;
        for (INT i = 0; i < GWorld->Levels.Num(); i++) {
            ULevel* const level = GWorld->Levels(i);
            const std::string name = Lower(level->GetOutermost()->GetName());
            FSceneCount count = CountInScene(level);
            const FSceneCount before = count;
            if (!count.IsWhole()) {
                constexpr QWORD Gone = RF_PendingKill;
                level->ObjectFlags &= ~Gone;
                for (INT c = 0; c < level->ModelComponents.Num(); c++)
                    if (level->ModelComponents(c))
                        level->ModelComponents(c)->ObjectFlags &= ~Gone;
                for (INT a = 0; a < level->Actors.Num(); a++)
                    if (AActor* const actor = level->Actors(a)) {
                        actor->ObjectFlags &= ~Gone;
                        for (INT c = 0; c < actor->Components.Num(); c++)
                            if (actor->Components(c))
                                actor->Components(c)->ObjectFlags &= ~Gone;
                    }
                level->ClearComponents();
                level->NumActorsUpdated = 0;
                level->IncrementalUpdateComponents(0);
                count = CountInScene(level);
                bRepaired = true;
            }
            if (Told[name] == count.Meshes + 1 && before.IsWhole())
                continue;
            Told[name] = count.Meshes + 1;
            std::fprintf(stderr, "tour: level %s: %d of %d meshes and %d of %d surfaces in the scene (pending kill %d, not attached %d, hidden %d)", name.c_str(), before.MeshesIn, before.Meshes,
                         before.SurfacesIn, before.Surfaces, before.Killed, before.Loose, before.Hidden);
            if (before.IsWhole())
                std::fprintf(stderr, "\n");
            else
                std::fprintf(stderr, ", PUT IN AGAIN: %d and %d%s\n", count.MeshesIn, count.SurfacesIn, count.IsWhole() ? "" : ", STILL NOT WHOLE");
        }
        if (bRepaired)
            FlushRenderingCommands();
    }

    // the levels in the world and the space their things fill
    void FindLevelBoxes()
    {
        PutLevelsInScene();
        Boxes.clear();
        for (INT i = 0; i < GWorld->Levels.Num(); i++) {
            const ULevel* const level = GWorld->Levels(i);
            FLevelBox box;
            box.Name = level->GetOutermost()->GetFName();
            for (INT a = 0; a < level->Actors.Num(); a++) {
                const AActor* const actor = level->Actors(a);
                if (!actor || !actor->bStatic)
                    continue;
                for (INT c = 0; c < actor->Components.Num(); c++) {
                    const UStaticMeshComponent* const mesh = Cast<UStaticMeshComponent>(actor->Components(c));
                    if (!mesh || mesh->Bounds.SphereRadius > 100000.f)
                        continue;
                    const FVector &o = mesh->Bounds.Origin, &e = mesh->Bounds.BoxExtent;
                    const FVector low = {o.X - e.X, o.Y - e.Y, o.Z - e.Z}, high = {o.X + e.X, o.Y + e.Y, o.Z + e.Z};
                    box.Low = box.bAny ? FVector{std::min(box.Low.X, low.X), std::min(box.Low.Y, low.Y), std::min(box.Low.Z, low.Z)} : low;
                    box.High = box.bAny ? FVector{std::max(box.High.X, high.X), std::max(box.High.Y, high.Y), std::max(box.High.Z, high.Z)} : high;
                    box.bAny = true;
                }
            }
            if (box.bAny)
                Boxes.push_back(box);
            else if (!level->ModelComponents.Num())
                Bare.insert(Lower(level->GetOutermost()->GetName()));
        }
    }

    // a place in the world as it stands: the place and the levels near it, whatever their order
    QWORD StateOf(const FVector& place) const
    {
        QWORD sum = 0;
        for (const FLevelBox& box : Boxes) {
            const FLOAT x = std::max(std::max(box.Low.X - place.X, place.X - box.High.X), 0.f), y = std::max(std::max(box.Low.Y - place.Y, place.Y - box.High.Y), 0.f),
                        z = std::max(std::max(box.Low.Z - place.Z, place.Z - box.High.Z), 0.f);
            if (x * x + y * y + z * z > LevelReach * LevelReach)
                continue;
            QWORD hash = 0xcbf29ce484222325ull;
            const FString name = box.Name.ToString();
            for (INT i = 0; i < name.Len(); i++)
                hash = (hash ^ static_cast<QWORD>((*name)[i] | 0x20)) * 0x100000001b3ull;
            sum += hash * 0x9e3779b97f4a7c15ull;
        }
        return (sum ^ NodeKey(place)) * 0x100000001b3ull;
    }

    // the node whose pictures stand for this one, the same for good
    const FVector& PlaceFor(const FVector& node)
    {
        const QWORD key = NodeKey(node);
        if (const auto known = Places.find(key); known != Places.end())
            return known->second;
        const auto cell = [](FLOAT value, INT step) { return static_cast<QWORD>(static_cast<DWORD>(static_cast<INT>(std::floor(value / 130.f)) + step)); };
        for (INT i = -1; i <= 1; i++)
            for (INT j = -1; j <= 1; j++)
                if (const auto near = Grid.find(cell(node.X, i) << 32 | cell(node.Y, j)); near != Grid.end())
                    for (const FVector& place : near->second)
                        if (StandsFor(place, node))
                            return Places[key] = place;
        Grid[cell(node.X, 0) << 32 | cell(node.Y, 0)].push_back(node);
        return Places[key] = node;
    }

    // the streaming point goes to the nearest node that this checkpoint has not had. false when there is none left
    bool NextBatch()
    {
        for (;;) {
            const FVector* next = nullptr;
            FLOAT nearest = 1e30f;
            for (const FVector& node : Nodes) {
                const FLOAT distance = DistanceSquared(node, At);
                if (distance >= nearest || Visited.count(NodeKey(node)))
                    continue;
                if (!IsOfThisCheckpoint(node)) {
                    Visited.insert(NodeKey(node));
                    continue;
                }
                nearest = distance;
                next = &node;
            }
            if (!next)
                return false;
            At = *next;
            Visited.insert(NodeKey(At));
            MoveStreaming();
            std::vector<FTourNode> batch;
            std::unordered_set<QWORD> taken;
            for (const FVector& node : Nodes) {
                const QWORD key = NodeKey(node);
                if (DistanceSquared(node, At) > BatchReach * BatchReach || (Visited.count(key) && key != NodeKey(At)) || GetStreamingVolumeSum(node) != Volumes
                    || !IsOfThisCheckpoint(node))
                    continue;
                Visited.insert(key);
                const FVector place = PlaceFor(node);
                const QWORD state = StateOf(place);
                if (key != NodeKey(place))
                    batch.push_back({node, place});
                if (!taken.insert(NodeKey(place)).second)
                    continue;
                // (its pictures are there: the node goes along by name only)
                if (Done.count(state))
                    continue;
                InHand.push_back(state);
                batch.push_back({place, place});
            }
            if (batch.empty())
                continue;
            Asked = batch;
            AskBatch();
            if (!InHand.empty())
                std::fprintf(stderr, "tour: %u places at %.0f %.0f %.0f with %d levels, %.0f s\n", static_cast<unsigned>(InHand.size()), At.X, At.Y, At.Z, GWorld->Levels.Num(),
                             static_cast<DOUBLE>(sceKernelGetProcessTimeWide()) / 1000000.);
            return true;
        }
    }

    // what the volumes around the streaming point ask for is loaded, the rest goes
    void MoveStreaming()
    {
        const DWORD volumes = GetStreamingVolumeSum(At);
        if (volumes == Volumes)
            return;
        Volumes = volumes;
        BringLevels();
    }
    void BringLevels()
    {
        FlushRenderingCommands();
        // (time stands still: a level that was let go once would never be let go again)
        const TArray<ULevelStreaming*>& streaming = GWorld->GetWorldInfo()->StreamingLevels;
        for (INT i = 0; i < streaming.Num(); i++)
            if (ULevelStreamingKismet* const level = Cast<ULevelStreamingKismet>(streaming(i)))
                level->LastVolumeUnloadRequestTime = 0.f;
        GWorld->StreamingVolumeUpdateDelay = 0;
        GWorld->UpdateStreamingVolumes(&At);
        GWorld->StreamingVolumeUpdateDelay = StreamingOff;
        // the old levels are gone before the new ones come: after a jump both do not fit
        // and those with nothing of the world in them, scripts with their characters, stay out
        std::vector<ULevelStreamingKismet*> coming;
        for (INT i = 0; i < streaming.Num(); i++) {
            ULevelStreamingKismet* const level = Cast<ULevelStreamingKismet>(streaming(i));
            if (!level || !level->bShouldBeLoaded)
                continue;
            const std::string name = Lower(level->PackageName.ToString());
            if (Bare.count(name)) {
                level->bShouldBeLoaded = 0;
                level->bShouldBeVisible = 0;
            } else if (!level->LoadedLevel) {
                coming.push_back(level);
                level->bShouldBeLoaded = 0;
            }
        }
        GWorld->FlushLevelStreaming(nullptr, 0);
        UObject::CollectGarbage(RF_Native, 1);
        FlushRenderingCommands();
        for (ULevelStreamingKismet* const level : coming)
            level->bShouldBeLoaded = 1;
        GWorld->FlushLevelStreaming(nullptr, 0);
        UObject::CollectGarbage(RF_Native, 1);
        FlushRenderingCommands();
        FindLevelBoxes();
    }

    std::string ProgressPath() const
    {
        char path[96];
        std::snprintf(path, sizeof(path), "ux0:data/emergenceday/tour-%08x.bin", static_cast<unsigned>(MapId));
        return path;
    }
    // (written after the files it speaks of)
    void WriteProgress() const
    {
        std::FILE* const file = std::fopen(ProgressPath().c_str(), "wb");
        if (!file)
            return;
        const DWORD head[4] = {ProgressMagic, static_cast<DWORD>(Done.size()), static_cast<DWORD>(Places.size()), Finished};
        std::fwrite(head, sizeof(head), 1, file);
        for (const QWORD state : Done)
            std::fwrite(&state, sizeof(state), 1, file);
        for (const auto& place : Places) {
            std::fwrite(&place.first, sizeof(QWORD), 1, file);
            std::fwrite(&place.second, sizeof(FLOAT) * 3, 1, file);
        }
        std::fclose(file);
    }
    void ReadProgress()
    {
        std::FILE* const file = std::fopen(ProgressPath().c_str(), "rb");
        if (!file)
            return;
        DWORD head[4] = {};
        if (std::fread(head, sizeof(head), 1, file) == 1 && head[0] == ProgressMagic) {
            Finished = head[3];
            for (DWORD i = 0; i < head[1]; i++) {
                QWORD state;
                if (std::fread(&state, sizeof(state), 1, file) == 1)
                    Done.insert(state);
            }
            for (DWORD i = 0; i < head[2]; i++) {
                QWORD key;
                FVector place;
                if (std::fread(&key, sizeof(key), 1, file) != 1 || std::fread(&place, sizeof(FLOAT) * 3, 1, file) != 1)
                    break;
                Places[key] = place;
                if (key == NodeKey(place)) {
                    const auto cell = [](FLOAT value) { return static_cast<QWORD>(static_cast<DWORD>(static_cast<INT>(std::floor(value / 130.f)))); };
                    Grid[cell(place.X) << 32 | cell(place.Y)].push_back(place);
                }
            }
        }
        std::fclose(file);
    }

    AWarCheckpointManager* Manager;
    FLOAT Waited = 0.f;
    bool bBegun = false, bSaving = false, bCheckpointOver = false, bLast = false, bEnded = false;
    std::string Name;
    FString Persistent;
    DWORD MapId = 0, Volumes = 0, Finished = 0; // (the last: checkpoints)
    std::vector<FCheckpoint> Checkpoints;
    std::vector<FVector> Nodes;
    size_t Current = 0, SavedDone = 0;
    QWORD SavedAt = 0;
    FVector At = {};
    std::vector<FLevelBox> Boxes;
    std::unordered_map<std::string, INT> Told; // by level: what the log said of it last
    std::unordered_set<std::string> Bare; // levels without static meshes or a model
    std::unordered_set<QWORD> Visited, Done;
    std::vector<QWORD> InHand; // the states the batch in hand makes
    std::vector<FTourNode> Asked; // the batch in hand, until the renderer has written it
    INT Tries = 0;
    DWORD AskedAgain = 0, LeftOut = 0;
    std::unordered_map<QWORD, FVector> Places;
    std::unordered_map<QWORD, std::vector<FVector>> Grid;
};

#if defined(EDAY_CENSUS)
// dev aid, EDAY_START_WAVES=<seconds>: that long into a level the factories with an emergence hole among their places are started,
// as their events would, and the state of the holes near the play is told every two seconds
class FWaveStarter final : public FTickableObject {
public:
    UBOOL IsTickable() override { return 1; }
    void Tick(FLOAT deltaTime) override
    {
        static const FLOAT startAt = static_cast<FLOAT>(std::atof(std::getenv("EDAY_START_WAVES")));
        Time += deltaTime;
        if (Time < startAt || Time < NextAt)
            return;
        NextAt = Time + 2.f;
        for (FObjectIterator it(USeqAct_AIFactory::StaticClass()); it; ++it) {
            auto* const factory = static_cast<USeqAct_AIFactory*>(*it);
            if (factory->HasAnyFlags(RF_ClassDefaultObject) || !factory->ParentSequence)
                continue;
            TArray<UObject**> places;
            factory->GetObjectVars(places, nullptr);
            bool bHole = false;
            for (INT i = 0; i < places.Num(); i++)
                if (const auto* const hole = places(i) ? Cast<AWarSpawner_EmergenceHole>(*places(i)) : nullptr) {
                    bHole = true;
                    INT alive = 0;
                    for (INT s = 0; s < factory->SpawnSets.Num(); s++)
                        alive += factory->SpawnSets(s).WatchList.Num();
                    GLog->Logf(TEXT("waves: %s, hole %s at status %d, %d alive"), *factory->GetName(), *hole->GetName(), static_cast<INT>(hole->HoleStatus), alive);
                }
            if (bHole && !bStarted && factory->InputLinks.Num()) {
                factory->InputLinks(0).bHasImpulse = 1;
                factory->ParentSequence->QueueSequenceOp(factory, 1);
            }
        }
        bStarted = true;
    }

private:
    FLOAT Time = 0.f, NextAt = 0.f;
    bool bStarted = false;
};

// dev aid, EDAY_STAND_AT="seconds x y z yaw": that long into a level the first player is put there, and where he stands is told
// every two seconds
class FStander final : public FTickableObject {
public:
    FStander() { bWanted = std::sscanf(std::getenv("EDAY_STAND_AT"), "%f %f %f %f %d", &At, &Place.X, &Place.Y, &Place.Z, &Yaw) == 5; }
    UBOOL IsTickable() override { return 1; }
    void Tick(FLOAT deltaTime) override
    {
        Time += deltaTime;
        APlayerController* const player = GEngine && GEngine->GamePlayers.Num() ? GEngine->GamePlayers(0)->Actor : nullptr;
        if (!player || !player->Pawn)
            return;
        if (bWanted && Time >= At) {
            bWanted = false;
            const UBOOL bFits = GWorld->FarMoveActor(player->Pawn, Place);
            player->Rotation.Yaw = player->Pawn->Rotation.Yaw = Yaw;
            GLog->Logf(TEXT("stand: put there %d"), static_cast<INT>(bFits));
        }
        if (Time < NextAt)
            return;
        NextAt = Time + 2.f;
        const FVector& now = player->Pawn->Location;
        GLog->Logf(TEXT("stand: %.0f s, at %.0f %.0f %.0f, yaw %d"), static_cast<DOUBLE>(Time), static_cast<DOUBLE>(now.X), static_cast<DOUBLE>(now.Y),
                   static_cast<DOUBLE>(now.Z), static_cast<INT>(player->Rotation.Yaw & 0xffff));
    }

private:
    FLOAT At = 0.f, Time = 0.f, NextAt = 0.f;
    FVector Place = {};
    INT Yaw = 0;
    bool bWanted = false;
};

// dev aid, EDAY_CAMERA_BLOOD=<seconds>: from then on the camera is hit by a shotgun's blood every three seconds, as a hit from close by does
class FBloodTest final : public FTickableObject {
public:
    UBOOL IsTickable() override { return 1; }
    void Tick(FLOAT deltaTime) override
    {
        static const FLOAT startAt = static_cast<FLOAT>(std::atof(std::getenv("EDAY_CAMERA_BLOOD")));
        Time += deltaTime;
        APlayerController* const player = GEngine && GEngine->GamePlayers.Num() ? GEngine->GamePlayers(0)->Actor : nullptr;
        if (Time < startAt || !player || !player->Pawn)
            return;
        if (Time >= ToldAt) {
            // where it is against the camera, what it has and when it was last drawn
            ToldAt = Time + 0.3f;
            for (FActorIterator it; it && player->PlayerCamera; ++it) {
                const AEmit_CameraBlood* const drops = Cast<AEmit_CameraBlood>(*it);
                const UParticleSystemComponent* const system = drops ? drops->ParticleSystemComponent : nullptr;
                if (!system)
                    continue;
                const FVector away = drops->Location - player->PlayerCamera->CameraCache.POV.Location;
                INT particles = 0;
                for (INT i = 0; i < system->EmitterInstances.Num(); i++)
                    if (const FEmitterInstance* const one = static_cast<const FEmitterInstance*>(system->EmitterInstances(i)))
                        particles += one->ActiveParticles;
                GLog->Logf(TEXT("camera blood: %.0f %.0f %.0f from the camera (wants %.0f), hidden %d, attached %d, active %d, %d emitters, %d particles, drawn %.2f s ago, size %.0f"),
                           static_cast<DOUBLE>(away.X), static_cast<DOUBLE>(away.Y), static_cast<DOUBLE>(away.Z), static_cast<DOUBLE>(drops->DistFromCamera), static_cast<INT>(drops->bHidden),
                           static_cast<INT>(system->bAttached), static_cast<INT>(system->bIsActive), system->EmitterInstances.Num(), particles,
                           static_cast<DOUBLE>(GWorld->GetTimeSeconds() - system->LastRenderTime), static_cast<DOUBLE>(system->Bounds.SphereRadius));
            }
        }
        if (Time < NextAt)
            return;
        NextAt = Time + 3.f;
        UFunction* const spawn = player->FindFunctionChecked(FName(TEXT("ClientSpawnCameraBlood")));
        auto* const blood = static_cast<UClass*>(UObject::StaticFindObject(UClass::StaticClass(), reinterpret_cast<UObject*>(-1), TEXT("Emit_CameraBlood_Shotgun")));
        GLog->Logf(TEXT("camera blood: function %d, its class %d"), static_cast<INT>(spawn != nullptr), static_cast<INT>(blood != nullptr));
        if (!spawn || !blood || spawn->ParmsSize > 64)
            return;
        alignas(16) BYTE parms[64] = {};
        *reinterpret_cast<UClass**>(parms) = blood;
        player->ProcessEvent(spawn, parms);
    }

private:
    FLOAT Time = 0.f, NextAt = 0.f, ToldAt = 0.f;
};

// dev aid, EDAY_LOAD_CHECKPOINT=<seconds>[;<seconds>]: the pause menu's "load last checkpoint" at these times, by the script it runs
class FCheckpointTest final : public FTickableObject {
public:
    UBOOL IsTickable() override { return 1; }
    void Tick(FLOAT deltaTime) override
    {
        static const char* rest = std::getenv("EDAY_LOAD_CHECKPOINT");
        Time += deltaTime;
        APlayerController* const player = GEngine && GEngine->GamePlayers.Num() ? GEngine->GamePlayers(0)->Actor : nullptr;
        if (!rest || !*rest || !player || !player->Pawn || Time < static_cast<FLOAT>(std::atof(rest)))
            return;
        rest = std::strpbrk(rest, ";,");
        rest = rest ? rest + 1 : nullptr;
        GLog->Logf(TEXT("checkpoint test: the last one is loaded, %.1f s"), static_cast<DOUBLE>(Time));
        player->ProcessEvent(player->FindFunctionChecked(FName(TEXT("RealLoadLastCheckpoint"))), nullptr);
    }

private:
    FLOAT Time = 0.f;
};

// dev aid, EDAY_KEEP_ALIVE=1 with it: the player takes no harm. EDAY_KILL_ENEMIES=<seconds>[;<seconds>]: the enemies die at these times, by the game's own "kill enemies". what lies there is told after
class FKillTest final : public FTickableObject {
public:
    UBOOL IsTickable() override { return 1; }
    void Tick(FLOAT deltaTime) override
    {
        static const char* rest = std::getenv("EDAY_KILL_ENEMIES");
        Time += deltaTime;
        APlayerController* const player = GEngine && GEngine->GamePlayers.Num() ? GEngine->GamePlayers(0)->Actor : nullptr;
        if (!player || !player->Pawn)
            return;
        static const bool keptAlive = std::getenv("EDAY_KEEP_ALIVE") != nullptr;
        if (keptAlive) {
            player->bGodMode = 1;
            static INT most = 0;
            most = std::max<INT>(most, player->Pawn->Health);
            player->Pawn->Health = most;
        }
        // EDAY_LATE_EVENT=<package>;<event>;<seconds> (or commas): that part of the level is asked for from then on, and the event sent at once, before
        // the part can be there
        static const char* const late = std::getenv("EDAY_LATE_EVENT");
        static char latePart[64], lateName[64];
        static FLOAT lateAt = 0.f;
        static const bool hasLate = late && std::sscanf(late, "%63[^;,]%*1[;,]%63[^;,]%*1[;,]%f", latePart, lateName, &lateAt) == 3;
        if (hasLate && Time >= lateAt) {
            static bool isSent = false;
            const auto nameOf = [](const char* text) {
                TCHAR wide[64] = {};
                for (INT i = 0; i < 63 && text[i]; i++)
                    wide[i] = static_cast<TCHAR>(text[i]);
                return FName(wide);
            };
            // its volumes are taken away: they let go of a part the player does not stand near
            const FName partName = nameOf(latePart);
            const TArray<ULevelStreaming*>& parts = GWorld->GetWorldInfo()->StreamingLevels;
            for (INT i = 0; i < parts.Num(); i++) {
                ULevelStreamingKismet* const level = Cast<ULevelStreamingKismet>(parts(i));
                if (!level || level->PackageName != partName)
                    continue;
                static bool wasVisible = false;
                if (!isSent || (level->bIsVisible && !wasVisible))
                    GLog->Logf(TEXT("late event test: %s, visible %d"), *level->PackageName.ToString(), level->bIsVisible ? 1 : 0);
                wasVisible = level->bIsVisible != 0;
                level->EditorStreamingVolumes.Empty();
                level->bShouldBeLoaded = 1;
                level->bShouldBeVisible = 1;
            }
            if (!isSent) {
                isSent = true;
                TArray<USequenceObject*> senders;
                if (GWorld->PersistentLevel->GameSequences.Num() && GWorld->PersistentLevel->GameSequences(0))
                    GWorld->PersistentLevel->GameSequences(0)->FindSeqObjectsByClass(USeqAct_ActivateRemoteEvent::StaticClass(), senders, 1);
                if (senders.Num()) {
                    USeqAct_ActivateRemoteEvent* const sender = static_cast<USeqAct_ActivateRemoteEvent*>(senders(0));
                    const FName own = sender->EventName;
                    sender->EventName = nameOf(lateName);
                    sender->Activated();
                    sender->EventName = own;
                }
            }
        }
        // EDAY_SPAWN_WRETCHES=<seconds>: from then on eight of them, one every second and a half, by the game's own "spawn locust"
        static const char* const spawnAt = std::getenv("EDAY_SPAWN_WRETCHES");
        // EDAY_STREAM_IN=<package>: that part of the level is loaded, not shown, 30 seconds before the first, for the classes in it
        static const char* streamIn = std::getenv("EDAY_STREAM_IN");
        if (spawnAt && streamIn && Time >= static_cast<FLOAT>(std::atof(spawnAt)) - 30.f) {
            TCHAR name[64] = {};
            for (INT i = 0; i < 63 && streamIn[i]; i++)
                name[i] = static_cast<TCHAR>(streamIn[i]);
            const FName wanted(name);
            INT found = 0;
            const TArray<ULevelStreaming*>& parts = GWorld->GetWorldInfo()->StreamingLevels;
            for (INT i = 0; i < parts.Num(); i++)
                if (ULevelStreamingKismet* const part = Cast<ULevelStreamingKismet>(parts(i)); part && part->PackageName == wanted) {
                    part->bShouldBeLoaded = 1;
                    found++;
                }
            GLog->Logf(TEXT("kill test: %d parts of the level asked for by name"), found);
            streamIn = nullptr;
        }
        if (spawnAt && Spawned < 8 && Time >= static_cast<FLOAT>(std::atof(spawnAt)) + 1.5f * static_cast<FLOAT>(Spawned)) {
            Spawned++;
            UFunction* const spawn = player->FindFunctionChecked(FName(TEXT("SpawnLocust")));
            struct {
                FString Type = TEXT("wretch");
                DWORD Rest[4] = {};
            } parms;
            if (spawn->ParmsSize <= static_cast<INT>(sizeof(parms)))
                player->ProcessEvent(spawn, &parms);
        }
        if (rest && *rest && Time >= static_cast<FLOAT>(std::atof(rest))) {
            rest = std::strpbrk(rest, ";,");
            rest = rest ? rest + 1 : nullptr;
            struct {
                FString Type = TEXT("enemy");
            } parms;
            player->ProcessEvent(player->FindFunctionChecked(FName(TEXT("Kill"))), &parms);
            ToldAt = Time + 1.f;
        }
        if (Time < ToldAt)
            return;
        ToldAt = Time + 5.f;
        INT alive = 0, bodies = 0, moving = 0;
        for (FActorIterator it; it; ++it) {
            const AWarPawn* const pawn = Cast<AWarPawn>(*it);
            if (!pawn)
                continue;
            alive += pawn->Health > 0;
            bodies += pawn->bPlayedDeath;
            moving += pawn->bPlayedDeath && pawn->Physics == PHYS_RigidBody;
        }
        GLog->Logf(TEXT("kill test: %.0f s, %d pawns alive, %d dead, %d of those moved by physics"), static_cast<DOUBLE>(Time), alive, bodies, moving);
    }

private:
    FLOAT Time = 0.f, ToldAt = 1e9f;
    INT Spawned = 0;
};
#endif

} // namespace

void StartBakeTour(AWarCheckpointManager* manager) { new FBakeTour(manager); }
#if defined(EDAY_CENSUS)
void StartWaves() { new FWaveStarter; }
void StartStander() { new FStander; }
void StartBloodTest() { new FBloodTest; }
void StartCheckpointTest() { new FCheckpointTest; }
void StartKillTest() { new FKillTest; }
#endif
#endif
