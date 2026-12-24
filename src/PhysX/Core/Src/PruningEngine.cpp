#include "PruningEngine.h"

#include "Pruners.h"

namespace
{
const char PrunableFile[] = NX_SOURCE_FILE("odex\\SDKs\\Opcode\\src\\IcePrunable.cpp");
}

// 829aacc0
bool ShapePrunable::SetType(u32 type)
{
    if (type >= PRUNING_TYPE_COUNT)
    {
        NxReportError(NXE_INVALID_PARAMETER, PrunableFile, 0x97, nullptr, "Invalid pruning type");
        return false;
    }
    Type = static_cast<u8>(type);
    return true;
}

// 829aacf0
bool ShapePrunable::SetSection(u32 section)
{
    if (section >= PRUNING_SECTION_COUNT)
    {
        NxReportError(NXE_INVALID_PARAMETER, PrunableFile, 0xad, nullptr, "Invalid pruning section");
        return false;
    }
    Section = static_cast<u8>(section);
    return true;
}

void (*GPrunableBoxCallback)(ShapeSim* owner, NxBounds3& box) = nullptr;
void (*GPrunableSphereCallback)(ShapeSim* owner, NxSphere& sphere) = nullptr;

// 829aac68
const NxBounds3& ShapePrunable::RefreshBox()
{
    NxBounds3& box = OwnerPruner->Pool.GetBox(Handle);
    if (!(Flags & PRUNABLE_BOUNDS_VALID))
    {
        if (GPrunableBoxCallback)
            GPrunableBoxCallback(Owner, box);
        Flags |= PRUNABLE_BOUNDS_VALID;
    }
    return box;
}

// 829b4878
PruningEngine::~PruningEngine()
{
    for (Pruner* pruner : Pruners)
        delete pruner;
}

// 829b4ac8
void PruningEngine::Reserve(u32 staticCount, u32 dynamicCount, u32 dynamicType)
{
    if (staticCount && Pruners[PRUNING_STATIC])
        Pruners[PRUNING_STATIC]->Reserve(staticCount);
    if (dynamicCount && Pruners[dynamicType])
        Pruners[dynamicType]->Reserve(dynamicCount);
}

// 829b4be8
void PruningEngine::OnObjectsUpdated()
{
    for (Pruner* pruner : Pruners)
        if (pruner)
            pruner->OnObjectsUpdated();
}

// 829b48d8
Pruner* PruningEngine::CreatePruner(u32 type)
{
    switch (type)
    {
    case 0: return new ListPruner;
    case 1: return new OctreePruner;
    case 2: return new TreePruner;
    case 3: return new RefitTreePruner;
    default: return nullptr;
    }
}

// 829b5030
bool PruningEngine::Add(ShapePrunable& prunable)
{
    if (prunable.Handle != NO_PRUNER_HANDLE || prunable.Type >= PRUNING_TYPE_COUNT)
        return false;
    Pruner*& pruner = Pruners[prunable.Type];
    if (!pruner)
        pruner = CreatePruner(prunable.Type);
    if (!(WorldBox.min.x > WorldBox.max.x) && !(WorldBox.min.y > WorldBox.max.y) && !(WorldBox.min.z > WorldBox.max.z))
        pruner->WorldBox = WorldBox;
    pruner->AddObject(prunable);
    prunable.OwnerPruner = pruner;
    if (prunable.Handle == NO_PRUNER_HANDLE)
        return false;
    prunable.Flags &= ~PRUNABLE_BOUNDS_VALID;
    return pruner->UpdateObject(prunable);
}

// 829b4b30
bool PruningEngine::Remove(ShapePrunable& prunable)
{
    if (prunable.Handle == NO_PRUNER_HANDLE || prunable.Type >= PRUNING_TYPE_COUNT || !Pruners[prunable.Type])
        return false;
    return Pruners[prunable.Type]->RemoveObject(prunable);
}

// 829b4b88
void PruningEngine::Resize(u32 count, bool shrink)
{
    for (Pruner* pruner : Pruners)
        if (pruner)
            pruner->Resize(count, shrink);
}

// 829b4c50
bool PruningEngine::Cull(PruningTemps& temps, PrunedObjects& objects, const NxPlane* planes, u32 count, bool hidden, bool mark, u32 types)
{
    if (!planes)
        return false;
    objects.Truncate(0);
    const u32 flags = (hidden ? PRUNING_CULL_HIDDEN : 0) | (mark ? PRUNING_CULL_MARK : 0);
    for (u32 i = 0; i < PRUNING_TYPE_COUNT; ++i)
        if (Pruners[i] && types >> i & 1)
            Pruners[i]->Cull(temps, objects, planes, count, flags);
    return true;
}

// 829b4d38
bool PruningEngine::Raycast(PruningTemps& temps, PruningCallback callback, void* userData, const NxRay& ray, u32 types, NxReal maxDistance, u32 groups)
{
    if (!callback)
        return false;
    for (u32 i = 0; i < PRUNING_TYPE_COUNT; ++i)
        if (Pruners[i] && types >> i & 1)
            Pruners[i]->Raycast(temps, callback, userData, ray, maxDistance, groups);
    return true;
}

// 829b4df0
bool PruningEngine::OverlapSphere(PruningTemps& temps, const PruningQuery& query, const NxSphere& sphere, u32 types)
{
    for (u32 i = 0; i < PRUNING_TYPE_COUNT; ++i)
        if (Pruners[i] && types >> i & 1)
            Pruners[i]->OverlapSphere(temps, query, sphere);
    return true;
}

// 829b4e80
bool PruningEngine::OverlapBounds(PruningTemps& temps, const PruningQuery& query, const NxBounds3& bounds, u32 types)
{
    for (u32 i = 0; i < PRUNING_TYPE_COUNT; ++i)
        if (Pruners[i] && types >> i & 1)
            Pruners[i]->OverlapBounds(temps, query, bounds);
    return true;
}

// 829b4f10
bool PruningEngine::OverlapBox(PruningTemps& temps, const PruningQuery& query, const Opcode::OrientedBox& box, u32 types)
{
    for (u32 i = 0; i < PRUNING_TYPE_COUNT; ++i)
        if (Pruners[i] && types >> i & 1)
            Pruners[i]->OverlapBox(temps, query, box);
    return true;
}

// 829b4fa0
bool PruningEngine::OverlapCapsule(PruningTemps& temps, const PruningQuery& query, const Opcode::Capsule& capsule, u32 types)
{
    for (u32 i = 0; i < PRUNING_TYPE_COUNT; ++i)
        if (Pruners[i] && types >> i & 1)
            Pruners[i]->OverlapCapsule(temps, query, capsule);
    return true;
}

// 829aab80
bool ShapePrunable::SetFlag(u32 flag)
{
    if (Flags & flag)
        return true;
    if (flag & PRUNABLE_BOUNDS_VALID)
        return false;
    Flags |= flag;
    return true;
}

// 829aabc8
bool ShapePrunable::ClearFlag(u32 flag)
{
    if (!(Flags & flag))
        return true;
    if (flag & PRUNABLE_BOUNDS_VALID)
        return false;
    Flags &= ~flag;
    return true;
}

// 829aac10
bool ShapePrunable::ToggleFlag(u32 flag)
{
    if (flag & PRUNABLE_BOUNDS_VALID)
        return false;
    Flags ^= flag;
    return true;
}
