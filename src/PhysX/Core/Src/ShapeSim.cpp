#include "ClothManager.h"
#include "ShapeSim.h"

#include "Body.h"
#include "CompoundShapeSim.h"
#include "ContactPair.h"
#include "NpShape.h"
#include "PxdContact.h"
#include "RaycastHit.h"
#include "Scene.h"

namespace
{
constexpr u32 MaxGroups = 32;

NxMat34 ToMatrix(const Pose& pose)
{
    NxMat34 matrix;
    matrix.M.FromQuat(pose.q);
    matrix.t = pose.p;
    return matrix;
}
}

// 829beb98
ShapeSim::ShapeSim(const ShapeCoreDesc& desc, Scene* scene, u32 broadPhaseGroup)
    : Compound(desc.compound ? desc.compound->GetSim() : nullptr), Local{desc.orientation, desc.position}, ApiBase(desc.apiBase),
      ApiShape(desc.apiShape), SkinWidth(desc.skinWidth), ApiActor(desc.actor), OwnerBody(static_cast<Body*>(desc.body)),
      OwnerScene(scene), GroupsMask(desc.groupsMask), BroadPhaseGroup(broadPhaseGroup), ActorGroup(desc.actorGroup),
      Material(desc.material), Flags(static_cast<u16>(desc.shapeFlags)), Skeleton(desc.ccdSkeleton)
{
    if (!OwnerBody && !Compound)
    {
        StaticActor = new ShapeActor(&scene->Framework, false, PX_ACTOR_SHAPE);
        StaticActor->OwnShape = this;
    }
    SetGroup(desc.group);
    Prunable.Owner = this;
    GPrunableBoxCallback = [](ShapeSim* shape, NxBounds3& box) { shape->ComputeWorldBounds(box); };         // 829bc860
    GPrunableSphereCallback = [](ShapeSim* shape, NxSphere& sphere) { shape->GetWorldSphere(sphere); };     // 829bc870
    UseLocalPoseInWorld();
    if (!OwnerBody)
        return;
    WorldPoseStamp = PreviousPoseStamp = BoundsStamp = OwnerBody->PoseStamp - 1;
    if (Skeleton)
        OwnerBody->State |= BODY_HAS_CCD_SHAPES;
}

void ShapeSim::UseLocalPoseInWorld() { WorldPose = PreviousPose = ToMatrix(Local); }

// 829bd328
void ShapeSim::OnLocalPoseSet()
{
    OnMassFrameChanged();
    if (OwnerBody)
        WorldPoseStamp = OwnerBody->PoseStamp - 1;
    if (Compound)
        Compound->OnBodyMoved();
    else
        OnBodyMoved();
}

// 829bd640
void ShapeSim::SetLocalPosition(const NxVec3& position)
{
    Local.p = position;
    if (!OwnerBody)
        WorldPose.t = PreviousPose.t = position;
    OnLocalPoseSet();
}

// 829bd6a0
void ShapeSim::SetLocalOrientation(const NxQuat& orientation)
{
    Local.q = orientation;
    if (!OwnerBody)
    {
        WorldPose.M.FromQuat(orientation);
        PreviousPose.M = WorldPose.M;
    }
    OnLocalPoseSet();
}

// 829bd7e8
void ShapeSim::SetLocalPose(const NxVec3& position, const NxQuat& orientation)
{
    Local = {orientation, position};
    if (!OwnerBody)
        UseLocalPoseInWorld();
    OnLocalPoseSet();
}

// 829be9c8
void ShapeSim::SetFlags(u32 flags)
{
    const bool wasDisabled = Flags & NX_SF_DISABLE_SCENE_QUERIES;
    const bool disabled = flags & NX_SF_DISABLE_SCENE_QUERIES;
    if (!wasDisabled && disabled)
        OwnerScene->Pruning.Remove(Prunable);
    else if (wasDisabled && !disabled)
        OwnerScene->Pruning.Add(Prunable);
    const u16 before = Flags;
    Flags = static_cast<u16>(flags);
    if (before != Flags)
        RefilterPairs(nullptr, false);
}

