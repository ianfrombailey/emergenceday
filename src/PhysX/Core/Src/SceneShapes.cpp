// the shapes, bodies and effectors of the scene, and what the game sets for pairs of shapes and groups.
#include "Body.h"
#include "CompoundShapeSim.h"
#include "ContactCore.h"
#include "ConvexShapeSim.h"
#include "HeightFieldShapeSim.h"
#include "MeshShapeSim.h"
#include "ClothManager.h"
#include "Scene.h"
#include "SimpleShapes.h"
#include "ShapeSim.h"
#include "SpringAndDamperEffector.h"
#include "WheelShapeSim.h"

namespace
{
const char SceneFile[] = NX_SOURCE_FILE("SDKs\\Core\\Common\\src\\Scene.cpp");
constexpr u32 PAIR_FLAG_COMPOUND = 0x80000000;

class ScopedLock
{
public:
    explicit ScopedLock(NpSceneLock& lock) : Held(lock) { Held.Lock(); }
    ~ScopedLock() { Held.Unlock(); }
    ScopedLock(const ScopedLock&) = delete;
    ScopedLock& operator=(const ScopedLock&) = delete;

private:
    NpSceneLock& Held;
};

u16 GetPairId(const ShapeSim* shape) { return static_cast<u16>(shape->BroadPhaseGroup); }
}

// 8298dd48
ShapeSim* Scene::CreateShape(const ShapeCoreDesc& desc)
{
    const ScopedLock lock(ShapeLock);
    ShapeSim* shape = nullptr;
    switch (desc.type)
    {
    case NX_SHAPE_PLANE: shape = new PlaneShapeSim(static_cast<const PlaneCoreDesc&>(desc), this, ShapeIds.Take()); break;
    case NX_SHAPE_SPHERE: shape = new SphereShapeSim(static_cast<const SphereCoreDesc&>(desc), this, ShapeIds.Take()); break;
    case NX_SHAPE_BOX: shape = new BoxShapeSim(static_cast<const BoxCoreDesc&>(desc), this, ShapeIds.Take()); break;
    case NX_SHAPE_CAPSULE: shape = new CapsuleShapeSim(static_cast<const CapsuleCoreDesc&>(desc), this, ShapeIds.Take()); break;
    case NX_SHAPE_WHEEL: shape = new WheelShapeSim(static_cast<const WheelCoreDesc&>(desc), this, ShapeIds.Take()); break;
    case NX_SHAPE_CONVEX: shape = new ConvexShapeSim(static_cast<const ConvexCoreDesc&>(desc), this, ShapeIds.Take()); break;
    case NX_SHAPE_MESH: shape = new MeshShapeSim(static_cast<const TriangleMeshCoreDesc&>(desc), this, ShapeIds.Take()); break;
    case NX_SHAPE_HEIGHTFIELD: shape = new HeightFieldShapeSim(static_cast<const HeightFieldCoreDesc&>(desc), this, ShapeIds.Take()); break;
    case NX_SHAPE_COMPOUND:
        shape = new CompoundShapeSim(desc, static_cast<const CompoundCoreDesc&>(desc).capacity, this, ShapeIds.Take());
        break;
    default: return nullptr;
    }

    Body* body = static_cast<Body*>(desc.body);
    if (desc.compound)
    {
        CompoundShapeSim* compound = static_cast<CompoundShapeSim*>(desc.compound);
        if (body)
            compound->UpdateBodyBounds();
        compound->AddChild(shape);
        AddShape(shape, body != nullptr);
    }
    else
    {
        if (body)
        {
            NxSphere sphere;
            shape->GetWorldSphere(sphere);
            body->SetBoundingSphere(&sphere);
            body->SetRootShape(shape);
        }
        AddActorShape(shape, body != nullptr);
    }
    if (shape->IsInLowLevel())
        return shape;
    shape->ReleaseShape();
    return nullptr;
}

