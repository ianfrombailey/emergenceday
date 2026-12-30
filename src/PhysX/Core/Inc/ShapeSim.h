// base of the simulation shapes: poses, filtering data and the link to the broad phase. numbers are console offsets.
#pragma once

#include "SkeletonVolume.h"
#include "Actor.h"
#include "BodyShape.h"
#include "BroadPhaseVolume.h"
#include "Pose.h"
#include "PruningEngine.h"
#include "PxdShape.h"

class Body;
class ContactPair;
class Scene;
class ShapeSim;
struct NxRaycastHit;

enum ShapeSimState : u16
{
    SHAPE_IN_COMPOUND = 0x1,
    SHAPE_ENTITY_QUEUED = 0x2,
    SHAPE_STATE_4 = 0x4,
    SHAPE_BOUNDS_OUTDATED = 0x8,
    SHAPE_IN_MOVED_LIST = 0x10,
};

constexpr u32 NX_SF_DISABLE_COLLISION = 0x10;
constexpr u32 ACTOR_DISABLE_COLLISION = 0x1;
constexpr u32 NX_SF_DISABLE_RAYCASTING = 0x40;
constexpr u32 NX_SF_DISABLE_SCENE_QUERIES = 0x4000;
constexpr u32 SHAPE_PAIR_SKIN_CHANGED = 0x400;

// the interactions of type 0 and 1: a pair of shapes that can touch. ContactPair is the only one there is.
class ShapePair : public Interaction
{
public:
    using Interaction::Interaction;

    u32 Flags = 0;                                      // 20
    ShapeSim* Shapes[2] = {};                           // 24
};

class ShapeSim : public BodyShape
{
public:
    ShapeSim(const ShapeCoreDesc& desc, Scene* scene, u32 broadPhaseGroup);

    NxVec3 GetLocalPosition() const { return Local.p; }
    NxQuat GetLocalOrientation() const { return Local.q; }
    void SetLocalPosition(const NxVec3& position);
    void SetLocalOrientation(const NxQuat& orientation);
    void SetLocalPose(const NxVec3& position, const NxQuat& orientation);
    void SetFlags(u32 flags);
    void SetMaterial(u16 material);
    void SetSkinWidth(NxReal skinWidth);
    void SetGroup(u16 group);
    void SetGroupsMask(const NxGroupsMask& mask);
    void SetActorFlags(u32 flags);
    void SetActorGroup(u16 group);
    bool HasFlags(u32 flags) const { return Flags & flags; }
    bool IsTrigger() const { return Flags & NX_TRIGGER_ENABLE; }

    void OnBodyMoved() override;                        // 1cc
    bool FollowsBodyAtOnce() const override { return false; }   // 1d4
    void OnMassFrameChanged() override;                 // 200
    // the bounds of the shape in the world, with its skin.
    virtual void ComputeWorldBounds(NxBounds3& bounds) = 0;     // 1f4
    // 1f8: around the shape in its own frame. pure on the console, each type has its own.
    virtual NxSphere GetLocalSphere() const { return {}; }
    // 1f0: pure on the console, a compound has none.
    virtual void GetLocalBounds(NxBounds3& bounds) {}
    // 1c4: the last step of the release.
    virtual void DeleteThis() = 0;
    virtual void Visualize(NxDebugRenderable& renderable) { VisualizeSkeleton(renderable); }     // 1c8
    // the shapes in a compound.
    virtual u32 GetChildCount() const { return 0; }     // 1bc
    virtual ShapeSim* GetChild(u32 index) const { return nullptr; }
    // the shape is about to be deleted, a wheel that rolls on it has no contact any more.
    virtual void ForgetContactShape(const ShapeSim* shape) {}
    // questions about the mesh at 14c, the mesh shape answers them.
    virtual bool IsHeightField() const { return false; }
    virtual bool HasPenetrationMap() const { return false; }
    virtual bool HasTriangleMaterials() const { return false; }
    // by the triangle number of the low level.
    virtual u16 GetTriangleMaterial(u32 triangle) const { return Material; }
    virtual u32 GetApiTriangle(u32 triangle) const { return triangle; }
    // 829da328: the new contact gets the mesh pages that the other shape touches.
    virtual void OnLowLevelContactMade(ContactPair& pair) {}

