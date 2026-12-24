#include "PxsContext.h"

// 82a652a8, without the contact cache.
// 82a652a8
PxsThreadContext::PxsThreadContext() : ScratchPose(), Poses(0x400)
{
}

// 82a8a8d0
PxsWorkUnit::PxsWorkUnit(PxsContactManager* manager) : Manager(manager), BounceThreshold(manager->GetContext()->GetBounceThreshold())
{
}

// 82a8a8b8 and the part both units add to it.
void PxsWorkUnit::Initialize()
{
    Manager->GetAtoms(AtomA, AtomB);
    Swapped = (Manager->GetFlags() & PXS_CM_SWAPPED) != 0;
}

PxsBody* PxsWorkUnit::GetBodyA() const
{
    return AtomA ? AtomA->GetBody() : nullptr;
}

PxsBody* PxsWorkUnit::GetBodyB() const
{
    return AtomB ? AtomB->GetBody() : nullptr;
}

static void ComputePose(const PxsAtom& atom, PxcCachedPose& pose)
{
    const PxsBody* body = atom.GetBody();
    pose.World = body ? PxcCompose(body->GetPose(), atom.GetPose()) : atom.GetPose();
    pose.WorldMatrix = PxcMat34::From(pose.World);
    pose.Body = body ? PxcMat34::From(body->GetPose()) : PxcMat34::Identity();
}

static const PxcCachedPose& CachePose(PxsThreadContext& thread, u32 line, const PxsAtom& atom)
{
    PxcCacheLine& entry = thread.Poses[line];
    if (entry.Key != &atom)
    {
        ComputePose(atom, entry.Pose);
        entry.Key = &atom;
    }
    return entry.Pose;
}

void PxsThreadContext::GetPairPoses(const PxsAtom& atomA, const PxsAtom& atomB, const PxcCachedPose*& poseA, const PxcCachedPose*& poseB)
{
    const u32 lineA = Poses.GetLine(atomA.GetIndex());
    const u32 lineB = Poses.GetLine(atomB.GetIndex());
    poseA = &CachePose(*this, lineA, atomA);
    if (lineA == lineB)
    {
        ComputePose(atomB, ScratchPose);
        poseB = &ScratchPose;
    }
    else
        poseB = &CachePose(*this, lineB, atomB);
}

// the first half of 82a815e0 and 82a84d88.
bool PxsWorkUnit::RunTest(PxcContactMethod method, PxsThreadContext& thread, PxcPairCache* pairCache, const PxcCachedPose*& poseA, const PxcCachedPose*& poseB)
{
    const PxcContactParams params = {&thread.Cache, pairCache};
    thread.GetPairPoses(*AtomA, *AtomB, poseA, poseB);
    const PxcGeometry geometryA = AtomA->GetShape()->GetGeometry();
    const PxcGeometry geometryB = AtomB->GetShape()->GetGeometry();
    if (Swapped)
        return method(geometryB, geometryA, poseB->World, poseA->World, *this, params);
    return method(geometryA, geometryB, poseA->World, poseB->World, *this, params);
}
