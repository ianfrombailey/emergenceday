#include "PxsContext.h"

// the members of 82a659f0 that are written so far. the broad phase is missing.
PxsContext::PxsContext(u32 index) : Index(index), Shapes(this, 0x100, 0x800), Atoms(this, 0x100, 0x800), ContactManagers(this, 0x100, 0x1000), Dynamics(this)
{
    for (u32 i = 0; i < 3; ++i)
        Tasks[i].Handle = PxdMakeHandle(Index, PXD_HANDLE_TASK, i);
    Profiler.SetZoneCount(4);
    Profiler.SetZone(PXS_ZONE_BROAD_PHASE, "PXS_PROFILE_ZONE_BP", -1);
    Profiler.SetZone(PXS_ZONE_CONTACTS, "PXS_PROFILE_ZONE_CM", -1);
    Profiler.SetZone(PXS_ZONE_DYNAMICS, "PXS_PROFILE_ZONE_DYNAMICS", -1);
    Profiler.SetZone(PXS_ZONE_ISLANDS, "PXS_PROFILE_ZONE_ISLANDGEN", PXS_ZONE_DYNAMICS);
}

// 82a63d30
PxdHandle PxsContext::GetHandle() const
{
    // the console adds the index a second time.
    return PxdMakeHandle(Index, PXD_HANDLE_CONTEXT, Index);
}

// 82a65318
PxsShape* PxsContext::CreateShape(const PxsShapeDesc& desc)
{
    PxsShape* shape = Shapes.Get();
    if (shape)
        shape->Initialize(desc);
    return shape;
}

// 82a65368
PxsAtom* PxsContext::CreateAtom(const PxsAtomDesc& desc)
{
    PxsAtom* atom = Atoms.Get();
    if (atom)
        atom->Initialize(desc);
    return atom;
}

// 82a647d0
PxsShape* PxsContext::FindShape(PxdHandle handle)
{
    return Shapes.Find(handle & 0xfffff);
}

// 82a64898
PxsAtom* PxsContext::FindAtom(PxdHandle handle)
{
    return Atoms.Find(handle & 0xfffff);
}

// 82a64a08
void PxsContext::ReleaseShape(PxsShape* shape)
{
    Shapes.Put(shape);
}

// 82a64a78
void PxsContext::ReleaseAtom(PxsAtom* atom)
{
    Atoms.Put(atom);
}

// 82a640b8
void PxsContext::ClearChanged()
{
    ChangedAtoms.Clear();
    ChangedShapes.Clear();
}

// 82a63ed0
void PxsContext::GetTouchCounts(u32* found, u32* lost) const
{
    if (found)
        *found = TouchFoundCount;
    if (lost)
        *lost = TouchLostCount;
}

void PxsAtom::MarkChanged()
{
    Context->GetChangedAtoms().Set(Index);
    Stamp = Context->GetStamp();
}

// 82a744e0
void PxsAtom::Initialize(const PxsAtomDesc& desc)
{
    Shape = Context->FindShape(desc.Shape);
    Body = desc.Body ? Context->GetDynamics().FindBody(desc.Body) : nullptr;
    UserData = desc.UserData;
    Stamp = Context->GetStamp();
    Pose = desc.Pose;
}

// 82a745b8
void PxsAtom::Release()
{
    Context->ReleaseAtom(this);
}

// 82a745c8
PxdHandle PxsAtom::GetHandle() const
{
    return PxdMakeHandle(Context->GetIndex(), PXD_HANDLE_ATOM, Index);
}

// 82a745f0
void PxsAtom::SetPose(const PxcTransform& pose)
{
    Pose = pose;
    MarkChanged();
}

// 82a74688
void PxsAtom::SetBody(PxsBody* body)
{
    Body = body;
    MarkChanged();
}