// 829beb30
void ShapeSim::SetMaterial(u16 material)
{
    Material = material;
    RefilterPairs(nullptr, false);
}

// 829beb48
void ShapeSim::SetSkinWidth(NxReal skinWidth)
{
    SkinWidth = skinWidth;
    RefilterPairs(nullptr, true);
}

// 829bea78, 829beb88
void ShapeSim::SetGroup(u16 group)
{
    if (group >= MaxGroups)
        NxReportError(NXE_INVALID_PARAMETER, NX_SOURCE_FILE("SDKs\\Core\\Common\\src\\Shape.cpp"), 0x10b, nullptr, "group ID must be < 32!");
    else
        Group = group;
    Prunable.GroupBit = 1u << Group;
    RefilterPairs(nullptr, false);
}

// 829beaf8
void ShapeSim::SetGroupsMask(const NxGroupsMask& mask)
{
    GroupsMask = mask;
    RefilterPairs(nullptr, false);
}

// 829beb58
void ShapeSim::SetActorFlags(u32 flags)
{
    ActorFlags = flags;
    RefilterPairs(nullptr, false);
}

// 829beb70
void ShapeSim::SetActorGroup(u16 group)
{
    ActorGroup = group;
    RefilterPairs(nullptr, false);
}

PxActor* ShapeSim::GetActor() const
{
    if (OwnerBody)
        return OwnerBody;
    return Compound ? Compound->StaticActor : StaticActor;
}

// 829be758
void ShapeSim::RefilterPairs(const ShapeSim* other, bool skinChanged)
{
    PxActor* actor = GetActor();
    if (!actor)
        return;
    for (Interaction* interaction : actor->Interactions)
    {
        if (interaction->Type != 0 && interaction->Type != 1)
            continue;
        ShapePair* pair = static_cast<ShapePair*>(interaction);
        if (other && other != pair->Shapes[0] && other != pair->Shapes[1])
            continue;
        if (skinChanged)
            pair->Flags |= SHAPE_PAIR_SKIN_CHANGED;
        OwnerScene->QueueRefilter(pair);
    }
}

// 829bcbe0
void ShapeSim::OnBodyMoved()
{
    // other shapes reach the broad phase through the low level.
    if (!(State & SHAPE_ENTITY_QUEUED) && !Compound &&
        ((OwnerScene->BroadPhaseFlags & BROAD_PHASE_BOXES_ONLY) || Type == NX_SHAPE_COMPOUND || Type == NX_SHAPE_WHEEL ||
         (OwnerBody && (OwnerBody->State & BODY_HAS_CCD_SHAPES))))
    {
        State |= SHAPE_ENTITY_QUEUED;
        if (OwnerBroadPhase)
            OwnerBroadPhase->MovedShapes.PushBack(this);
    }
    State |= SHAPE_BOUNDS_OUTDATED;
    if (State & SHAPE_IN_MOVED_LIST)
        return;
    OwnerScene->MovedShapes.PushBack(this);
    State |= SHAPE_IN_MOVED_LIST;
}

// 829bcb60
void ShapeSim::UpdateBodyBounds()
{
    if (OwnerBody)
    {
        if (Compound)
        {
            Compound->UpdateBodyBounds();
        }
        else
        {
            NxSphere sphere;
            GetWorldSphere(sphere);
            OwnerBody->SetBoundingSphere(&sphere);
        }
    }
    OnBodyMoved();
}

// 829bcd20
void ShapeSim::OnMassFrameChanged()
{
    if (CollisionShape)
        PxdShapeSetPose(CollisionShape, OwnerBody || Type != NX_SHAPE_PLANE ? GetInstancePose() : GetFixedPose());
}

