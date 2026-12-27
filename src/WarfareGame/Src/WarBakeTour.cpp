// port (vita): the tour that bakes a whole level without playing it (UnBakeTour.h). the game is held, the level is put into the
// state each of its checkpoints asks for, and from there the streaming point goes from path node to path node: the volumes
// load what a player there would have around him, and the nodes that want the same levels are handed to the renderer together,
// which writes the static world there to the card.
// a node is done once for every set of levels near it. what it has done is kept on the card, so a tour can be carried on.
// EDAY_TOUR=1 with a chapter's address. it needs ux0:data/emergenceday/tour-<level>.txt: a line for each checkpoint of the
// level, its package, its path and its place (tools/tour_list.py)
#if defined(__vita__)
#include "UnClass.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnTickable.h"
#include "UnWorld.h"
#include "UnBakeTour.h"
#include "WarfareGameClasses.h"

#include <algorithm>
#include <cstdio>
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
constexpr DWORD ProgressMagic = 0x32525554, SaveEvery = 90000000;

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
        if (bEnded || !IsTourBatchDone())
            return;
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
                std::fprintf(stderr, "tour: %s is done, %u checkpoints, %u places, %u states in all\n", Name.c_str(), static_cast<unsigned>(Checkpoints.size()),
                             static_cast<unsigned>(Places.size()), static_cast<unsigned>(Done.size()));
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

    void Begin()
    {
        HoldGame(1);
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
        ReadProgress();
        std::fprintf(stderr, "tour: %s (%08x), %u checkpoints, carried on from %u states of %u places\n", Name.c_str(), static_cast<unsigned>(MapId),
                     static_cast<unsigned>(Checkpoints.size()), static_cast<unsigned>(Done.size()), static_cast<unsigned>(Places.size()));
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

    // the levels in the world and the space their things fill
    void FindLevelBoxes()
    {
        Boxes.clear();
        for (INT i = 0; i < GWorld->Levels.Num(); i++) {
            const ULevel* const level = GWorld->Levels(i);
            FLevelBox box;
            box.Name = level->GetOutermost()->GetFName();
            bool bNodes = false;
            for (INT a = 0; a < level->Actors.Num(); a++) {
                const AActor* const actor = level->Actors(a);
                if (!actor || !actor->bStatic)
                    continue;
                bNodes = bNodes || actor->IsA(ANavigationPoint::StaticClass());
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
            else if (!bNodes && !level->ModelComponents.Num())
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
            const ANavigationPoint* next = nullptr;
            FLOAT nearest = 1e30f;
            const AWorldInfo* const info = GWorld->GetWorldInfo();
            for (const ANavigationPoint* nav = info->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
                if (!nav->bStatic || Visited.count(NodeKey(nav->Location)))
                    continue;
                if (const FLOAT distance = DistanceSquared(nav->Location, At); distance < nearest) {
                    if (!IsOfThisCheckpoint(nav->Location)) {
                        Visited.insert(NodeKey(nav->Location));
                        continue;
                    }
                    nearest = distance;
                    next = nav;
                }
            }
            if (!next)
                return false;
            At = next->Location;
            Visited.insert(NodeKey(At));
            MoveStreaming();
            std::vector<FTourNode> batch;
            std::unordered_set<QWORD> taken;
            for (const ANavigationPoint* nav = info->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
                const QWORD key = NodeKey(nav->Location);
                if (!nav->bStatic || DistanceSquared(nav->Location, At) > BatchReach * BatchReach || (Visited.count(key) && key != NodeKey(At))
                    || GetStreamingVolumeSum(nav->Location) != Volumes || !IsOfThisCheckpoint(nav->Location))
                    continue;
                Visited.insert(key);
                const FVector place = PlaceFor(nav->Location);
                const QWORD state = StateOf(place);
                if (key != NodeKey(place))
                    batch.push_back({nav->Location, place});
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
            SetTourBatch(batch, MapId);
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
        FlushRenderingCommands();
        // (time stands still: a level that was let go once would never be let go again)
        const TArray<ULevelStreaming*>& streaming = GWorld->GetWorldInfo()->StreamingLevels;
        for (INT i = 0; i < streaming.Num(); i++)
            if (ULevelStreamingKismet* const level = Cast<ULevelStreamingKismet>(streaming(i)))
                level->LastVolumeUnloadRequestTime = 0.f;
        GWorld->StreamingVolumeUpdateDelay = 0;
        GWorld->UpdateStreamingVolumes(&At);
        // the old levels are gone before the new ones come: after a jump both do not fit
        // and those with nothing of the world and no path nodes in them, scripts with their characters, stay out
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
    size_t Current = 0, SavedDone = 0;
    QWORD SavedAt = 0;
    FVector At = {};
    std::vector<FLevelBox> Boxes;
    std::unordered_set<std::string> Bare; // levels without static meshes, a model or path nodes
    std::unordered_set<QWORD> Visited, Done;
    std::vector<QWORD> InHand; // the states the batch in hand makes
    std::unordered_map<QWORD, FVector> Places;
    std::unordered_map<QWORD, std::vector<FVector>> Grid;
};

} // namespace

void StartBakeTour(AWarCheckpointManager* manager) { new FBakeTour(manager); }
#endif
