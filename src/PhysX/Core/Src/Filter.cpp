// the filters that decide which shapes meet.
#include "Body.h"
#include "Scene.h"
#include "ShapeSim.h"

namespace
{
constexpr u16 NO_GROUP = 0xffff;
constexpr u32 PAIR_IGNORED = 1;
constexpr u32 SCENE_COLLIDES = 1;
constexpr int DISABLE_JOINTED_PAIRS = 0x42;

using FilterOp = NxGroupsMask (*)(const NxGroupsMask&, const NxGroupsMask&);

template<class Op>
NxGroupsMask Combine(const NxGroupsMask& a, const NxGroupsMask& b, Op op)
{
    return {op(a.bits0, b.bits0), op(a.bits1, b.bits1), op(a.bits2, b.bits2), op(a.bits3, b.bits3)};
}

// 82a2de58
NxGroupsMask And(const NxGroupsMask& a, const NxGroupsMask& b) { return Combine(a, b, [](u32 x, u32 y) { return x & y; }); }
// 82a2dea0
NxGroupsMask Or(const NxGroupsMask& a, const NxGroupsMask& b) { return Combine(a, b, [](u32 x, u32 y) { return x | y; }); }
// 82a2dee8
NxGroupsMask Xor(const NxGroupsMask& a, const NxGroupsMask& b) { return Combine(a, b, [](u32 x, u32 y) { return x ^ y; }); }
// 82a2df30
NxGroupsMask Nand(const NxGroupsMask& a, const NxGroupsMask& b) { return Combine(a, b, [](u32 x, u32 y) { return ~(x & y); }); }
// 82a2df78
NxGroupsMask Nor(const NxGroupsMask& a, const NxGroupsMask& b) { return Combine(a, b, [](u32 x, u32 y) { return ~(x | y); }); }
// 82a2dfc0
NxGroupsMask Nxor(const NxGroupsMask& a, const NxGroupsMask& b) { return Combine(a, b, [](u32 x, u32 y) { return ~(x ^ y); }); }
// 82a2e008
NxGroupsMask SwapAnd(const NxGroupsMask& a, const NxGroupsMask& b)
{
    return {a.bits0 & b.bits2, a.bits1 & b.bits3, a.bits2 & b.bits0, a.bits3 & b.bits1};
}

// 8207a8e0
constexpr FilterOp FILTER_OPS[] = {And, Or, Xor, Nand, Nor, Nxor, SwapAnd};

bool PassesMask(const Scene& scene, const ShapeSim& a, const ShapeSim& b)
{
    const NxGroupsMask first = FILTER_OPS[scene.FilterOps[0]](a.GroupsMask, scene.FilterConstants[0]);
    const NxGroupsMask second = FILTER_OPS[scene.FilterOps[1]](b.GroupsMask, scene.FilterConstants[1]);
    const NxGroupsMask result = FILTER_OPS[scene.FilterOps[2]](first, second);
    return (result.bits0 || result.bits1 || result.bits2 || result.bits3) == scene.FilterBool;
}

bool IsDynamic(const ShapeSim& shape) { return shape.OwnerBody && shape.OwnerBody->CanMove(); }

bool IsPairIgnored(const Scene& scene, const ShapeSim& a, const ShapeSim& b)
{
    const PairFlagsEntry* entry = scene.ShapePairFlags.Find(u16(a.BroadPhaseGroup), u16(b.BroadPhaseGroup));
    return entry && (entry->Flags & PAIR_IGNORED);
}
}

// 82a2d9f0
bool Scene::PassesFilter(const ShapeSim& a, const ShapeSim& b)
{
    if (!(SceneFlags & SCENE_COLLIDES) || a.HasFlags(NX_SF_DISABLE_COLLISION) || b.HasFlags(NX_SF_DISABLE_COLLISION))
        return false;
    if (a.Group != NO_GROUP && b.Group != NO_GROUP && !(GroupMasks[a.Group] & (1u << b.Group)))
        return false;
    if (!PassesMask(*this, a, b))
        return false;
    if (!IsDynamic(a) && !IsDynamic(b) && !a.IsTrigger() && !b.IsTrigger())
        return false;
    return !IsPairIgnored(*this, a, b);
}

// 82a2dbf0
bool Scene::CanCollide(const ShapeSim& a, const ShapeSim& b)
{
    if (a.OwnerBody && b.OwnerBody && GNxSdkParameters[DISABLE_JOINTED_PAIRS] != 0.0f && a.OwnerBody->IsCollisionDisabledWith(b.OwnerBody))
        return false;
    if (a.Type != NX_SHAPE_COMPOUND && b.Type != NX_SHAPE_COMPOUND && !IsDynamic(a) && !IsDynamic(b) && !a.IsTrigger() && !b.IsTrigger())
        return false;
    // a shape without a group passes the masks too here.
    if (a.Group != NO_GROUP && b.Group != NO_GROUP)
    {
        if (!(GroupMasks[a.Group] & (1u << b.Group)) || !PassesMask(*this, a, b))
            return false;
    }
    if ((a.ActorFlags & ACTOR_DISABLE_COLLISION) || (b.ActorFlags & ACTOR_DISABLE_COLLISION))
        return false;
    return !IsPairIgnored(*this, a, b);
}
