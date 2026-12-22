#include "PxdAtom.h"

static PxdAtom* GetAtom(PxdHandle atom) { return PxdGetContextOf(atom)->GetAtom(atom); }

// 829ab848
PxdHandle PxdAtomCreate(PxdHandle context, const PxdAtomDesc& desc)
{
    PxdAtom* atom = PxdGetContext(context)->CreateAtom(desc);
    return atom ? atom->GetHandle() : 0;
}

// 829ab8b8
void PxdAtomRelease(PxdHandle atom) { GetAtom(atom)->Release(); }

// 829ab908
void PxdAtomSetInt(PxdHandle atom, int parameter, u32 value)
{
    PxdAtom* object = GetAtom(atom);
    switch (parameter)
    {
    case PXD_ATOM_ENABLED:
        if (value)
            object->Enable();
        else
            object->Disable();
        break;
    case PXD_ATOM_SLEEPING:
        object->SetSleeping(value != 0);
        break;
    case PXD_ATOM_SOLVER_ITERATIONS:
        object->SetSolverIterations(value);
        break;
    case PXD_ATOM_CCD_MOTION:
        object->SetCCDMotion(value != 0);
        break;
    default:
        PxdReportError(1, "Invalid handle/type combination: %s\n", "PxdAtomSetInt");
    }
}

// 829aba28
void PxdAtomSetVector(PxdHandle atom, int parameter, const NxReal* values)
{
    PxdAtom* object = GetAtom(atom);
    switch (parameter)
    {
    case PXD_ATOM_MASS:
        object->SetMass(values[0], values + 1);
        break;
    case PXD_ATOM_VELOCITY:
        object->SetVelocity(values);
        break;
    case PXD_ATOM_ACCELERATION:
        object->SetAcceleration(values);
        break;
    case PXD_ATOM_DAMPING:
        object->SetDamping(values[0], values[1]);
        break;
    case PXD_ATOM_MAX_VELOCITY:
        object->SetMaxVelocity(values[0], values[1]);
        break;
    case PXD_ATOM_STATE:
        object->SetPose(values);
        object->SetVelocity(values + 7);
        break;
    }
}

// 829abd58
void PxdAtomSetPose(PxdHandle atom, const PxdAtomPose& pose)
{
    const NxReal values[7] = {pose.position.x,    pose.position.y,    pose.position.z,   pose.orientation.x,
                              pose.orientation.y, pose.orientation.z, pose.orientation.w};
    GetAtom(atom)->SetPose(values);
}
