#include "ContactPair.h"

#include "Body.h"
#include "ContactCore.h"
#include "PxdContact.h"
#include "Scene.h"

#include <algorithm>
#include <new>

namespace
{
constexpr NxReal TOUCH_WAKE_COUNTER = 0.4f;
constexpr u32 MAX_CONTACTS_PER_PART = 0x28;
constexpr NxReal CONTACT_SEPARATION_SHARE = 0.2f;

constexpr int VISUALIZE_CONTACT_POINT = 33;
constexpr int VISUALIZE_CONTACT_NORMAL = 34;
constexpr int VISUALIZE_CONTACT_ERROR = 35;
constexpr int VISUALIZE_CONTACT_FORCE = 36;

constexpr u32 NX_NOTIFY_FORCES = 0x80;
constexpr u32 NX_NOTIFY_CONTACT_MODIFICATION = 0x10000;
constexpr u32 NOTIFY_BITS = 0x1fffe & 0xffff00ff;
constexpr u32 SCENE_KEEPS_CONTACT_POINTS = 0x10;
constexpr u32 NX_SF_POINT_CONTACT_FORCE = 0x80;
constexpr u32 NX_SF_DISABLE_RESPONSE = 0x1000;
constexpr u32 NX_AF_DISABLE_RESPONSE = 0x2;
constexpr u32 NX_AF_CONTACT_MODIFICATION = 0x10;

constexpr u32 PAIRS_PER_BLOCK = 128;
constexpr u32 PARTS_PER_SLAB = 32;

template<class T>
void SetFlag(u32& flags, T flag, bool on) { flags = on ? flags | flag : flags & ~u32(flag); }

bool HasNoResponse(const ShapeSim& shape) { return shape.HasFlags(NX_SF_DISABLE_RESPONSE) || (shape.ActorFlags & NX_AF_DISABLE_RESPONSE); }
bool IsKinematic(const ShapeSim& shape) { return shape.OwnerBody && !shape.OwnerBody->CanMove(); }
bool UsesPenetrationMap(const ShapeSim& shape) { return shape.Type == NX_SHAPE_MESH && shape.OwnerBody && shape.HasPenetrationMap(); }

// a side that sleeps keeps the contact asleep. a kinematic body only counts as awake through its interactions.
bool IsSideAwake(const ShapeSim& shape, const PxActor& actor)
{
    if (!shape.OwnerBody || shape.IsTrigger() || actor.Active)
        return true;
    return !shape.OwnerBody->CanMove() && shape.OwnerBody->ActiveInteractionCount != 0;
}

bool WasPutToSleep(const Body& body)
{
    const Scene& scene = *body.OwnerSimulation;
    return body.SleepStamp != -1 && scene.StepCount >= ((scene.StepStamp - body.SleepStamp - 1) & 0x7fffffff);
}

// parts for pairs with the same number of them. the slabs stay until the pool goes.
template<u32 Count>
class PartPool
{
public:
    // 829c3ae8, 829c3e18, 829c4148
    ~PartPool()
    {
        for (Slot* slab : Slabs)
            GNxAllocator->free(slab);
    }

    ContactPart* Take()
    {
        if (!Free)
        {
            Slot* slab = static_cast<Slot*>(GNxAllocator->malloc(PARTS_PER_SLAB * sizeof(Slot), 0));
            Slabs.PushBack(slab);
            for (u32 i = PARTS_PER_SLAB; i-- > 0;)
            {
                slab[i].Next = Free;
                Free = &slab[i];
            }
        }
        Slot* slot = Free;
        Free = slot->Next;
        return ::new (slot) ContactPart[Count];
    }

    void Return(ContactPart* parts)
    {
        if (!parts)
            return;
        Slot* slot = reinterpret_cast<Slot*>(parts);
        slot->Next = Free;
        Free = slot;
    }

private:
    union Slot
    {
        Slot* Next;
        alignas(ContactPart) u8 Parts[sizeof(ContactPart) * Count];
    };

    CoreArray<Slot*> Slabs;                             // 00: sorted by address on the console
    Slot* Free = nullptr;                               // 14
};
}

struct ContactPairBlock : CoreObject
{
    union Slot
    {
        int NextFree;
        alignas(ContactPair) u8 Pair[sizeof(ContactPair)];
    };

    ContactPair* Create(ShapeSim* a, ShapeSim* b);
    void Delete(ContactPair* pair);

    int FirstFree = -1;                                 // 00
    u32 UsedSlots = 0;                                  // 04
    u32 Count = 0;                                      // 08
    ContactPairPool* Pool = nullptr;                    // 0c
    Slot Slots[PAIRS_PER_BLOCK];                        // 10
};