    // takes the shape out of its actor and the scene and deletes it.
    virtual void ReleaseShape();                        // 00
    // no more moves and overlaps, the pairs are deleted.
    virtual void LeaveScene();                          // 1d0
    void SetSkeleton(CCDSkeleton* skeleton);
    // the skeleton at a pose, for the continuous collision. nothing without a skeleton.
    void AddSkeletonTo(PlacedSkeletonVolume& volume, const Pose& pose) const;
    void AddSkeletonTo(MovingSkeletonVolume& volume, const Pose& pose, const NxVec3& localDirection, const NxVec3& direction) const;
    void GetSkeletonSize(u32& faceCount, u32& edgeCount, u32& vertexCount) const;
    // the pairs of the actor lose the parts with this shape.
    void RemoveContactParts();

    const NxMat34& GetWorldPose() const;
    // where the shape was before the step.
    const NxMat34& GetPreviousWorldPose();
    const NxBounds3& GetBounds();
    void UpdateBodyBounds();
    // true when the shape is in the low level and its actor in the broad phase.
    virtual bool IsInLowLevel() const;                          // 1fc

    // the actor that has the interactions of the shape, a body or the static actor.
    PxActor* GetActor() const;
    // the pairs with the other shape are filtered again, all pairs without one.
    void RefilterPairs(const ShapeSim* other, bool skinChanged);

    ShapeSim* Compound;                                 // 04
    mutable u32 WorldPoseStamp = 0;                             // 08
    mutable NxMat34 WorldPose;                                  // 0c
    u32 PreviousPoseStamp = 0;                          // 3c
    NxMat34 PreviousPose;                               // 40
    Pose Local;                                         // 70
    NpShape* ApiBase;                                   // 8c
    NxShape* ApiShape;                                  // 90: also the array of a shape that is alone
    NxReal SkinWidth;                                   // 94
    PxdHandle PhysicalShape = 0;                        // 98
    PxdHandle CollisionShape = 0;                       // 9c: the instance
    Pose CollisionLocal;                                // a0
    NxActor* ApiActor;                                  // bc
    u32 BoundsStamp = 0;                                // c0
    NxBounds3 Bounds{{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}};   // c4
    BroadPhase* OwnerBroadPhase = nullptr;              // dc
    ShapePrunable Prunable;                             // e0
    Body* OwnerBody;                                    // 10c
    Scene* OwnerScene;                                  // 110
    NxGroupsMask GroupsMask;                            // 114
    NxShapeType Type = NxShapeType(0x7fffffff);         // 124: the types set it
    u32 BroadPhaseGroup;                                // 128
    u16 ActorGroup;                                     // 12c
    u32 ActorFlags = 0;                                 // 130
    u16 Group = 0;                                      // 134
    u16 Material;                                       // 136
    u16 State = SHAPE_ENTITY_QUEUED | SHAPE_STATE_4 | SHAPE_BOUNDS_OUTDATED;    // 138
    u16 Flags;                                          // 13a
    CCDSkeleton* Skeleton;                              // 140
    ShapeActor* StaticActor = nullptr;                  // 148
    // from the pruner, or from the local bounds for a shape that is in none.
    void QueryWorldBounds(NxBounds3& bounds) const;

protected:
    ~ShapeSim() = default;
    // makes the shape in the low level and the instance on the body.
    void CreateLowLevel(const PxdShapeDesc& desc);
    void CreateInstance(const PxdAtomPose& pose);
    // the shape as the low level has it: on the mass frame of the body.
    PxdAtomPose GetInstancePose() const;
    // 829ef0a8: a plane that is not on a body makes the pose from its equation.
    virtual PxdAtomPose GetFixedPose() const { return GetInstancePose(); }
    // the skeleton, and true when the shape itself has to be drawn too.
    bool VisualizeShape(NxDebugRenderable& renderable);
    void VisualizeSkeleton(NxDebugRenderable& renderable);
    u32 GetVisualizationColor() const;
    // the part of a hit that no type does its own way. the material comes last.
    void SetHit(NxRaycastHit& hit) const;
    void SetHitMaterial(NxRaycastHit& hit, u32 hintFlags) const;
    // 829bd418: the destructor of the console, DeleteThis calls it first.
    void Dispose();

private:
    void OnLocalPoseSet();
    void UseLocalPoseInWorld();
};

