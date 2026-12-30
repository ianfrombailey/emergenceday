// the life of USkeletalMeshComponent in a scene: attach, tick, pose and place.
#include "PortStages.h"
#include "PortCensus.h"
#include <algorithm>

#include "Decomp.h"
#include "EngineNames.h"
#include "FxActorInstance.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
UBOOL StepsRBPhysAcrossFrames(); // UnPhysicsScene.h
#include "UnClass.h"
#include "UnMisc.h"
#include "UnSecureHash.h"
#include "UnScene.h"
#include "UnWorld.h"

#if defined(__vita__)
#include <atomic>
#include <bitset>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#endif

using namespace OC3Ent::Face;

constexpr FLOAT HALF_WORLD_MAX = 262144.f;

static UBOOL HasBegunPlay()
{
    return GWorld->PersistentLevel->Actors.Num() && GWorld->GetWorldInfo()->bBegunPlay;
}

#if defined(__vita__)
// ---- port: a pose goes to the renderer once a tick, when all things stand where they stay ----
// a thing gets two and three poses a tick: one as it moves, one with its animation and one after the physics. each was sent and
// skinned. and what follows another mesh (a head, a part of the armor) took that one's place and bones as they were at its own turn,
// which was the last frame's when it came first. an actor on a bone (a gun, a helmet) that stands before its bearer in the level's
// list waited for the next tick as well. at 30 frames a second that is a few units, at 10 it is a part that swims.
// EDAY_POSES_AT_ONCE=1: sent as they are made
namespace {
struct FLatePoses {
    std::vector<USkeletalMeshComponent*> Meshes; // moved or posed in this tick
    std::vector<AActor*> OnBones;                // actors that a bone has moved
    struct {
        DWORD Ticks, Asked, Sent, Parts, Actors, Told;
        FLOAT MostPart;
    } Counts{};
};
FLatePoses GLatePoses;

// a level that goes in the middle of a tick (a checkpoint is loaded) takes its actors along: none may stay in the list. the ones
// that live on bring their components along in the next tick. (a mesh takes itself off as it is detached)
struct FRegisterLatePoses {
    FRegisterLatePoses()
    {
        GPreGarbageCollectionCallbacks[2] = [] { GLatePoses.OnBones.clear(); };
    }
} RegisterLatePoses;

bool SendsPosesLate()
{
    static const bool off = std::getenv("EDAY_POSES_AT_ONCE") != nullptr;
    return !off && GWorld && GWorld->InTick;
}
void NotePose(USkeletalMeshComponent* mesh)
{
    GLatePoses.Counts.Asked++;
    if (std::find(GLatePoses.Meshes.begin(), GLatePoses.Meshes.end(), mesh) == GLatePoses.Meshes.end())
        GLatePoses.Meshes.push_back(mesh);
}
}
void ForgetPoseJob(const USkeletalMeshComponent* mesh);
namespace {
void ForgetPose(USkeletalMeshComponent* mesh)
{
    ForgetPoseJob(mesh);
    GLatePoses.Meshes.erase(std::remove(GLatePoses.Meshes.begin(), GLatePoses.Meshes.end(), mesh), GLatePoses.Meshes.end());
}

// a mesh that takes its place from another one goes there when that one has moved since
void FollowParent(USkeletalMeshComponent* mesh)
{
    const USkeletalMeshComponent* const parent = mesh->ParentAnimComponent;
    if (!parent || !mesh->bTransformFromAnimParent || !mesh->bAttached || !std::memcmp(&mesh->CachedParentToWorld, &parent->LocalToWorld, sizeof(FMatrix)))
        return;
    const FVector off = MatrixRow(parent->LocalToWorld, 3) - MatrixRow(mesh->CachedParentToWorld, 3);
    GLatePoses.Counts.MostPart = std::max(GLatePoses.Counts.MostPart, std::sqrt(Dot(off, off)));
    GLatePoses.Counts.Parts++;
    mesh->UpdateTransform();
}

// dev aid in every build: a body that goes far and is back where it was within a few ticks, or a limb that is drawn out.
// each says what the mesh was doing, so that a bad place, a bad pose and bad physics tell themselves apart
void WatchPose(const USkeletalMeshComponent* mesh)
{
    struct FSeen {
        const USkeletalMeshComponent* Of;
        INT Index;
        FVector Last, Before;
        FLOAT Jump;
        DWORD Since;
        std::bitset<256> Drawn; // the bones that were far from their parents at the last look
        BYTE Looks;
    };
    static FSeen seen[64];
    FSeen& was = seen[reinterpret_cast<std::uintptr_t>(mesh) / 16 % 64];
    const FVector place = MatrixRow(mesh->LocalToWorld, 3);
    const auto distance = [](const FVector& a, const FVector& b) {
        const FVector d = a - b;
        return std::sqrt(Dot(d, d));
    };
    // (names are plain letters, their characters have 16 bits)
    const auto plain = [](const FString& name) {
        std::string text;
        for (const TCHAR* c = *name; *c; c++)
            text += static_cast<char>(*c);
        return text;
    };
    const auto tell = [&](const char* what, FLOAT much, INT bone) {
        if (++GLatePoses.Counts.Told > 40)
            return;
        std::fprintf(stderr, "pose watch: %s %s of %s, %.0f units, bone %d; physics %d weight %.2f parts %d, owner physics %d, root motion %d, level of detail %d, size %.3f, dt %.3f\n",
                     what, plain(mesh->GetName()).c_str(), mesh->Owner ? plain(mesh->Owner->GetName()).c_str() : "nothing", static_cast<double>(much), static_cast<int>(bone),
                     static_cast<int>(mesh->PhysicsAssetInstance != nullptr), static_cast<double>(mesh->PhysicsWeight), static_cast<int>(mesh->ParentAnimComponent != nullptr),
                     static_cast<int>(mesh->Owner ? mesh->Owner->Physics : 0), static_cast<int>(mesh->RootMotionMode), static_cast<int>(mesh->PredictedLODLevel),
                     static_cast<double>(mesh->MaxDistanceFactor), static_cast<double>(GWorld->GetWorldInfo()->DeltaSeconds));
    };
    if (was.Of != mesh || was.Index != mesh->Index) {
        was = {mesh, mesh->Index, place, place, 0.f, 0, {}, 0};
    } else if (const FLOAT step = distance(place, was.Last); step > 24.f) {
        if (was.Since < 4 && was.Jump > 24.f && distance(place, was.Before) < std::min(was.Jump, step) * 0.5f)
            tell("there and back,", step, -1);
        was.Before = was.Last;
        was.Jump = step;
        was.Since = 0;
        was.Last = place;
    } else {
        was.Since++;
        was.Last = place;
    }
    // (the bones that are posed. the others keep what they had and nothing is drawn with them)
    if (mesh->ParentAnimComponent || !mesh->SkeletalMesh)
        return;
    // (all bones of a mesh at one pose in eight: a drawn out limb stays for longer than that. EDAY_WATCH_POSES=1: at every pose)
    static const bool every = std::getenv("EDAY_WATCH_POSES") != nullptr;
    if (!every && ++was.Looks % 8 != 1)
        return;
    // (a limb that is drawn out: a bone much farther from its parent than in the mesh's own skeleton. where the whole body is does not
    // count, a scene's animation may walk it away from its actor)
    const TArray<FMeshBone>& skeleton = RefSkeleton(mesh->SkeletalMesh);
    for (INT i = 0; i < mesh->RequiredBones.Num(); i++) {
        const INT bone = mesh->RequiredBones(i);
        if (bone <= 1 || bone >= mesh->SpaceBases.Num() || bone >= skeleton.Num())
            continue;
        const INT parent = skeleton(bone).ParentIndex;
        if (parent < 1 || parent >= mesh->SpaceBases.Num())
            continue;
        const FVector apart = MatrixRow(mesh->SpaceBases(bone), 3) - MatrixRow(mesh->SpaceBases(parent), 3);
        const FLOAT square = Dot(apart, apart);
        // (nearer than any limit below: most bones end here)
        if (square < 24.f * 24.f && !(bone < 256 && was.Drawn[bone]))
            continue;
        const FLOAT far = std::sqrt(square);
        const FVector& own = skeleton(bone).BonePos.Position;
        const bool isDrawn = !(far < std::sqrt(Dot(own, own)) * 2.f + 24.f);
        // (told when it begins: some skeletons have a bone that is always far off)
        if (bone < 256 && isDrawn != was.Drawn[bone]) {
            was.Drawn[bone] = isDrawn;
            if (isDrawn && GLatePoses.Counts.Told < 40)
                tell(("bone " + plain(skeleton(bone).Name.ToString()) + " far from its parent,").c_str(), far, bone);
        }
    }
}
}

