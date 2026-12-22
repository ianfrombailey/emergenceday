#include "TriggerPairs.h"

#include "Body.h"
#include "ShapeSim.h"

#include <utility>

namespace
{
constexpr u32 NONE = 0xffffffff;

// chains the pairs by a hash of their shapes.
class PairIndex
{
public:
    PairIndex(const TriggerPair* pairs, u32 count) : Pairs(pairs)
    {
        while (Mask + 1 < count)
            Mask = Mask * 2 + 1;
        Heads.Reserve(Mask + 1);
        for (u32 i = 0; i <= Mask; ++i)
            Heads.PushBack(NONE);
        Next.Reserve(count);
        for (u32 i = 0; i < count; ++i)
        {
            u32& head = Heads[Hash(pairs[i])];
            Next.PushBack(head);
            head = i;
        }
    }

    u32 Find(const TriggerPair& pair) const
    {
        u32 index = Heads[Hash(pair)];
        while (index != NONE && (Pairs[index].Trigger != pair.Trigger || Pairs[index].Other != pair.Other))
            index = Next[index];
        return index;
    }

private:
    u32 Hash(const TriggerPair& pair) const { return (pair.Trigger->BroadPhaseGroup * 31 + pair.Other->BroadPhaseGroup) & Mask; }

    const TriggerPair* Pairs;
    u32 Mask = 0;
    CoreArray<u32> Heads, Next;
};

bool IsAwake(const ShapeSim& shape) { return shape.OwnerBody && shape.OwnerBody->Active; }
}

// 829b37f0
void TriggerPairs::Add(const TriggerPair* pairs, u32 count)
{
    for (u32 i = 0; i < count; ++i)
        Current->PushBack(pairs[i]);
}

// 82996e30
void TriggerPairs::RemoveShape(const ShapeSim* shape)
{
    for (u32 i = 0; i < Previous->Size();)
    {
        const TriggerPair& pair = (*Previous)[i];
        if (pair.Trigger == shape || pair.Other == shape)
            Previous->ReplaceWithLast(i);
        else
            ++i;
    }
}

// 829974b8: the console finds the pairs with a hash table on the stack.
void TriggerPairs::Update(CoreArray<TriggerEvent>& events)
{
    const u32 oldCount = Previous->Size();
    const u32 newCount = Current->Size();
    CoreArray<u8> stayed;
    stayed.Reserve(oldCount);
    for (u32 i = 0; i < oldCount; ++i)
        stayed.PushBack(0);
    PairIndex index(Previous->begin(), oldCount);
    for (u32 i = 0; i < newCount; ++i)
    {
        const TriggerPair pair = (*Current)[i];
        const u32 found = index.Find(pair);
        if (found == NONE)
        {
            if (pair.Trigger->HasFlags(NX_TRIGGER_ON_ENTER))
                events.PushBack({pair.Trigger, pair.Other, NX_TRIGGER_ON_ENTER});
            continue;
        }
        stayed[found] = 1;
        if (pair.Trigger->HasFlags(NX_TRIGGER_ON_STAY))
            events.PushBack({pair.Trigger, pair.Other, NX_TRIGGER_ON_STAY});
    }
    for (u32 i = 0; i < oldCount; ++i)
    {
        if (stayed[i])
            continue;
        TriggerPair pair = (*Previous)[i];
        if (!pair.Trigger->IsTrigger())
            std::swap(pair.Trigger, pair.Other);
        // two shapes at rest are not tested, so they still touch.
        u32 status = NX_TRIGGER_ON_LEAVE;
        if (!IsAwake(*pair.Trigger) && !IsAwake(*pair.Other))
        {
            Current->PushBack(pair);
            status = NX_TRIGGER_ON_STAY;
        }
        if (pair.Trigger->HasFlags(status))
            events.PushBack({pair.Trigger, pair.Other, status});
    }
    std::swap(Previous, Current);
    Current->Truncate(0);
}