// half the size of the box around a rotated box.
inline NxVec3 RotatedExtents(const NxMat33& rotation, const NxVec3& extents)
{
    const auto row = [&](int i) {
        return std::fabs(rotation.m[i][0] * extents.x) + std::fabs(rotation.m[i][1] * extents.y) + std::fabs(rotation.m[i][2] * extents.z);
    };
    return {row(0), row(1), row(2)};
}

inline NxMat33 MatrixFromColumns(const NxVec3& x, const NxVec3& y, const NxVec3& z)
{
    NxMat33 matrix;
    const NxVec3* columns[3] = {&x, &y, &z};
    for (int i = 0; i < 3; ++i)
    {
        matrix.m[0][i] = columns[i]->x;
        matrix.m[1][i] = columns[i]->y;
        matrix.m[2][i] = columns[i]->z;
    }
    return matrix;
}

// 829958c8
void VisualizeCCDSkeleton(const CCDSkeleton& skeleton, NxDebugRenderable& renderable, const NxMat34& pose);

// the functions that every type shares with the interface of the api layer.
template<class Interface>
class ShapeOf : public Interface, public ShapeSim
{
public:
    using ShapeSim::ShapeSim;

    void ReleaseShape() override { ShapeSim::ReleaseShape(); }
    NxShapeType GetType() const override { return Type; }                       // 829bd550
    Shape* GetShape() override { return this; }
    ShapeSim* GetSim() override { return this; }
    NpShape* GetNpShape() const override { return ApiBase; }                    // 82991ab8
    NxShape* const* GetNxShapes() const override { return &ApiShape; }         // 829bd520
    NxShape* GetNxShape() const override { return ApiShape; }                   // 82991ac0
    void SetMaterial(u16 material) override { ShapeSim::SetMaterial(material); }
    u16 GetMaterial() const override { return Material; }                       // 829bd578
    NxVec3 GetLocalPosition() const override { return Local.p; }                // 829bca30
    NxQuat GetLocalOrientation() const override { return Local.q; }             // 829bca50
    void SetLocalPosition(const NxVec3& position) override { ShapeSim::SetLocalPosition(position); }
    void SetLocalOrientation(const NxQuat& orientation) override { ShapeSim::SetLocalOrientation(orientation); }
    void SetLocalPose(const NxVec3& position, const NxQuat& orientation) override { ShapeSim::SetLocalPose(position, orientation); }
    void SetFlags(u32 flags) override { ShapeSim::SetFlags(flags); }
    u32 GetFlags() const override { return Flags; }                             // 829bd5c0
    void SetSkinWidth(NxReal skinWidth) override { ShapeSim::SetSkinWidth(skinWidth); }
    NxReal GetSkinWidth() const override { return SkinWidth; }                  // 829bd580
    void SetGroup(u16 group) override { ShapeSim::SetGroup(group); }
    u16 GetGroup() const override { return Group; }                             // 829bd588
    void SetGroupsMask(const NxGroupsMask& mask) override { ShapeSim::SetGroupsMask(mask); }
    NxGroupsMask GetGroupsMask() const override { return GroupsMask; }          // 829bd590
    void SetActorFlags(u32 flags) override { ShapeSim::SetActorFlags(flags); }
    void SetActorGroup(u16 group) override { ShapeSim::SetActorGroup(group); }
    void GetWorldBounds(NxBounds3& bounds) const override { QueryWorldBounds(bounds); }
    void SetCCDSkeleton(CCDSkeleton* skeleton) override { SetSkeleton(skeleton); }
    CCDSkeleton* GetCCDSkeleton() const override { return Skeleton; }           // 829bcb58
};