// 8298c650
void Scene::ReserveShapes(u32 count)
{
    const ScopedLock lock(ShapeLock);
    if (ReservedShapes < count)
        ReservedShapes = (count + 0x100) & ~0xffu;
    // 829b2280
    if (count > Contacts->MaxPairs)
        Contacts->MaxPairs = count;
    Pruning.Resize(ReservedShapes, false);
}

// 8298d480
void Scene::AddActorShape(ShapeSim* shape, bool hasBody)
{
    const ScopedLock lock(ShapeLock);
    Broad.CreateEntity(shape);
    ReserveShapes(GetShapeCount() + 1);
    (hasBody ? DynamicShapeStatistic : StaticShapeStatistic).Increase();
    ++(hasBody ? DynamicShapeCount : StaticShapeCount);

    const bool isCompound = shape->Type == NX_SHAPE_COMPOUND;
    if (isCompound)
    {
        const u32 count = shape->GetChildCount();
        for (u32 i = 0; i < count; ++i)
            AddShape(shape->GetChild(i), hasBody);
    }
    else
        ++ShapeCount;
    shape->Prunable.SetType(hasBody ? DynamicPruningType : u8(PRUNING_STATIC));
    shape->Prunable.SetSection(isCompound ? PRUNING_COMPOUND : PRUNING_SINGLE_SHAPE);
    if (!shape->HasFlags(NX_SF_DISABLE_SCENE_QUERIES))
        Pruning.Add(shape->Prunable);
}

// 8298cb80
void Scene::AddShape(ShapeSim* shape, bool hasBody)
{
    const ScopedLock lock(ShapeLock);
    ++ShapeCount;
    shape->Prunable.SetType(hasBody ? DynamicPruningType : u8(PRUNING_STATIC));
    shape->Prunable.SetSection(PRUNING_COMPOUND_CHILD);
    if (!shape->HasFlags(NX_SF_DISABLE_SCENE_QUERIES))
        Pruning.Add(shape->Prunable);
    ReserveShapes(GetShapeCount());
}

// 8298d700
void Scene::RemoveShape(ShapeSim* shape)
{
    const ScopedLock lock(ShapeLock);
    shape->LeaveScene();
    --(shape->OwnerBody ? DynamicShapeStatistic : StaticShapeStatistic).Current;
    --(shape->OwnerBody ? DynamicShapeCount : StaticShapeCount);
    if (!shape->HasFlags(NX_SF_DISABLE_SCENE_QUERIES))
        Pruning.Remove(shape->Prunable);
    if (shape->Type != NX_SHAPE_COMPOUND)
    {
        --ShapeCount;
        return;
    }
    const u32 count = shape->GetChildCount();
    for (u32 i = 0; i < count; ++i)
        RemoveCompoundChild(shape->GetChild(i));
}

// 8298cc68
void Scene::RemoveCompoundChild(ShapeSim* shape)
{
    const ScopedLock lock(ShapeLock);
    --ShapeCount;
    if (!shape->HasFlags(NX_SF_DISABLE_SCENE_QUERIES))
        Pruning.Remove(shape->Prunable);
}

// 8298f430
void Scene::OnShapeDeleted(ShapeSim* shape)
{
    Contacts->RemoveTriggerShape(shape);
    ShapeIds.Return(shape->BroadPhaseGroup);
    RemoveShapePairFlags(shape);
    for (WheelShapeSim* wheel : Wheels)
        wheel->ForgetContactShape(shape);
}

// 8298e3b8
Body* Scene::CreateBody(const BodyCoreDesc& desc, BodyShape* shape)
{
    Body* body = new Body(this, desc, shape);
    ReserveShapes(Framework.Actors.Size());
    if (body->LowLevelBody)
        return body;
    body->Destroy();
    return nullptr;
}

// 8298cab0
ClothCore* Scene::CreateCloth(const NxClothDesc& desc)
{
    if (!Cloths)
        Cloths = new ClothManager(this);
    return Cloths->CreateCloth(desc);
}

// 8298dbc0
void Scene::ReleaseCloth(ClothCore* cloth)
{
    if (!Cloths)
        return;
    Cloths->ReleaseCloth(cloth);
    if (!Cloths->IsEmpty())
        return;
    delete Cloths;
    Cloths = nullptr;
}