class ContactPairPool : public CoreObject
{
public:
    ~ContactPairPool()
    {
        for (ContactPairBlock* block : Blocks)
            delete block;
    }

    ContactPart* TakeParts(u32 count);
    void ReturnParts(ContactPart* parts, u32 count);

    CoreArray<ContactPairBlock*> Blocks;                // 00
    u32 Current = 0;                                    // 10: the first block that can have a free place
    PartPool<1> SingleParts;                            // 14
    PartPool<2> DoubleParts;                            // 2c
    PartPool<4> QuadParts;                              // 44
};

// 829c4788
ContactPart* ContactPairPool::TakeParts(u32 count)
{
    if (count == 1)
        return SingleParts.Take();
    if (count == 2)
        return DoubleParts.Take();
    if (count <= 4)
        return QuadParts.Take();
    return new (GNxAllocator->malloc(count * sizeof(ContactPart), 0)) ContactPart[count];
}

void ContactPairPool::ReturnParts(ContactPart* parts, u32 count)
{
    if (count == 1)
        SingleParts.Return(parts);
    else if (count == 2)
        DoubleParts.Return(parts);
    else if (count <= 4)
        QuadParts.Return(parts);
    else if (parts)
        GNxAllocator->free(parts);
}

// 829c5ff0: null when the block is full.
ContactPair* ContactPairBlock::Create(ShapeSim* a, ShapeSim* b)
{
    int index = FirstFree;
    if (index != -1)
        FirstFree = Slots[index].NextFree;
    else if (UsedSlots == PAIRS_PER_BLOCK)
        return nullptr;
    else
        index = static_cast<int>(UsedSlots++);
    ++Count;
    return ::new (Slots[index].Pair) ContactPair(a, b, this);
}

// 829bf0d8
void ContactPairBlock::Delete(ContactPair* pair)
{
    pair->~ContactPair();
    Slot* slot = reinterpret_cast<Slot*>(pair);
    slot->NextFree = FirstFree;
    --Count;
    FirstFree = static_cast<int>(slot - Slots);
}

// 829c44e0
ContactPairPool* CreateContactPairPool() { return new ContactPairPool; }

// 829c4658
void DestroyContactPairPool(ContactPairPool* pool) { delete pool; }

// 829c62b0
ContactPair* CreateContactPair(ContactPairPool& pool, ShapeSim* a, ShapeSim* b)
{
    for (; pool.Current < pool.Blocks.Size(); ++pool.Current)
        if (ContactPair* pair = pool.Blocks[pool.Current]->Create(a, b))
            return pair;
    ContactPairBlock* block = new ContactPairBlock;
    block->Pool = &pool;
    pool.Blocks.PushBack(block);
    return block->Create(a, b);
}

// 829bf2a8
void DeleteContactPair(ContactPairPool& pool, ContactPair* pair)
{
    ContactPairBlock* block = pair->Block;
    block->Delete(pair);
    if (block->Count)
        return;
    for (u32 i = 0; i < pool.Blocks.Size(); ++i)
        if (pool.Blocks[i] == block)
        {
            delete block;
            pool.Blocks.ReplaceWithLast(i);
            pool.Current = 0;
            return;
        }
}

// 829bf168: the emptiest blocks come first. the console sorts with the radix sort of ice.
void SortContactPairPool(ContactPairPool& pool)
{
    const auto isEmptier = [](const ContactPairBlock* a, const ContactPairBlock* b) { return a->Count < b->Count; };
    if (pool.Blocks.Size() < 2 || std::is_sorted(pool.Blocks.begin(), pool.Blocks.end(), isEmptier))
        return;
    std::stable_sort(pool.Blocks.begin(), pool.Blocks.end(), isEmptier);
    pool.Current = 0;
}

// it starts as a pair without work for the software, Refilter finds the real type.
ContactPair::ContactPair(ShapeSim* a, ShapeSim* b, ContactPairBlock* block)
    : ShapePair(a->GetActor(), b->GetActor(), INTERACTION_TRIGGER), Block(block), OwnerScene(a->OwnerScene)
{
    Shapes[0] = a;
    Shapes[1] = b;
    Stream.Reset();
    Register();
    for (const ShapeSim* shape : Shapes)
        if (shape->Type == NX_SHAPE_COMPOUND)
            PartCapacity *= shape->GetChildCount();
    Parts = Block->Pool->TakeParts(PartCapacity);
    PendingParts = static_cast<int>(PartCapacity);
}