PxdAtomPose ShapeSim::GetInstancePose() const
{
    const Pose local = OwnerBody ? Multiply(Inverse(OwnerBody->LocalMassPose), Local) : Local;
    const Pose pose = Multiply(local, CollisionLocal);
    return {pose.p, pose.q};
}

// the end of every type's constructor.
void ShapeSim::CreateLowLevel(const PxdShapeDesc& desc)
{
    PhysicalShape = PxdShapeCreate(OwnerScene->LowLevel, desc);
    if (PhysicalShape)
        CreateInstance(GetInstancePose());
}

void ShapeSim::CreateInstance(const PxdAtomPose& pose)
{
    PxdShapeDesc instance;
    instance.type = PXD_SHAPE_INSTANCE;
    instance.atom = OwnerBody ? OwnerBody->LowLevelBody : 0;
    instance.shape = PhysicalShape;
    instance.pose = pose;
    CollisionShape = PxdShapeCreate(OwnerScene->LowLevel, instance);
}

// 829bd298
u32 ShapeSim::GetVisualizationColor() const { return IsTrigger() ? 0xffff00ff : 0xffffffff; }

bool ShapeSim::VisualizeShape(NxDebugRenderable& renderable)
{
    if (!(Flags & NX_SF_VISUALIZATION))
        return false;
    VisualizeSkeleton(renderable);
    return GNxSdkParameters[VISUALIZE_COLLISION_SHAPES] != 0.0f;
}

// 829bd980
void ShapeSim::VisualizeSkeleton(NxDebugRenderable& renderable)
{
    if (Skeleton && GNxSdkParameters[VISUALIZE_COLLISION_SKELETONS] != 0.0f)
        VisualizeCCDSkeleton(*Skeleton, renderable, GetWorldPose());
}

void ShapeSim::SetHit(NxRaycastHit& hit) const
{
    hit.shape = ApiShape;
    hit.u = hit.v = 0.0f;
    hit.faceID = hit.internalFaceID = 0;
    hit.flags = NX_RAYCAST_SHAPE | NX_RAYCAST_IMPACT | NX_RAYCAST_DISTANCE;
}

void ShapeSim::SetHitMaterial(NxRaycastHit& hit, u32 hintFlags) const
{
    if (!(hintFlags & NX_RAYCAST_MATERIAL))
        return;
    hit.flags |= NX_RAYCAST_MATERIAL;
    hit.materialIndex = Material;
}

// 829be468, 829be960
void ShapeSim::QueryWorldBounds(NxBounds3& bounds) const
{
    if (Prunable.Handle != NO_PRUNER_HANDLE)
    {
        bounds = const_cast<ShapePrunable&>(Prunable).RefreshBox();
        return;
    }
    NxBounds3 local{{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}};
    const NxMat34 pose = ApiBase->GetGlobalPose();
    const_cast<ShapeSim*>(this)->GetLocalBounds(local);
    const NxVec3 center = pose.Multiply((local.max + local.min) * 0.5f);
    const NxVec3 extents = RotatedExtents(pose.M, (local.max - local.min) * 0.5f);
    bounds = {center - extents, center + extents};
}

// 829bde98
const NxMat34& ShapeSim::GetWorldPose() const
{
    if (OwnerBody && OwnerBody->PoseStamp != WorldPoseStamp)
    {
        WorldPose = ToMatrix(Multiply(OwnerBody->ActorPose, Local));
        WorldPoseStamp = OwnerBody->PoseStamp;
    }
    return WorldPose;
}

// 829be0c8
const NxMat34& ShapeSim::GetPreviousWorldPose()
{
    if (OwnerBody && OwnerBody->PoseStamp != PreviousPoseStamp)
    {
        const Pose actor = Multiply({OwnerBody->PreviousRotation, OwnerBody->PreviousMassPosition}, Inverse(OwnerBody->LocalMassPose));
        PreviousPose = ToMatrix(Multiply(actor, Local));
        PreviousPoseStamp = OwnerBody->PoseStamp;
    }
    return PreviousPose;
}