// what hangs on bones goes where the bones went
void FollowBones()
{
    std::vector<AActor*>& actors = GLatePoses.OnBones;
    // (an actor on a bone may have others on its own)
    for (size_t i = 0; i < actors.size() && i < 1024; i++) {
        AActor* const actor = actors[i];
        if (actor->bDeleteMe || (actor->ObjectFlags & (RF_PendingKill | RF_ClassDefaultObject | RF_ArchetypeObject)))
            continue;
        for (INT c = 0; c < actor->Components.Num(); c++)
            if (actor->Components(c) && actor->Components(c)->bDirty) {
                GLatePoses.Counts.Actors++;
                break;
            }
        actor->UpdateComponents(0);
    }
    actors.clear();
}
// the end of a world's tick: the last of all poses of each mesh
void SendPoses()
{
    std::vector<USkeletalMeshComponent*>& meshes = GLatePoses.Meshes;
    FollowBones();
    // (parts of parts: the list grows as they are found)
    for (size_t i = 0; i < meshes.size() && i < 1024; i++) {
        USkeletalMeshComponent* const mesh = meshes[i];
        FollowParent(mesh);
        for (INT c = 0; mesh->Owner && c < mesh->Owner->AllComponents.Num(); c++) {
            auto* const part = Cast<USkeletalMeshComponent>(mesh->Owner->AllComponents(c));
            if (!part || part->ParentAnimComponent != mesh)
                continue;
            FollowParent(part);
            // (its bones are the parent's, which has new ones)
            if (part->MeshObject && std::find(meshes.begin(), meshes.end(), part) == meshes.end())
                meshes.push_back(part);
        }
        if (i + 1 == meshes.size())
            FollowBones();
    }
    for (USkeletalMeshComponent* const mesh : meshes)
        if (FSkeletalMeshObject* const object = GetMeshObject(mesh)) {
            WatchPose(mesh);
            object->Update(mesh->PredictedLODLevel, mesh, mesh->ActiveMorphs);
            GLatePoses.Counts.Sent++;
        }
    meshes.clear();
    auto& counts = GLatePoses.Counts;
    if (++counts.Ticks < 600)
        return;
    std::fprintf(stderr, "poses in 600 ticks: %u made, %u sent; %u parts were behind the mesh they follow, by %.0f units at most, %u actors behind their bone; %u bad places or bones told\n",
                 static_cast<unsigned>(counts.Asked), static_cast<unsigned>(counts.Sent), static_cast<unsigned>(counts.Parts), static_cast<double>(counts.MostPart),
                 static_cast<unsigned>(counts.Actors), static_cast<unsigned>(counts.Told));
    counts = {};
}
#endif

// 823ebcd8
void USkeletalMeshComponent::Attach()
{
    if (SkeletalMesh)
        MeshObject = CreateSkeletalMeshObject(this, SkeletalMesh->IsCPUSkinned());
    Super::Attach();

    if (HasBegunPlay() && !Animations && AnimTreeTemplate) {
        AnimTickArray.Empty();
        InstanceAnimTree(AnimTreeTemplate);
    } else {
        InitAnimTree();
    }

    if (!FaceFXActorInstance && SkeletalMesh && SkeletalMesh->FaceFXAsset) {
        FxActorInstance* instance = new FxActorInstance(nullptr);
        FaceFXActorInstance = instance;
        instance->SetActor(static_cast<FxActor*>(SkeletalMesh->FaceFXAsset->FaceFXActor));
        instance->Player.SetReportEnds(false);
    }

    bRequiredBonesUpToDate = 0;
    UpdateParentBoneMap();
    UpdateSkelPose(0.f, 1);
    if (bAttached)
        UpdateTransform();
}

// 823ec658
void USkeletalMeshComponent::Detach()
{
#if defined(__vita__)
    ForgetPose(this);
#endif
    Super::Detach();
    for (INT i = 0; i < Attachments.Num(); i++)
        if (UActorComponent* component = Attachments(i).Component)
            component->ConditionalDetach();
    delete static_cast<FxActorInstance*>(FaceFXActorInstance);
    FaceFXActorInstance = nullptr;
    if (FSkeletalMeshObject* object = GetMeshObject(this)) {
        object->ReleaseResources();
        BeginCleanup(object);
        MeshObject = nullptr;
    }
}