// 829c3720
ContactPair::~ContactPair()
{
    for (u32 i = 0; i < PartCount; ++i)
        ReleaseLowLevelContact(Parts[i]);
    Unregister();
    Body* bodies[2] = {Shapes[0]->OwnerBody, Shapes[1]->OwnerBody};
    if (Flags & (PAIR_TOUCHES | PAIR_PARTS_TOUCH))
        for (int i = 0; i < 2; ++i)
        {
            if (!bodies[i])
                continue;
            if (!bodies[1 - i])
                --bodies[i]->StaticTouchCount;
            --bodies[i]->ContactCount;
        }
    if (Flags & PAIR_HAD_CONTACTS)
    {
        constexpr u32 kinematic[2] = {PAIR_FIRST_IS_KINEMATIC, PAIR_SECOND_IS_KINEMATIC};
        for (int i = 0; i < 2; ++i)
            if (bodies[i] && !WasPutToSleep(*bodies[i]) && !(Flags & kinematic[i]))
                bodies[i]->KeepAwake(TOUCH_WAKE_COUNTER);
    }
    Block->Pool->ReturnParts(Parts, PartCapacity);
    ReleasePoints();
}

// 829bf058
bool ContactPair::IsActive() const { return Actors[0]->Active || Actors[1]->Active; }

// 829bf088
bool ContactPair::ConnectsIslands() const
{
    if (Flags & PAIR_IDLE)
        return false;
    if (Flags & PAIR_FIRST_IS_KINEMATIC)
        return Actors[0]->Active;
    if (Flags & PAIR_SECOND_IS_KINEMATIC)
        return Actors[1]->Active;
    return true;
}

// 829c3430
void ContactPair::OnActorActivityChanged(PxActor*)
{
    if (IsAwake())
    {
        Refilter();
        return;
    }
    for (u32 i = 0; i < PartCount; ++i)
        if (Parts[i].Contact && !(Parts[i].Flags & PART_ASLEEP))
        {
            PxdContactPutToSleep(Parts[i].Contact);
            Parts[i].Flags |= PART_ASLEEP;
        }
}

bool ContactPair::IsAwake() const { return IsSideAwake(*Shapes[0], *Actors[0]) && IsSideAwake(*Shapes[1], *Actors[1]); }

void ContactPair::ReleaseLowLevelContact(ContactPart& part)
{
    if (!part.Contact)
        return;
    PxdContactRelease(part.Contact);
    part.Contact = 0;
}

void ContactPair::CreateLowLevelContact(ContactPart& part)
{
    ShapeSim* a = part.Shapes[0];
    ShapeSim* b = part.Shapes[1];
    PxdContactDesc desc;
    desc.type = 1;
    desc.userData = &part;
    desc.shapes[0] = a->CollisionShape;
    desc.shapes[1] = b->CollisionShape;
    if (!(part.Flags & PART_NO_FRICTION))
    {
        desc.staticFriction = part.StaticFriction;
        desc.dynamicFriction = part.DynamicFriction;
    }
    desc.restitution = part.Restitution;
    desc.maxContacts = MAX_CONTACTS_PER_PART;
    desc.needsStream = (Flags & PAIR_NEEDS_STREAM) != 0;
    desc.reportsForces = (Flags & (PAIR_SUMS_FORCES | PAIR_POINT_FORCES)) != 0;
    desc.adjustsPoints = (Flags & (PAIR_ADJUSTS_POINTS | PAIR_MODIFIED_BY_GAME)) || (part.Flags & PART_ADJUSTED_FOR_CLOTH) ||
                         UsesPenetrationMap(*a) || UsesPenetrationMap(*b);
    desc.noResponse = (Flags & PAIR_NO_RESPONSE) || (part.Flags & PART_NO_RESPONSE);
    desc.skinWidth = a->SkinWidth + b->SkinWidth;
    desc.separation = desc.skinWidth * CONTACT_SEPARATION_SHARE;
    part.Contact = PxdContactCreate(OwnerScene->LowLevel, desc);
    if (IsAwake() && part.Contact)
    {
        PxdContactWakeUp(part.Contact);
        part.Flags &= ~PART_ASLEEP;
    }
    else
        part.Flags |= PART_ASLEEP;
}

void ContactPair::OnTouchLost()
{
    Flags &= ~PAIR_PARTS_TOUCH;
    SeparationStamp = OwnerScene->StepStamp;
    if (Type != INTERACTION_TRIGGER)
        return;
    Body* bodies[2] = {Shapes[0]->OwnerBody, Shapes[1]->OwnerBody};
    for (int i = 0; i < 2; ++i)
    {
        if (!bodies[i])
            continue;
        if (!bodies[1 - i])
        {
            bodies[i]->KeepAwake(TOUCH_WAKE_COUNTER);
            --bodies[i]->StaticTouchCount;
        }
        --bodies[i]->ContactCount;
    }
}