const NxBounds3& ShapeSim::GetBounds()
{
    if ((State & SHAPE_BOUNDS_OUTDATED) || (OwnerBody && BoundsStamp != OwnerBody->PoseStamp))
    {
        if (OwnerBody)
            BoundsStamp = OwnerBody->PoseStamp;
        State &= ~SHAPE_BOUNDS_OUTDATED;
        ComputeWorldBounds(Bounds);
    }
    return Bounds;
}

// 829bd2c0
bool ShapeSim::IsInLowLevel() const
{
    const PxActor* actor = GetActor();
    return PhysicalShape && CollisionShape && actor && actor->BroadPhaseEntity;
}

// 829be820
void ShapeSim::RemoveContactParts()
{
    PxActor* actor = GetActor();
    if (!actor)
        return;
    for (Interaction* interaction : actor->Interactions)
    {
        if (interaction->Type != INTERACTION_CONTACT && interaction->Type != INTERACTION_TRIGGER)
            continue;
        auto& pair = *static_cast<ContactPair*>(interaction);
        for (u32 i = pair.PartCount; i-- > 0;)
        {
            ContactPart& part = pair.Parts[i];
            if (part.Shapes[0] != this && part.Shapes[1] != this)
                continue;
            if (part.Contact)
                PxdContactRelease(part.Contact);
            part.Contact = 0;
            part = pair.Parts[--pair.PartCount];
        }
    }
}

// 829bca78
void ShapeSim::SetSkeleton(CCDSkeleton* skeleton)
{
    Skeleton = skeleton;
    if (!OwnerBody)
        return;
    const u32 before = OwnerBody->State & BODY_HAS_CCD_SHAPES;
    if (skeleton)
        OwnerBody->State |= BODY_HAS_CCD_SHAPES;
    else if (!Compound || !static_cast<CompoundShapeSim*>(Compound)->HasSkeletonInside())
        OwnerBody->State &= ~BODY_HAS_CCD_SHAPES;
    if (before == (OwnerBody->State & BODY_HAS_CCD_SHAPES))
        return;
    // the broad phase uses a box for bodies with skeletons.
    ShapeSim* root = Compound ? Compound : this;
    BroadPhase* broadPhase = root->OwnerBroadPhase;
    broadPhase->RemoveShape(root);
    broadPhase->CreateEntity(root);
}

// 829bc998: the scene has empty hooks before and after it.
void ShapeSim::LeaveScene()
{
    CoreArray<BodyShape*>& moved = OwnerScene->MovedShapes;
    for (u32 i = 0; i < moved.Size();)
        if (moved[i] == this)
            moved.ReplaceWithLast(i);
        else
            ++i;
    State &= ~SHAPE_IN_MOVED_LIST;
    if (OwnerBroadPhase)
        OwnerBroadPhase->RemoveShape(this);
    OwnerBroadPhase = nullptr;
}

// 829bc8d8
void ShapeSim::ReleaseShape()
{
    SetSkeleton(nullptr);
    if (Compound)
        static_cast<CompoundShapeSim*>(Compound)->RemoveChild(this);
    else
    {
        OwnerScene->RemoveShape(this);
        if (OwnerBody)
            OwnerBody->SetRootShape(nullptr);
    }
    for (PxdHandle* shape : {&CollisionShape, &PhysicalShape})
    {
        if (*shape)
            PxdShapeRelease(*shape);
        *shape = 0;
    }
    DeleteThis();
}

void ShapeSim::Dispose()
{
    OwnerScene->SceneFlags |= SCENE_SHAPES_CHANGED;
    LeaveScene();
    OwnerScene->OnShapeDeleted(this);
    if (OwnerScene->Cloths)
        OwnerScene->Cloths->OnShapeDeleted(this);
    if (StaticActor)
        StaticActor->Destroy();
    if (Prunable.Handle != NO_PRUNER_HANDLE)
        OwnerScene->Pruning.Remove(Prunable);
}