// 823ebea0
void USkeletalMeshComponent::BeginPlay()
{
    if (!Animations && AnimTreeTemplate) {
        Animations = AnimTreeTemplate->CopyAnimTree(this);
        InitAnimTree();
        UpdateSkelPose(0.f, 1);
        if (bAttached)
            UpdateTransform();
    }
    for (INT i = 0; i < Attachments.Num(); i++)
        if (UActorComponent* component = Attachments(i).Component)
            if (component->bAttached)
                component->BeginPlay();
}

// 823ecf10
void USkeletalMeshComponent::SetParentToWorld(const FMatrix& parentToWorld)
{
    if (bTransformFromAnimParent && ParentAnimComponent)
        return;
    CachedParentToWorld = parentToWorld;
    SetTransformedToWorld();
}

// 823ecf70
void USkeletalMeshComponent::SetTransformedToWorld()
{
    LocalToWorld = CachedParentToWorld;
    if (AbsoluteTranslation)
        MatrixRow(LocalToWorld, 3) = FVector{};
    if (AbsoluteRotation || AbsoluteScale) {
        FVector columns[3] = {{LocalToWorld.XPlane.X, LocalToWorld.YPlane.X, LocalToWorld.ZPlane.X},
                              {LocalToWorld.XPlane.Y, LocalToWorld.YPlane.Y, LocalToWorld.ZPlane.Y},
                              {LocalToWorld.XPlane.Z, LocalToWorld.YPlane.Z, LocalToWorld.ZPlane.Z}};
        if (AbsoluteScale)
            for (FVector& column : columns)
                if (Dot(column, column) > 1e-8f)
                    column = SafeNormal(column);
        if (AbsoluteRotation) {
            columns[0] = {std::sqrt(Dot(columns[0], columns[0])), 0.f, 0.f};
            columns[1] = {0.f, std::sqrt(Dot(columns[1], columns[1])), 0.f};
            columns[2] = {0.f, 0.f, std::sqrt(Dot(columns[2], columns[2]))};
        }
        MatrixRow(LocalToWorld, 0) = {columns[0].X, columns[1].X, columns[2].X};
        MatrixRow(LocalToWorld, 1) = {columns[0].Y, columns[1].Y, columns[2].Y};
        MatrixRow(LocalToWorld, 2) = {columns[0].Z, columns[1].Z, columns[2].Z};
    }

    FMatrix offset = MatrixIdentity;
    if (SkeletalMesh && !bForceRawOffset && !(ParentAnimComponent && bTransformFromAnimParent)) {
        FMatrix translation = MatrixIdentity;
        MatrixRow(translation, 3) = SkeletalMesh->Origin;
        offset = translation * MakeRotationMatrix(SkeletalMesh->RotOrigin);
    }
    LocalToWorld = offset * MakeScaleRotationTranslationMatrix(Scale3D * Scale, Rotation, Translation) * LocalToWorld;
    WorldToLocal = MatrixInverse(LocalToWorld);
    LocalToWorldDeterminant = MatrixDeterminant(LocalToWorld);
}

// 823ebf78
void USkeletalMeshComponent::UpdateTransform()
{
    CENSUS_SCOPE("game/animation", "bones sent to the renderer");
    STAGE_SCOPE("tick: skeletal transforms");
    if (ParentAnimComponent && bTransformFromAnimParent) {
        CachedParentToWorld = ParentAnimComponent->LocalToWorld;
        SetTransformedToWorld();
    }

    // (a step that runs across the frames is over when a tick begins: the bodies are where they stay in every group)
    const UBOOL bAfterPhysics = GetWorldTickGroup() == TG_PostAsyncWork || StepsRBPhysAcrossFrames();
    if (!bHasHadPhysicsBlendedIn && IsWorldInTick() && bAfterPhysics) {
        BlendInPhysics();
        bHasHadPhysicsBlendedIn = 1;
    }
    Super::UpdateTransform();

    // the bodies move until the physics are done. the rest is made again then.
    if (PhysicsAssetInstance && IsWorldInTick() && !bAfterPhysics) {
        bDirty = 1;
        return;
    }

    STAGE_SCOPE("tick: what hangs on bones placed");
    for (INT i = 0; i < Attachments.Num(); i++) {
        const FAttachment& attachment = Attachments(i);
        INT boneIndex = -1;
        if (attachment.BoneName != NAME_None && SkeletalMesh)
            boneIndex = SkeletalMesh->MatchRefBone(attachment.BoneName);
        if (!attachment.Component || boneIndex == -1)
            continue;
        FVector scale = attachment.RelativeScale;
        if (scale.X == 0.f && scale.Y == 0.f && scale.Z == 0.f)
            scale = {1.f, 1.f, 1.f};
        const FMatrix toWorld = MakeScaleRotationTranslationMatrix(scale, attachment.RelativeRotation, attachment.RelativeLocation)
            * SpaceBases(boneIndex) * LocalToWorld;
        if (attachment.Component->bAttached)
            attachment.Component->ConditionalUpdateTransform(toWorld);
        else
            attachment.Component->ConditionalAttach(Scene, Owner, toWorld);
    }

    if (Owner && HasBegunPlay()) {
        for (INT i = 0; i < Owner->Attached.Num(); i++) {
            AActor* other = Owner->Attached(i);
            if (!other || other->BaseSkelComponent != this || !other->Outer || IsLevelBusy(other->Outer))
                continue;
            const INT boneIndex = MatchRefBone(other->BaseBoneName);
            if (boneIndex == -1)
                continue;
            FMatrix bone = GetBoneMatrix(boneIndex);
            RemoveScaling(bone);
            const FMatrix place = MakeRotationTranslationMatrix(other->RelativeRotation, other->RelativeLocation) * bone;
            FCheckResult hit;
            GWorld->MoveActor(other, MatrixRow(place, 3) - other->Location, MatrixRotator(place), 1, hit);
#if defined(__vita__)
            // (in a tick that updates only what it collides with)
            if (SendsPosesLate())
                GLatePoses.OnBones.push_back(other);
#endif
        }
    }

#if defined(__vita__)
    if (MeshObject && SendsPosesLate()) {
        NotePose(this);
        return;
    }
#endif
    if (FSkeletalMeshObject* object = GetMeshObject(this))
        object->Update(PredictedLODLevel, this, ActiveMorphs);
}

