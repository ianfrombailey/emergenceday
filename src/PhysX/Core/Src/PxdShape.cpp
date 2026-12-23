#include "PxdShape.h"

namespace
{
constexpr u32 HANDLE_SHAPE = 2;
constexpr u32 HANDLE_SHAPE_INSTANCE = 4;

u32 GetKind(PxdHandle handle) { return (handle >> 20) & 0x3f; }
}

// 82a40df0
PxdHandle PxdShapeCreate(PxdHandle context, const PxdShapeDesc& desc)
{
    switch (desc.type)
    {
    case 1: case 2: case 3: case 5: case 6: case 7: case 8:
    {
        PxdShape* shape = PxdGetContext(context)->CreateShape(desc);
        return shape ? shape->GetHandle() : 0;
    }
    case PXD_SHAPE_INSTANCE:
    {
        PxdShapeInstance* instance = PxdGetContext(context)->CreateShapeInstance(desc);
        return instance ? instance->GetHandle() : 0;
    }
    default:
        PxdReportError(4, "Unimplemented Function: %s: %s\n", "PxdShapeCreate", "Shape type not Implemented");
        return 0;
    }
}

// 82a40f18
void PxdShapeRelease(PxdHandle shape)
{
    if (GetKind(shape) == HANDLE_SHAPE)
        PxdGetContextOf(shape)->GetShape(shape)->Release();
    else if (GetKind(shape) == HANDLE_SHAPE_INSTANCE)
        PxdGetContextOf(shape)->GetShapeInstance(shape)->Release();
}

// 82a40fa8
void PxdShapeSetFloat(PxdHandle shape, int parameter, NxReal value)
{
    if (GetKind(shape) == HANDLE_SHAPE)
    {
        PxdShape* object = PxdGetContextOf(shape)->GetShape(shape);
        switch (parameter)
        {
        case PXD_SHAPE_RADIUS: object->SetRadius(value); return;
        case PXD_SHAPE_HALF_HEIGHT: object->SetHalfHeight(value); return;
        case PXD_SHAPE_FLOAT_10: object->SetFloat10(value); return;
        case PXD_SHAPE_FLOAT_11: object->SetFloat11(value); return;
        case PXD_SHAPE_FLOAT_12: object->SetFloat12(value); return;
        case PXD_SHAPE_FLOAT_13: object->SetFloat13(value); return;
        case PXD_SHAPE_FLOAT_14: object->SetFloat14(value); return;
        }
    }
    PxdReportError(1, "Invalid handle/type combination: %s\n", "PxdShapeSetFloat");
}

// 82a412f0
void PxdShapeSetVec(PxdHandle shape, int parameter, const NxVec3& value)
{
    if (GetKind(shape) == HANDLE_SHAPE && parameter == PXD_SHAPE_EXTENTS)
        PxdGetContextOf(shape)->GetShape(shape)->SetExtents(value);
    else
        PxdReportError(1, "Invalid handle/type combination: %s\n", "PxdShapeSetVec");
}

// 82a41288
void PxdShapeSetPose(PxdHandle instance, const PxdAtomPose& pose)
{
    PxdGetContextOf(instance)->GetShapeInstance(instance)->SetPose(pose);
}