void ContactPair::UpdatePairFlags()
{
    const ShapeSim& a = *Shapes[0];
    const ShapeSim& b = *Shapes[1];
    u32 notify = OwnerScene->GetActorGroupPairFlags(a.ActorGroup, b.ActorGroup);
    if (const PairFlagsEntry* entry = OwnerScene->ShapePairFlags.Find(u16(a.BroadPhaseGroup), u16(b.BroadPhaseGroup)))
        notify |= entry->Flags;
    notify &= NOTIFY_BITS;

    const NxReal* parameters = GNxSdkParameters;
    const bool sceneKeepsPoints = OwnerScene->SceneFlags & SCENE_KEEPS_CONTACT_POINTS;
    const bool showsForces = parameters[VISUALIZE_CONTACT_FORCE] != 0.0f || sceneKeepsPoints;
    SetFlag(Flags, PAIR_NEEDS_STREAM, notify || showsForces || parameters[VISUALIZE_CONTACT_POINT] != 0.0f ||
                                          parameters[VISUALIZE_CONTACT_NORMAL] != 0.0f || parameters[VISUALIZE_CONTACT_ERROR] != 0.0f);
    SetFlag(Flags, PAIR_SUMS_FORCES, (notify & NX_NOTIFY_FORCES) || showsForces);
    SetFlag(Flags, PAIR_POINT_FORCES, a.HasFlags(NX_SF_POINT_CONTACT_FORCE) || b.HasFlags(NX_SF_POINT_CONTACT_FORCE) || showsForces);
    SetFlag(Flags, PAIR_NO_RESPONSE, HasNoResponse(a) || HasNoResponse(b));
    if ((notify & NX_NOTIFY_CONTACT_MODIFICATION) || ((a.ActorFlags | b.ActorFlags) & NX_AF_CONTACT_MODIFICATION))
        Flags |= PAIR_MODIFIED_BY_GAME | PAIR_ADJUSTS_POINTS;
    else
        Flags &= ~PAIR_MODIFIED_BY_GAME;
    SetFlag(Flags, PAIR_IDLE, a.IsTrigger() || b.IsTrigger());
    SetFlag(Flags, PAIR_FIRST_IS_KINEMATIC, IsKinematic(a));
    SetFlag(Flags, PAIR_SECOND_IS_KINEMATIC, IsKinematic(b));
}

// the materials and filters of the parts. the pair is marked when one of them has changed.
void ContactPair::UpdateParts()
{
    bool anyPasses = false;
    bool anyMesh = false;
    for (u32 i = 0; i < PartCount; ++i)
    {
        ContactPart& part = Parts[i];
        const ShapeSim& a = *part.Shapes[0];
        const ShapeSim& b = *part.Shapes[1];
        const u32 before = part.Flags;
        const bool passes = OwnerScene->PassesFilter(a, b);
        anyPasses |= passes;
        SetFlag(part.Flags, PART_FILTERED, !passes);

        const NxMaterial& materialA = *OwnerScene->GetMaterial(a.Material);
        const NxMaterial& materialB = *OwnerScene->GetMaterial(b.Material);
        const NxReal restitution = CombineRestitution(materialA, materialB);
        CombinedFriction friction;
        CombineFriction(materialA, materialB, friction);
        if (part.Restitution != restitution || part.DynamicFriction != friction.Dynamic[0] || part.StaticFriction != friction.Static[0])
        {
            part.Restitution = restitution;
            part.DynamicFriction = friction.Dynamic[0];
            part.StaticFriction = friction.Static[0];
            Flags |= PAIR_CHANGED;
        }
        SetFlag(part.Flags, PART_NO_FRICTION, friction.Flags & NX_MF_DISABLE_FRICTION);
        SetFlag(part.Flags, PART_NO_STRONG_FRICTION, friction.Flags & NX_MF_DISABLE_STRONG_FRICTION);
        if (friction.Flags & NX_MF_DISABLE_STRONG_FRICTION)
            Flags |= PAIR_ADJUSTS_POINTS;
        anyMesh |= a.Type == NX_SHAPE_MESH || b.Type == NX_SHAPE_MESH;

        part.Flags &= ~(PART_FIRST_HAS_MATERIALS | PART_SECOND_HAS_MATERIALS);
        if (a.Type == NX_SHAPE_MESH && a.HasTriangleMaterials())
            part.Flags |= PART_FIRST_HAS_MATERIALS;
        else if (b.Type == NX_SHAPE_MESH && b.HasTriangleMaterials())
            part.Flags |= PART_SECOND_HAS_MATERIALS;
        else if (a.Type == NX_SHAPE_HEIGHTFIELD)
            part.Flags |= PART_FIRST_HAS_MATERIALS;
        else if (b.Type == NX_SHAPE_HEIGHTFIELD)
            part.Flags |= PART_SECOND_HAS_MATERIALS;
        SetFlag(part.Flags, PART_ANISOTROPIC, friction.Flags & NX_MF_ANISOTROPIC);
        if (part.Flags & (PART_ANISOTROPIC | PART_FIRST_HAS_MATERIALS | PART_SECOND_HAS_MATERIALS))
            Flags |= PAIR_ADJUSTS_POINTS;
        SetFlag(part.Flags, PART_NO_RESPONSE, HasNoResponse(a) || HasNoResponse(b));
        if (part.Flags != before)
            Flags |= PAIR_CHANGED;
    }
    if (!anyPasses && !PendingParts)
        Flags |= PAIR_IDLE;
    SetFlag(Flags, PAIR_HAS_LOW_LEVEL_CONTACTS, PartCount > 1 && !anyMesh);
}