// 823ec728
void USkeletalMeshComponent::TickAnimNodes(FLOAT deltaTime)
{
    CENSUS_SCOPE("game/animation", "animation nodes ticked");
    TickTag++;
    Animations->TotalWeightAccumulator = 1.f;
    for (INT i = 0; i < AnimTickArray.Num(); i++) {
        UAnimNode* node = AnimTickArray(i);
        const FLOAT weight = node->TotalWeightAccumulator;
        node->TotalWeightAccumulator = 0.f;
        node->bJustBecameRelevant = 0;
        node->NodeTotalWeight = weight >= 1.f ? 1.f : weight;

        const UBOOL bHasWeight = node->NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH;
        if (!node->bRelevant && bHasWeight) {
            node->OnBecomeRelevant();
            node->bRelevant = 1;
            node->bJustBecameRelevant = 1;
        } else if (node->bRelevant && !bHasWeight) {
            node->OnCeaseRelevant();
            node->bRelevant = 0;
        }

        if (!node->bSkipTickWhenZeroWeight || node->NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH) {
            node->NodeTickTag = TickTag;
            node->TickAnim(deltaTime, node->NodeTotalWeight);
        }
    }
}


#if defined(__vita__)
#include <cstdlib>
#include <unordered_map>
// ticks asked for and ticks of things that take turns, for the line in UnGameViewportDraw.cpp (0 skeletal meshes, 1 particle systems)
struct FPortTurns {
    DWORD Asked, Later;
};
extern FPortTurns GPortTurns[2];
namespace {
// a thing ticked once in so many ticks, for the time of all of them: false for a tick that is passed over (its time is kept),
// true with deltaTime made the sum. no time is lost: at a low frame rate its turn comes as soon as a tenth of a second is kept.
// things of different groups that begin together get their turns in different ticks, those of one group in the same
bool TakeTurn(const UObject* who, const void* group, FLOAT& deltaTime, INT every)
{
    GPortTurns[0].Asked++;
    GPortTurns[0].Later += every > 1;
    struct FPending {
        FLOAT Time = 0.f;
        INT Ticks = 0;
        INT Index = -1; // whose it is, with the name: an address is used again
        FName Name;
        bool IsOf(const UObject* object) const { return Index == object->Index && Name == object->GetFName(); }
    };
    static std::unordered_map<const UObject*, FPending> pending;
    if (every <= 1) {
        if (pending.empty())
            return true;
        if (const auto found = pending.find(who); found != pending.end()) {
            if (found->second.IsOf(who))
                deltaTime += found->second.Time;
            pending.erase(found);
        }
        return true;
    }
    // (things that are gone stay in the list, so a long one is emptied: what is there loses a tenth of a second at most)
    if (pending.size() >= 1024)
        pending.clear();
    FPending& kept = pending[who];
    if (!kept.IsOf(who)) {
        kept = {};
        kept.Index = who->Index;
        kept.Name = who->GetFName();
        kept.Ticks = static_cast<INT>((reinterpret_cast<std::uintptr_t>(group) >> 6) % static_cast<DWORD>(every));
    }
    kept.Time += deltaTime;
    if (++kept.Ticks < every && kept.Time < 0.1f)
        return false;
    // (kept in the list: its next turn is a whole round away)
    deltaTime = kept.Time;
    kept.Time = 0.f;
    kept.Ticks = 0;
    return true;
}
// whom a mesh belongs to: the character that bears the weapon or the part, which may be an actor of its own
const AActor* BearerOf(const USkeletalMeshComponent* mesh)
{
    const AActor* owner = mesh->Owner;
    for (INT step = 0; owner && owner->BaseSkelComponent && owner->BaseSkelComponent->Owner && owner->BaseSkelComponent->Owner != owner && step < 4; step++)
        owner = owner->BaseSkelComponent->Owner;
    return owner;
}
// a character and what it bears take the same turns: with turns of their own its weapon and its parts moved in other ticks than
// the hands and the head they are on. the largest and the last drawn of them decide
INT TurnsOf(const AActor* bearer, const USkeletalMeshComponent* mesh)
{
    FLOAT factor = 0.f, drawn = 0.f;
    const auto count = [&](const USkeletalMeshComponent* other) {
        factor = std::max(factor, other->MaxDistanceFactor);
        drawn = std::max(drawn, other->LastRenderTime);
    };
    count(mesh);
    const auto countAll = [&](const AActor* actor) {
        for (INT i = 0; i < actor->AllComponents.Num(); i++)
            if (const auto* const other = Cast<USkeletalMeshComponent>(actor->AllComponents(i)))
                count(other);
    };
    if (bearer) {
        // (what a scripted scene moves or animates is looked at)
        if (bearer->Physics == PHYS_Interpolating)
            return 1;
        // (what its own animation carries stood still in the ticks passed over and went their whole way in the next one)
        if (const APawn* const pawn = const_cast<AActor*>(bearer)->GetAPawn())
            if (const USkeletalMeshComponent* const body = pawn->Mesh)
                if (body->RootMotionMode != RMM_Ignore || body->PreviousRMM != RMM_Ignore || body->PendingRMM != RMM_Ignore || body->RootMotionRotationMode != RMRM_Ignore)
                    return 1;
        for (INT i = 0; i < bearer->LatentActions.Num(); i++)
            if (Cast<USeqAct_Interp>(bearer->LatentActions(i)))
                return 1;
        countAll(bearer);
        for (INT i = 0; i < bearer->Attached.Num(); i++)
            if (bearer->Attached(i))
                countAll(bearer->Attached(i));
    }
    const FLOAT time = GWorld->GetTimeSeconds();
    if (drawn <= 0.f)
        return 1;
    return drawn <= time - 0.3f ? 4 : factor < 0.02f ? 3 : factor < 0.05f ? 2 : 1;
}
}
#endif

static void PlaceAfterPose(USkeletalMeshComponent* mesh);
#if defined(__vita__)
bool BatchesPoses();
void AddPoseJob(USkeletalMeshComponent* mesh, FLOAT deltaTime);
#endif

