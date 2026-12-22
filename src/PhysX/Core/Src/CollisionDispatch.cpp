#include "CollisionDispatch.h"

#include "Body.h"
#include "ContactCore.h"
#include "Scene.h"

#include <utility>

CollisionDispatch GCollisionDispatch;

namespace
{
constexpr int TRIGGER_TRIGGER_CALLBACK = 0x43;

void SortByType(ShapeSim*& a, ShapeSim*& b)
{
    if (a->Type > b->Type)
        std::swap(a, b);
}

// the shape of the pair's first body comes first.
void FillPart(ContactPart& part, ShapeSim* a, ShapeSim* b, ContactPair& pair)
{
    if (a->OwnerBody != pair.Shapes[0]->OwnerBody)
        std::swap(a, b);
    part.Pair = &pair;
    part.Shapes[0] = a;
    part.Shapes[1] = b;
    part.Contact = 0;
    part.Flags = 0;
    part.Overlap.State = 0;
}

OverlapCache* FindOverlapCache(ContactPair& pair, const ShapeSim* a, const ShapeSim* b)
{
    for (u32 i = pair.PartCapacity - pair.TriggerPartCount; i < pair.PartCapacity; ++i)
    {
        ContactPart& part = pair.Parts[i];
        if ((part.Shapes[0] == a && part.Shapes[1] == b) || (part.Shapes[0] == b && part.Shapes[1] == a))
            return &part.Overlap;
    }
    return nullptr;
}
}

// 82996ad0
void CollisionDispatch::AddParts(ShapeSim* a, ShapeSim* b, ContactPair& pair) const
{
    if (a->IsTrigger() || b->IsTrigger())
    {
        AddTriggerParts(a, b, pair);
        return;
    }
    if (a->Type == NX_SHAPE_WHEEL && b->Type == NX_SHAPE_WHEEL)
        return;
    SortByType(a, b);
    if (b->Type == NX_SHAPE_COMPOUND)
    {
        for (u32 i = 0; i < b->GetChildCount(); ++i)
            AddParts(a, b->GetChild(i), pair);
        return;
    }
    if (Contacts[a->Type][b->Type])
    {
        // the software makes the contacts, except for a mesh that is no height field and has no function of its own.
        if (a->Type == NX_SHAPE_MESH && b->Type != NX_SHAPE_MESH)
        {
            if (a->IsHeightField() || MeshContacts[b->Type])
                return;
        }
        else if (b->Type == NX_SHAPE_MESH && a->Type != NX_SHAPE_MESH)
        {
            if (b->IsHeightField() || MeshContacts[a->Type])
                return;
        }
        else
            return;
    }
    FillPart(pair.Parts[pair.PartCount++], a, b, pair);
    --pair.PendingParts;
}

// 82996940
void CollisionDispatch::AddTriggerParts(ShapeSim* a, ShapeSim* b, ContactPair& pair) const
{
    if (!a->IsTrigger() && !b->IsTrigger())
        return;
    if (a->Type == NX_SHAPE_WHEEL && b->Type == NX_SHAPE_WHEEL)
        return;
    SortByType(a, b);
    if (b->Type == NX_SHAPE_COMPOUND)
    {
        for (u32 i = 0; i < b->GetChildCount(); ++i)
            AddTriggerParts(a, b->GetChild(i), pair);
        return;
    }
    FillPart(pair.Parts[pair.PartCapacity - pair.TriggerPartCount - 1], a, b, pair);
    ++pair.TriggerPartCount;
}

// 82996f10
void CollisionDispatch::GenerateContacts(ShapeSim* a, ShapeSim* b, ContactPair& pair, ContactContext& context) const
{
    SortByType(a, b);
    if (!a->IsTrigger() && !b->IsTrigger())
    {
        ContactFunction function = Contacts[a->Type][b->Type];
        if (!function)
            return;
        if (a->Type == NX_SHAPE_MESH && b->Type != NX_SHAPE_MESH && !a->IsHeightField())
            function = MeshContacts[b->Type];
        else if (b->Type == NX_SHAPE_MESH && a->Type != NX_SHAPE_MESH && !b->IsHeightField())
            function = MeshContacts[a->Type];
        if (function)
            function(*a, *b, pair, context);
        return;
    }
    if (a->IsTrigger() && b->IsTrigger() && GNxSdkParameters[TRIGGER_TRIGGER_CALLBACK] == 0.0f)
        return;
    OverlapFunction overlaps = Overlaps[a->Type][b->Type];
    if (!overlaps || !overlaps(*a, *b, pair.Overlap, context))
        return;
    if (!a->IsTrigger())
        std::swap(a, b);
    if (b->Type != NX_SHAPE_COMPOUND)
    {
        context.Triggers.PushBack({a, b});
        return;
    }
    for (u32 i = 0; i < b->GetChildCount(); ++i)
    {
        ShapeSim* child = b->GetChild(i);
        OverlapCache unused;
        OverlapCache* cache = FindOverlapCache(pair, a, child);
        if (!context.OwnerScene->PassesFilter(*a, *child))
            continue;
        ShapeSim* first = a;
        ShapeSim* second = child;
        SortByType(first, second);
        overlaps = Overlaps[first->Type][second->Type];
        if (!overlaps || !overlaps(*first, *second, cache ? *cache : unused, context))
            continue;
        if (!first->IsTrigger())
            std::swap(first, second);
        context.Triggers.PushBack({first, second});
    }
}