// 8298ce10
SpringAndDamperEffector* Scene::CreateEffector()
{
    SpringAndDamperEffector* effector = new SpringAndDamperEffector(this);
    effector->Next = Effectors;
    Effectors = effector;
    ++EffectorCount;
    return effector;
}

// 8298c8a0
void Scene::RemoveEffector(Effector* effector)
{
    --EffectorCount;
    for (Effector** link = &Effectors; *link; link = &(*link)->Next)
    {
        if (*link != effector)
            continue;
        *link = effector->Next;
        effector->Next = nullptr;
        return;
    }
    NxReportError(NXE_INVALID_OPERATION, SceneFile, 0x505, nullptr, "Scene::removeEffector: effector is not in the scene.");
}

// 8298d158
void Scene::ReplaceShapePairFlags(ShapeSim* a, ShapeSim* b, u32 flags)
{
    if (ShapePairFlags.Find(GetPairId(a), GetPairId(b)))
        ShapePairFlags.Remove(GetPairId(a), GetPairId(b), nullptr);
    ShapePairFlags.Set(GetPairId(a), GetPairId(b), flags, true);
}

// 8298d1d8
void Scene::SetShapePairFlags(ShapeSim* a, ShapeSim* b, u32 flags)
{
    if (flags)
        ReplaceShapePairFlags(a, b, flags);
    else if (ShapePairFlags.Find(GetPairId(a), GetPairId(b)))
        ShapePairFlags.Remove(GetPairId(a), GetPairId(b), nullptr);
    a->RefilterPairs(b, false);
}

// 8298c730: only the flag that ignores the pair is shown to the game when it is set.
u32 Scene::GetShapePairFlags(const ShapeSim* a, const ShapeSim* b) const
{
    const PairFlagsEntry* entry = ShapePairFlags.Find(GetPairId(a), GetPairId(b));
    if (!entry)
        return 0;
    return entry->Flags & 1 ? 1 : entry->Flags;
}

// 8298c790
void Scene::RemoveShapePairFlags(const ShapeSim* shape)
{
    const u16 id = GetPairId(shape);
    // a removed entry gives its place to the last one, so the place is looked at again.
    for (u32 i = 0; i < ShapePairFlags.Count;)
    {
        const PairFlagsEntry entry = ShapePairFlags.Entries[i];
        if (entry.Low == id || entry.High == id)
            ShapePairFlags.Remove(entry.Low, entry.High, nullptr);
        else
            ++i;
    }
}

// 8298d258: flags without the ignore bit keep what the caller had in the array, as on the console.
u32 Scene::GetShapePairFlagArray(ShapePairFlag* pairs, u32 capacity) const
{
    CoreArray<ShapeSim*> shapesById;
    const auto remember = [&](ShapeSim* shape)
    {
        while (shapesById.Size() <= shape->BroadPhaseGroup)
            shapesById.PushBack(nullptr);
        shapesById[shape->BroadPhaseGroup] = shape;
    };
    for (u32 k = 0; k < Framework.Actors.Size(); ++k)
    {
        PxActor* actor = Framework.Actors[k];
        ShapeSim* shape = nullptr;
        if (actor->Type == PX_ACTOR_BODY)
            shape = static_cast<ShapeSim*>(static_cast<Body*>(actor)->RootShape);
        else if (actor->Type == PX_ACTOR_SHAPE)
            shape = static_cast<ShapeActor*>(actor)->OwnShape;
        if (!shape)
            continue;
        if (shape->Type == NX_SHAPE_COMPOUND)
            for (u32 i = 0; i < shape->GetChildCount(); ++i)
                remember(shape->GetChild(i));
        remember(shape);
    }

    u32 count = 0;
    for (u32 i = 0; i < ShapePairFlags.Count && count < capacity; ++i)
    {
        const PairFlagsEntry& entry = ShapePairFlags.Entries[i];
        ShapePairFlag& pair = pairs[count++];
        if (entry.Flags & 1)
            pair.Flags = 1;
        pair.Shapes[0] = shapesById[entry.Low];
        pair.Shapes[1] = shapesById[entry.High];
        if (pair.Shapes[0]->Type == NX_SHAPE_COMPOUND || pair.Shapes[1]->Type == NX_SHAPE_COMPOUND)
            pair.Flags |= PAIR_FLAG_COMPOUND;
    }
    return count;
}