// 829c0ee8
void ContactPair::Refilter()
{
    if (!OwnerScene->CanCollide(*Shapes[0], *Shapes[1]))
    {
        for (u32 i = 0; i < PartCount; ++i)
            ReleaseLowLevelContact(Parts[i]);
        Flags |= PAIR_IDLE;
    }
    else
    {
        const u32 before = Flags & PAIR_CONTACT_FLAGS;
        UpdatePairFlags();
        UpdateParts();
        const bool changed = before != (Flags & PAIR_CONTACT_FLAGS) || (Flags & PAIR_CHANGED);
        for (u32 i = 0; i < PartCount; ++i)
        {
            ContactPart& part = Parts[i];
            if (!changed && part.Contact)
            {
                if (part.Flags & PART_FILTERED)
                    ReleaseLowLevelContact(part);
                else if (IsAwake())
                {
                    PxdContactWakeUp(part.Contact);
                    part.Flags &= ~PART_ASLEEP;
                }
                continue;
            }
            ReleaseLowLevelContact(part);
            // a pair with several parts gets its contacts in the step, while the bounds of the parts meet.
            if ((Flags & PAIR_HAS_LOW_LEVEL_CONTACTS) || (part.Flags & PART_FILTERED))
                continue;
            CreateLowLevelContact(part);
            for (ShapeSim* shape : part.Shapes)
                if (shape->Type == NX_SHAPE_MESH)
                    shape->OnLowLevelContactMade(*this);
        }
        if (changed)
            Flags &= ~PAIR_CHANGED;
        if (!(Flags & PAIR_HAS_LOW_LEVEL_CONTACTS))
            for (u32 i = 0; i < PartCount; ++i)
            {
                ContactPart& part = Parts[i];
                if (part.Contact || !(part.Flags & PART_TOUCHES))
                    continue;
                part.Flags &= ~PART_TOUCHES;
                if (--TouchingParts == 0)
                    OnTouchLost();
            }
    }

    int type = Flags & PAIR_HAS_LOW_LEVEL_CONTACTS ? INTERACTION_CONTACT : INTERACTION_TRIGGER;
    if (PendingParts || (Flags & (PAIR_NEEDS_STREAM | PAIR_ADJUSTS_POINTS)))
    {
        Stream.Reset();
        type = INTERACTION_CONTACT;
    }
    if (Type == type)
        return;
    InteractionScene& framework = *Actors[0]->OwnerScene;
    framework.RemoveInteraction(this);
    Type = type;
    framework.AddInteraction(this);
}

// 829c3050
void ContactPair::SetAdjustedForCloth(const ShapeSim* shape, bool adjusted)
{
    for (u32 i = 0; i < PartCount; ++i)
    {
        ContactPart& part = Parts[i];
        if (part.Shapes[0] != shape && part.Shapes[1] != shape)
            continue;
        if (adjusted == ((part.Flags & PART_ADJUSTED_FOR_CLOTH) != 0))
            continue;
        SetFlag(part.Flags, PART_ADJUSTED_FOR_CLOTH, adjusted);
        ReleaseLowLevelContact(part);
        CreateLowLevelContact(part);
    }
}

// 829bfa78
bool ContactPair::IsAdjustedForCloth(const ShapeSim* shape) const
{
    for (u32 i = 0; i < PartCount; ++i)
        if (Parts[i].Shapes[0] == shape || Parts[i].Shapes[1] == shape)
            return Parts[i].Flags & PART_ADJUSTED_FOR_CLOTH;
    return false;
}