// 823ec880
void USkeletalMeshComponent::Tick(FLOAT deltaTime)
{
    CENSUS_SCOPE("game/animation", "skeletal meshes ticked");
    STAGE_SCOPE("tick: skeletal meshes");
#if defined(__vita__)
    // a character that is small on the screen is animated every second tick, a very small one every third, one that is not
    // drawn every fourth: each new pose is skinned again on the cpu, and the gpu draws them at a third of the disc's rate
    // anyway. not for bodies the physics moves. EDAY_FAR_ANIM=0: every tick
    static const bool lessOften = !std::getenv("EDAY_FAR_ANIM") || std::atoi(std::getenv("EDAY_FAR_ANIM")) != 0;
    if (lessOften && MeshObject && !bUseSingleBodyPhysics && !(Owner && Owner->Physics == PHYS_RigidBody)) {
        const AActor* const bearer = BearerOf(this);
        if (!TakeTurn(this, bearer ? static_cast<const void*>(bearer) : this, deltaTime, TurnsOf(bearer, this)))
            return;
    }
#endif
    const UBOOL bBegunPlay = HasBegunPlay();
    if (MeshObject && Animations && bBegunPlay) {
        TickAnimNodes(deltaTime);
        if (UAnimTree* tree = Cast<UAnimTree>(Animations)) {
            for (INT i = 0; i < tree->SkelControlLists.Num(); i++) {
                for (USkelControlBase* control = tree->SkelControlLists(i).ControlHead; control; control = control->NextControl) {
                    // the control has only one bit for the tag, so this skips a control just when the whole tag is 0 or 1
                    if (static_cast<INT>(control->ControlTickTag) != TickTag) {
                        control->ControlTickTag = TickTag;
                        control->TickSkelControl(deltaTime, this);
                    }
                }
            }
        }
    }

    if (!bUpdateSkelWhenNotRendered && !(LastRenderTime > GWorld->GetTimeSeconds() - 1.f))
        return;
#if defined(__vita__)
    if (BatchesPoses()) {
        AddPoseJob(this, deltaTime);
        return;
    }
#endif
    UpdateSkelPose(deltaTime, 1);
    PlaceAfterPose(this);
}

// 823ed5f0
UBOOL USkeletalMeshComponent::IsValidComponent() const
{
    return SkeletalMesh && Super::IsValidComponent();
}

// 823eca90
INT USkeletalMeshComponent::GetNumElements() const
{
    return SkeletalMesh ? SkeletalMesh->Materials.Num() : 0;
}

// 823ecab0
UMaterialInstance* USkeletalMeshComponent::GetElementMaterial(INT index) const
{
    if (index < Materials.Num() && Materials(index))
        return Materials(index);
    return SkeletalMesh && index < SkeletalMesh->Materials.Num() ? SkeletalMesh->Materials(index) : nullptr;
}

// 823f0210: adds what is only in the second of two sorted lists
static void MergeBoneIndices(TArray<BYTE>& target, const TArray<BYTE>& other)
{
    for (INT i = 0, next = 0; next < other.Num(); i++) {
        const BYTE bone = other(next);
        if (i == target.Num())
            target.AddItem(bone);
        else if (target(i) < bone)
            continue;
        else if (target(i) > bone)
            InsertItem(target, i, bone);
        next++;
    }
}

static void SortBoneIndices(TArray<BYTE>& bones) // 823f6778
{
    std::sort(bones.GetData(), bones.GetData() + bones.Num());
}

// 823f02f8
#if defined(__vita__)
// the bones that components and actors are attached to, each once
static void AddBorneBones(const USkeletalMeshComponent* mesh, TArray<BYTE>& bones)
{
    const auto add = [&](FName name) {
        const INT bone = name != NAME_None ? mesh->SkeletalMesh->MatchRefBone(name) : -1;
        if (bone >= 0 && bone < 256 && bones.FindItem(static_cast<BYTE>(bone)) < 0)
            bones.AddItem(static_cast<BYTE>(bone));
    };
    for (INT i = 0; i < mesh->Attachments.Num(); i++)
        if (mesh->Attachments(i).Component)
            add(mesh->Attachments(i).BoneName);
    if (mesh->Owner)
        for (INT i = 0; i < mesh->Owner->Attached.Num(); i++)
            if (const AActor* const other = mesh->Owner->Attached(i); other && other->BaseSkelComponent == mesh)
                add(other->BaseBoneName);
}
// whether one of them came since the list of posed bones was made
static UBOOL LacksBorneBone(const USkeletalMeshComponent* mesh)
{
    TArray<BYTE> borne;
    AddBorneBones(mesh, borne);
    const BYTE* const posed = mesh->RequiredBones.GetData();
    for (INT i = 0; i < borne.Num(); i++)
        if (!std::binary_search(posed, posed + mesh->RequiredBones.Num(), borne(i)))
            return 1;
    return 0;
}
#endif

void USkeletalMeshComponent::RecalcRequiredBones(INT lodIndex)
{
    RequiredBones = GetLODRequiredBones(SkeletalMesh, lodIndex);

    // a mirrored bone reads the pose of its other side
    if (SkeletalMesh->SkelMirrorTable.Num() == LocalAtoms.Num()) {
        TArray<BYTE> mirrored;
        for (INT i = 0; i < RequiredBones.Num(); i++)
            mirrored.AddItem(static_cast<BYTE>(SkeletalMesh->SkelMirrorTable(RequiredBones(i)).SourceIndex));
        SortBoneIndices(mirrored);
        MergeBoneIndices(RequiredBones, mirrored);
    }

    if (PhysicsAsset) {
        TArray<BYTE> bodies;
        for (INT i = 0; i < PhysicsAsset->BodySetup.Num(); i++) {
            const INT boneIndex = SkeletalMesh->MatchRefBone(PhysicsAsset->BodySetup(i)->BoneName);
            if (boneIndex != -1)
                bodies.AddItem(static_cast<BYTE>(boneIndex));
        }
        SortBoneIndices(bodies);
        MergeBoneIndices(RequiredBones, bodies);
    }
#if defined(__vita__)
    // port: the bones that something hangs on are posed at every level of detail. the lower levels leave some of them out, and a
    // weapon or a helmet then stays at the last pose they had
    TArray<BYTE> borne;
    AddBorneBones(this, borne);
    SortBoneIndices(borne);
    MergeBoneIndices(RequiredBones, borne);
#endif
    EnsureParentsPresent(RequiredBones, SkeletalMesh);
}