// 8298cf50
void Scene::SetActorGroupPairFlags(u16 group0, u16 group1, u32 flags)
{
    ActorGroupPairFlags.Set(group0, group1, flags, true);
    SceneFlags |= SCENE_FILTERS_CHANGED;
}

// 8298cec8
bool Scene::GetGroupCollisionFlag(u16 group0, u16 group1) const
{
    return group0 == 0xffff || group1 == 0xffff || (GroupMasks[group0] & (1u << group1));
}

// 8298cfd8
void Scene::SetFilterOps(u32 op0, u32 op1, u32 op2)
{
    FilterOps[0] = op0;
    FilterOps[1] = op1;
    FilterOps[2] = op2;
    SceneFlags |= SCENE_FILTERS_CHANGED;
}

// 8298cff8
void Scene::SetFilterBool(bool value)
{
    FilterBool = value;
    SceneFlags |= SCENE_FILTERS_CHANGED;
}

// 8298d010
void Scene::SetFilterConstant0(const NxGroupsMask& constant)
{
    FilterConstants[0] = constant;
    SceneFlags |= SCENE_FILTERS_CHANGED;
}

// 8298d048
void Scene::SetFilterConstant1(const NxGroupsMask& constant)
{
    FilterConstants[1] = constant;
    SceneFlags |= SCENE_FILTERS_CHANGED;
}

// 8298dca0
u32 Scene::GetMaterialArray(NxMaterial** materials, u32 capacity, u32& cursor) const
{
    u32 count = 0;
    for (; count < capacity && cursor < Materials.Size(); ++cursor)
        if (!(Materials[cursor]->Material.flags & MATERIAL_DELETED))
            materials[count++] = Materials[cursor]->ApiMaterial;
    return count;
}

// 8298e498
void Scene::SetGroupCollisionFlag(u16 group0, u16 group1, bool enable)
{
    const auto set = [&](u32 group, u32 other)
    {
        const u32 bit = 1u << (other & 31);
        GroupMasks[group] = enable ? GroupMasks[group] | bit : GroupMasks[group] & ~bit;
    };
    set(group0, group1);
    set(group1, group0);
    SceneFlags |= SCENE_FILTERS_CHANGED;
}

// 829b8cb0
void Scene::GetStatistics(NxSceneStats& stats) const
{
    const auto read = [](const SceneStatistic& statistic) { return NxSceneStatistic{statistic.Current, statistic.Maximum}; };
    stats.contacts = read(StepStatistics[0]);
    stats.pairs = {PairCount, MaxPairCount};
    stats.awakeActors = read(StepStatistics[1]);
    stats.solverStatistics[0] = read(StepStatistics[2]);
    stats.solverStatistics[1] = read(StepStatistics[3]);
    stats.staticShapes = read(StaticShapeStatistic);
    stats.dynamicShapes = read(DynamicShapeStatistic);
}

// 8298dc38: null for a deleted one.
MaterialRecord* Scene::GetMaterialRecord(u16 index) const
{
    MaterialRecord* record = Materials[index < Materials.Size() ? index : 0];
    return record->Material.flags & MATERIAL_DELETED ? nullptr : record;
}

// 8298cdb0
void Scene::ReleaseMaterial(MaterialRecord* material)
{
    if (!material->Index)
        return;
    material->Material.flags |= MATERIAL_DELETED;
    material->NextFree = FirstFreeMaterial;
    FirstFreeMaterial = material->Index;
}

// 8298d0a0
u32 Scene::GetIslandSize(Body* body)
{
    if (!Framework.IsInIsland(body))
        Framework.BuildIsland(body);
    return Framework.IsInIsland(body) ? Framework.GetIslandSize(body->IslandIndex) : 1;
}
