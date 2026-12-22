#include "PruningEngine.h"

namespace
{
const char PrunableFile[] = NX_SOURCE_FILE("odex\\SDKs\\Opcode\\src\\IcePrunable.cpp");
}

// the four pruners, not written yet.
Pruner* CreatePruner0() { NOT_DECOMPILED(0x82a34d58); return nullptr; }
Pruner* CreatePruner1() { NOT_DECOMPILED(0x82a32af8); return nullptr; }
Pruner* CreatePruner2() { NOT_DECOMPILED(0x82a31d50); return nullptr; }
Pruner* CreatePruner3() { NOT_DECOMPILED(0x82a317a8); return nullptr; }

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

// 829b48d8
Pruner* PruningEngine::CreatePruner(u32 type)
{
    switch (type)
    {
    case 0: return CreatePruner0();
    case 1: return CreatePruner1();
    case 2: return CreatePruner2();
    case 3: return CreatePruner3();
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