// the part of 823f0520 that gives the motion of the root bone to the actor
void USkeletalMeshComponent::ApplyRootMotion(FBoneAtom& motion, UBOOL bHasRootMotion, FLOAT deltaTime)
{
    if (PendingRMM != OldPendingRMM) {
        if (RootMotionMode == PendingRMM) {
            OldPendingRMM = PendingRMM;
        } else if (PendingRMM == RMM_Ignore && bHasRootMotion && bRMMOneFrameDelay != 1) {
            // the animation still moves the root this frame
            bRMMOneFrameDelay = 1;
        } else {
            RootMotionMode = PendingRMM;
            bRMMOneFrameDelay = 0;
            OldPendingRMM = PendingRMM;
        }
    }

    if (bHasRootMotion && RootMotionMode != RMM_Ignore) {
        motion.Translation = TransformNormal(LocalToWorld, motion.Translation);
        const FVector& scale = RootMotionAccelScale;
        if (scale.X != 1.f || scale.Y != 1.f || scale.Z != 1.f)
            motion.Translation = {scale.X * motion.Translation.X, scale.Y * motion.Translation.Y, scale.Z * motion.Translation.Z};
        if (Owner && bRootMotionExtractedNotify) {
            struct {
                USkeletalMeshComponent* SkelComp;
                FBoneAtom ExtractedRootMotionDelta;
            } parms = {this, motion};
            Owner->ProcessEvent(Owner->FindFunctionChecked(ENGINE_RootMotionExtracted), &parms);
            motion = parms.ExtractedRootMotionDelta;
        }
        RootMotionDelta.Translation = motion.Translation + RootMotionDelta.Translation;
        RootMotionVelocity = motion.Translation * (1.f / deltaTime);
    } else {
        RootMotionDelta.Translation = FVector{};
        RootMotionVelocity = FVector{};
    }

    if (bHasRootMotion && RootMotionRotationMode != RMRM_Ignore) {
        const FQuat toWorld = MatrixQuat(LocalToWorld);
        RootMotionDelta.Rotation = toWorld * motion.Rotation * Inverse(toWorld);
        NormalizeQuat(RootMotionDelta.Rotation);
    } else {
        RootMotionDelta.Rotation = QuatIdentity;
    }

    const UBOOL bRotate = RootMotionRotationMode == RMRM_RotateActor;
    if (bHasRootMotion && Owner
        && (RootMotionMode == RMM_Translate || bRotate || (RootMotionMode == RMM_Ignore && PreviousRMM == RMM_Translate))) {
        // the first frame of a new mode does not move
        const UBOOL bTranslate = RootMotionMode == RMM_Translate && PreviousRMM == RMM_Translate;
        const FVector translation = bTranslate ? RootMotionDelta.Translation : FVector{};
        const FRotator rotation = bRotate ? MatrixRotator(MakeQuatMatrix(RootMotionDelta.Rotation, FVector{})) : FRotator{};
        if (!IsZero(rotation) || Dot(translation, translation) > 1e-8) {
            FCheckResult hit;
            GWorld->MoveActor(Owner, translation, Owner->Rotation + rotation, 0, hit);
            if (bTranslate)
                RootMotionDelta.Translation = FVector{};
            if (bRotate) {
                Owner->DesiredRotation = Owner->Rotation;
                APawn* pawn = Cast<APawn>(Owner);
                if (pawn && pawn->Controller && pawn->Controller->bForceDesiredRotation)
                    pawn->Controller->DesiredRotation = Owner->Rotation;
            }
        }
    }

    if (RootMotionMode != PreviousRMM) {
        if (bRootMotionModeChangeNotify && Owner) {
            struct {
                USkeletalMeshComponent* SkelComp;
            } parms = {this};
            Owner->ProcessEvent(Owner->FindFunctionChecked(ENGINE_RootMotionModeChanged), &parms);
        }
        PreviousRMM = RootMotionMode;
    }
}

// 823f0520, in three parts: what the game thread sets up, the blend of the animations (which touches this mesh alone), and what
// the pose is used for
struct FSkelPoseJob {
    USkeletalMeshComponent* Mesh;
    FLOAT DeltaTime;
    UBOOL bTickFaceFX;
    INT bOldIgnoreControllers = 0;
    UBOOL bTeleportBodies = 0;
    FBoneAtom Motion = BoneAtomIdentity;
    INT bHasRootMotion = 0;
    UBOOL bPosed = 0; // there is something to pose
    INT NumPlaced = 0; // of the required bones, those that are placed already
    UBOOL bHasBox = 0; // the box of the bodies was made for a mesh that stands at BoxPlace
    FBox Box = {};
    FMatrix BoxPlace = {};
};
INT ComposeFreeBones(USkeletalMeshComponent* mesh); // UnSkelControl.cpp

// the job whose pose is being used
static const FSkelPoseJob* GPlacedJob;

// false when there is nothing to pose
static UBOOL PrepareSkelPose(FSkelPoseJob& job)
{
    USkeletalMeshComponent* const mesh = job.Mesh;
    if (!mesh->SkeletalMesh)
        return 0;
    job.bOldIgnoreControllers = mesh->bIgnoreControllers;
    const INT numBones = RefSkeleton(mesh->SkeletalMesh).Num();
    if (mesh->SpaceBases.Num() != numBones) {
        // nothing is there yet that a controller could start from
        mesh->SpaceBases.Empty();
        mesh->SpaceBases.AddZeroed(numBones);
        mesh->bIgnoreControllers = 1;
    }
    if (mesh->LocalAtoms.Num() != numBones) {
        mesh->LocalAtoms.Empty();
        mesh->LocalAtoms.AddZeroed(numBones);
    }
    if (!mesh->SpaceBases.Num()) {
        mesh->bIgnoreControllers = job.bOldIgnoreControllers;
        return 0;
    }

    const FSkeletalMeshObject* object = GetMeshObject(mesh);
    const INT lastLOD = mesh->SkeletalMesh->LODModels.ArrayNum - 1;
    if (mesh->ForcedLodModel > 0)
        mesh->PredictedLODLevel = mesh->ForcedLodModel - 1;
    else if (!object)
        mesh->PredictedLODLevel = lastLOD;
    else if (object->MinDesiredLODLevel < 0)
        mesh->PredictedLODLevel = 0;
    else
        mesh->PredictedLODLevel = object->MinDesiredLODLevel < lastLOD ? object->MinDesiredLODLevel : lastLOD;
    if (mesh->PredictedLODLevel != mesh->OldPredictedLODLevel)
        mesh->bRequiredBonesUpToDate = 0;
    mesh->OldPredictedLODLevel = mesh->PredictedLODLevel;
    if (object)
        mesh->MaxDistanceFactor = object->MaxDistanceFactor;

    const UBOOL bRecentlyRendered = GWorld->GetTimeSeconds() - mesh->LastRenderTime < 1.f;
    const UBOOL bTooFar = mesh->MinDistFactorForKinematicUpdate > 0.f
        && (mesh->MaxDistanceFactor < mesh->MinDistFactorForKinematicUpdate || !bRecentlyRendered);
    if (mesh->bNotUpdatingKinematicDueToDistance && !bTooFar) {
        mesh->SetBlockRigidBody(1);
        job.bTeleportBodies = 1;
    } else if (!mesh->bNotUpdatingKinematicDueToDistance && bTooFar) {
        mesh->SetBlockRigidBody(0);
    }
    mesh->bNotUpdatingKinematicDueToDistance = bTooFar;

#if defined(__vita__)
    if (mesh->bRequiredBonesUpToDate && mesh->PredictedLODLevel > 0 && LacksBorneBone(mesh))
        mesh->bRequiredBonesUpToDate = 0;
#endif
    if (!mesh->bRequiredBonesUpToDate) {
        mesh->RecalcRequiredBones(mesh->PredictedLODLevel);
        mesh->bRequiredBonesUpToDate = 1;
    }
    return 1;
}

