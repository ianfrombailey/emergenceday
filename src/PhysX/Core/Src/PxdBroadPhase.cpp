#include "PxdBroadPhase.h"

PxdContextObject* GPxdContexts[PXD_MAX_CONTEXTS];

// 82a30b30
PxdContextObject* PxdGetContext(PxdHandle context)
{
    // the handle of a context has type 1.
    if ((context & 0x3f00000) != 0x100000)
        return nullptr;
    const u32 index = context & 0xfffff;
    return index < PXD_MAX_CONTEXTS ? GPxdContexts[index] : nullptr;
}

// 82a30b60
PxdContextObject* PxdGetContextOf(PxdHandle object) { return GPxdContexts[object >> 26]; }

// 829f4fc8
PxdHandle PxdBroadPhaseEntityCreate(PxdHandle context, const PxdBroadPhaseEntityDesc& desc)
{
    PxdBroadPhaseEntity* entity = PxdGetContext(context)->CreateEntity(desc);
    return entity ? entity->GetHandle() : 0;
}

// 829f5038
void PxdBroadPhaseEntityRelease(PxdHandle entity) { PxdGetContextOf(entity)->GetEntity(entity)->Release(); }

// 829f5088
void PxdBroadPhaseEntitySetVec3(PxdHandle entity, int parameter, const NxVec3& value)
{
    PxdBroadPhaseEntity* object = PxdGetContextOf(entity)->GetEntity(entity);
    if (parameter == PXD_ENTITY_CENTER)
        object->SetCenter(value);
    else if (parameter == PXD_ENTITY_EXTENTS)
        object->SetExtents(value);
}

// 829f5110
PxdHandle PxdBroadPhaseUpdate(PxdHandle context) { return PxdGetContext(context)->UpdateBroadPhase(); }

// 829f5140
u32 PxdBroadPhaseGetOverlapCount(PxdHandle context, int list)
{
    PxdOverlapSource* source = PxdGetContext(context)->GetOverlapSource();
    if (!source)
    {
        PxdReportError(5, "Invalid Context set: %s\n", "PxdBroadPhaseGetOverlapCount");
        return 0;
    }
    if (list == PXD_NEW_OVERLAP_COUNT)
        return source->GetNewOverlapCount();
    return list == PXD_LOST_OVERLAP_COUNT ? source->GetLostOverlapCount() : 0;
}

// 829f51f8
void* PxdBroadPhaseGetOverlaps(PxdHandle context, int list, PxdOverlap* overlaps)
{
    PxdOverlapSource* source = PxdGetContext(context)->GetOverlapSource();
    if (!source)
    {
        PxdReportError(5, "Invalid Context set: %s\n", "PxdBroadPhaseGetOverlaps");
        return nullptr;
    }
    if (list == PXD_NEW_OVERLAPS)
        return source->GetNewOverlaps(overlaps);
    return list == PXD_LOST_OVERLAPS ? source->GetLostOverlaps(overlaps) : nullptr;
}