static void BlendSkelPose(FSkelPoseJob& job)
{
    USkeletalMeshComponent* const mesh = job.Mesh;
    if (mesh->Animations && !mesh->bForceRefpose) {
        mesh->CachedAtomsTag++;
        mesh->Animations->GetBoneAtoms(mesh->LocalAtoms, mesh->RequiredBones, job.Motion, job.bHasRootMotion);
    } else {
        FillWithRefPose(mesh->LocalAtoms, mesh->RequiredBones, RefSkeleton(mesh->SkeletalMesh));
    }
}

static void PlaceRootAtom(USkeletalMeshComponent* mesh)
{
    FBoneAtom& root = mesh->LocalAtoms(0);
    if (mesh->bForceDiscardRootMotion) {
        root.Translation = FVector{};
        root.Rotation = QuatIdentity;
    }
    mesh->RootBoneTranslation = root.Translation - RefSkeleton(mesh->SkeletalMesh)(0).BonePos.Position;
}

#if defined(__vita__)
// what a pool thread can do of the rest: the bones no controller moves, and the box round the bodies when all are placed.
// a face moves its bones first, on the game thread. EDAY_COMPOSE_IN_TURN=1: all of it there
static void ComposeBesideBlend(FSkelPoseJob& job)
{
    static const bool off = std::getenv("EDAY_COMPOSE_IN_TURN") != nullptr;
    USkeletalMeshComponent* const mesh = job.Mesh;
    if (off || mesh->SkeletalMesh->FaceFXAsset)
        return;
    PlaceRootAtom(mesh);
    job.NumPlaced = ComposeFreeBones(mesh);
    if (job.NumPlaced < mesh->RequiredBones.Num() || !mesh->PhysicsAsset || mesh->ParentAnimComponent || mesh->SkeletalMesh->BoundsPreviewAsset
        || mesh->PhysicsWeight > 0.f || mesh->bEnableFullAnimWeightBodies)
        return;
    job.Box = mesh->PhysicsAsset->CalcAABB(mesh);
    job.BoxPlace = mesh->LocalToWorld;
    job.bHasBox = 1;
}
#endif

static void FinishSkelPose(FSkelPoseJob& job)
{
    USkeletalMeshComponent* const mesh = job.Mesh;
    if (job.DeltaTime > 0.f)
        mesh->ApplyRootMotion(job.Motion, job.bHasRootMotion, job.DeltaTime);

    PlaceRootAtom(mesh);

    mesh->ActiveMorphs.Empty();
    if (UAnimTree* tree = Cast<UAnimTree>(mesh->Animations))
        for (INT i = 0; i < tree->RootMorphNodes.Num(); i++)
            if (tree->RootMorphNodes(i))
                tree->RootMorphNodes(i)->GetActiveMorphs(mesh->ActiveMorphs);

    if (mesh->SkeletalMesh->FaceFXAsset)
        mesh->UpdateFaceFX(mesh->LocalAtoms, job.bTickFaceFX);
    mesh->ComposeSkeleton(mesh->LocalAtoms, mesh->RequiredBones, job.NumPlaced);
    STAGE_SCOPE("tick: bodies brought to their bones");
    if (job.bTeleportBodies)
        mesh->UpdateRBBonesFromSpaceBases(1, 1);
    if (mesh->PhysicsAssetInstance && mesh->bUpdateJointsFromAnimation)
        mesh->UpdateRBJointMotors();
    mesh->bHasHadPhysicsBlendedIn = 0;
    mesh->bIgnoreControllers = job.bOldIgnoreControllers;
}

void USkeletalMeshComponent::UpdateSkelPose(FLOAT deltaTime, UBOOL bTickFaceFX)
{
    CENSUS_SCOPE("game/animation", "poses made");
    STAGE_SCOPE("tick: poses made");
    FSkelPoseJob job{this, deltaTime, bTickFaceFX};
    if (!PrepareSkelPose(job))
        return;
    BlendSkelPose(job);
    FinishSkelPose(job);
}

// what a mesh's tick does with its new pose: the mesh, what hangs on it and its bodies go where the bones are
static void PlaceAfterPose(USkeletalMeshComponent* mesh)
{
    if (mesh->bDirty && mesh->Owner)
        mesh->ConditionalUpdateTransform(mesh->Owner->LocalToWorld());
    else if (mesh->bAttached)
        mesh->UpdateTransform();
    if (!mesh->bUseSingleBodyPhysics && mesh->PhysicsAssetInstance && mesh->bUpdateKinematicBonesFromAnimation && !mesh->bNotUpdatingKinematicDueToDistance) {
        STAGE_SCOPE("tick: bodies brought to their bones");
        mesh->UpdateRBBonesFromSpaceBases(0, 0);
    }
}

#if defined(__vita__)
// ---- port: the poses of a group of ticks are made together ----
// a mesh's tick moves its animation on and leaves the pose to the end of its group. there the blends of all meshes run side by side
// on this thread and the pool's two, each on its own mesh, and then each pose is finished and used in the meshes' order. who reads a
// mesh's bones later in the same group finds the pose of the tick before. EDAY_POSES_IN_TURN=1: each in its mesh's tick
namespace {
struct FPoseBatch {
    std::vector<FSkelPoseJob> Jobs;
    std::atomic<INT> Next{0}, Count{0}, InFlight{0};
    bool bMaking = false;
    DWORD Ticks = 0, Made = 0, ByPool = 0, Batches = 0;
};
FPoseBatch GPoseBatch;

// true when it blended one
bool BlendNextPose(bool pool)
{
    FPoseBatch& batch = GPoseBatch;
    batch.InFlight.fetch_add(1);
    INT index = batch.Next.load();
    bool took = false;
    while (!took && index < batch.Count.load())
        took = batch.Next.compare_exchange_weak(index, index + 1);
    if (took && batch.Jobs[static_cast<size_t>(index)].bPosed) {
        STAGE_SCOPE("tick: poses blended (all threads)");
        BlendSkelPose(batch.Jobs[static_cast<size_t>(index)]);
        ComposeBesideBlend(batch.Jobs[static_cast<size_t>(index)]);
        if (pool)
            __atomic_fetch_add(&batch.ByPool, 1, __ATOMIC_RELAXED);
    }
    batch.InFlight.fetch_sub(1);
    return took;
}
class FPoseBlendWork final : public FQueuedWork {
public:
    void DoWork() override
    {
        while (BlendNextPose(true)) {
        }
    }
    void Abandon() override { bQueued.store(false); }
    void Dispose() override { bQueued.store(false); }
    std::atomic<bool> bQueued{false};
};
FPoseBlendWork GPoseBlendWork[2];
}

bool BatchesPoses()
{
    static const bool off = std::getenv("EDAY_POSES_IN_TURN") != nullptr;
    return !off && GThreadPool && GWorld && GWorld->InTick && !GPoseBatch.bMaking;
}
void ForgetPoseJob(const USkeletalMeshComponent* mesh)
{
    for (FSkelPoseJob& job : GPoseBatch.Jobs)
        if (job.Mesh == mesh)
            job.Mesh = nullptr;
}
void AddPoseJob(USkeletalMeshComponent* mesh, FLOAT deltaTime)
{
    // (a mesh ticked twice in a group keeps its first job's place and the time of both)
    for (FSkelPoseJob& job : GPoseBatch.Jobs)
        if (job.Mesh == mesh) {
            job.DeltaTime += deltaTime;
            return;
        }
    GPoseBatch.Jobs.push_back({mesh, deltaTime, 1});
}
// the end of a group of ticks
void MakeOwedPoses()
{
    FPoseBatch& batch = GPoseBatch;
    if (batch.Jobs.empty() || batch.bMaking)
        return;
    STAGE_SCOPE("tick: poses made together");
    batch.bMaking = true;
    // (what the game thread alone may do comes first. a mesh with nothing to pose is still placed in its turn)
    size_t kept = 0;
    for (FSkelPoseJob& job : batch.Jobs)
        kept += job.bPosed = job.Mesh && PrepareSkelPose(job);
    if (kept) {
        kept = batch.Jobs.size();
        batch.Next.store(0);
        batch.Count.store(static_cast<INT>(kept));
        for (FPoseBlendWork& work : GPoseBlendWork)
            if (kept > 1 && !work.bQueued.exchange(true))
                GThreadPool->AddQueuedWork(&work);
        while (BlendNextPose(false)) {
        }
        // (a pool thread that is in the middle of one; one that comes later finds none)
        while (batch.InFlight.load())
            appSleep(DWORD(0));
        batch.Count.store(0);
        while (batch.InFlight.load())
            appSleep(DWORD(0));
    }
    // (a pose's use may move actors, whose meshes may go: such a job has lost its mesh by its turn)
    for (size_t i = 0; i < batch.Jobs.size(); i++) {
        FSkelPoseJob job = batch.Jobs[i];
        if (!job.Mesh)
            continue;
        if (job.bPosed)
            FinishSkelPose(job);
        if (batch.Jobs[i].Mesh) {
            GPlacedJob = &job;
            PlaceAfterPose(job.Mesh);
            GPlacedJob = nullptr;
        }
        batch.Made += job.bPosed != 0;
    }
    batch.Jobs.clear();
    batch.Batches++;
    batch.bMaking = false;
}
void ReportPoseBatches()
{
    FPoseBatch& batch = GPoseBatch;
    if (++batch.Ticks < 600)
        return;
    std::fprintf(stderr, "poses made together in 600 ticks: %u poses in %u batches, %u of them blended by the pool's threads\n", static_cast<unsigned>(batch.Made),
                 static_cast<unsigned>(batch.Batches), static_cast<unsigned>(__atomic_exchange_n(&batch.ByPool, 0, __ATOMIC_RELAXED)));
    batch.Ticks = batch.Made = batch.Batches = 0;
}
#endif

// 823f10b0
UBOOL USkeletalMeshComponent::LegLineCheck(const FVector& start, const FVector& end, FVector& hitLocation, FVector& hitNormal)
{
    if (!Owner)
        return 0;
    FCheckResult hit;
    if (GWorld->SingleLineCheck(hit, Owner, end, start, 0x20df))
        return 0;
    hitLocation = hit.Location;
    hitNormal = hit.Normal;
    return 1;
}

// 823f11b0: the bodies give the best box, then the box of the mesh
void USkeletalMeshComponent::UpdateBounds()
{
    STAGE_SCOPE("tick: boxes round the meshes' bodies");
    if (GPlacedJob && GPlacedJob->Mesh == this && GPlacedJob->bHasBox && !std::memcmp(&LocalToWorld, &GPlacedJob->BoxPlace, sizeof(LocalToWorld))) {
        Bounds = BoxBounds(GPlacedJob->Box);
        return;
    }
    const UBOOL bCanUseBodies = IsUniform(TotalScale(this)) && SpaceBases.Num() > 0;
    if (SkeletalMesh && SkeletalMesh->BoundsPreviewAsset && bCanUseBodies) {
        Bounds = BoxBounds(SkeletalMesh->BoundsPreviewAsset->CalcAABB(this));
    } else if (PhysicsAsset && bCanUseBodies) {
        Bounds = BoxBounds(PhysicsAsset->CalcAABB(this));
    } else if (ParentAnimComponent && ParentAnimComponent->PhysicsAsset && bCanUseBodies) {
        Bounds = BoxBounds(ParentAnimComponent->PhysicsAsset->CalcAABB(this));
    } else if (SkeletalMesh) {
        FBoxSphereBounds bounds = SkeletalMesh->Bounds;
        bounds.Origin = RootBoneTranslation + bounds.Origin;
        Bounds = TransformBounds(bounds, LocalToWorld);
    } else {
        Bounds.Origin = FVector{};
        Bounds.BoxExtent = {HALF_WORLD_MAX, HALF_WORLD_MAX, HALF_WORLD_MAX};
        Bounds.SphereRadius = std::sqrt(3.f * HALF_WORLD_MAX * HALF_WORLD_MAX);
    }
}
