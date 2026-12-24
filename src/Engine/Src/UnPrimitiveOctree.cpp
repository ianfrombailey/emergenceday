// the octree of the components: how they are put into its nodes, and the checks against them.
#include "UnPrimitiveOctree.h"
#include "UnArrayItems.h"
#include "UnClass.h"
#include "UnInit.h"
#include "UnMath.h"
#include "UnMemStack.h"
#include "UnNavigation.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <new>

constexpr FLOAT HALF_WORLD_MAX = 262144.f;
constexpr FLOAT MIN_NodeExtent = 100.f;
constexpr INT MAX_PrimitivesPerNode = 10;
constexpr INT MAX_NodesPerPrimitive = 1000;
constexpr DWORD TRACE_ShadowCast = 0x100;     // only what throws the static shadow of the source light
constexpr DWORD TRACE_NearestResult = 0x400;  // only the hit nearest to the start

static const FOctreeNodeBounds RootBounds = {{0.f, 0.f, 0.f}, HALF_WORLD_MAX}; // 82bc1674
static INT GPrimitiveHashTag; // 82bb721c, a component or actor with this tag was looked at in the current check

void DrawWireBox(ULineBatchComponent* lines, const FBox& box, FColor color); // 823e9f28

static FColor GetOctreeColor()
{
    FColor color;
    color.R = 0;
    color.G = 255;
    color.B = 255;
    color.A = 255;
    return color;
}

static FBox GetBox(const FBoxSphereBounds& bounds)
{
    return {bounds.Origin - bounds.BoxExtent, bounds.Origin + bounds.BoxExtent, 1};
}

static FBox BoxAround(const FVector& center, const FVector& extent)
{
    return {center - extent, center + extent, 1};
}

UBOOL LineBoxIntersect(const FVector& center, const FVector& extent, const FVector& start, const FVector& direction, const FVector& oneOverDirection)
{
    const FVector offset = start - center;
    FLOAT enter = 0.f, leave = 1.f;
    const auto passAxis = [&](FLOAT size, FLOAT distance, FLOAT dir, FLOAT oneOverDir) {
        if (dir == 0.f)
            return !(size < std::fabs(distance));
        const FLOAT half = size * std::fabs(oneOverDir), middle = oneOverDir * distance;
        if (-half - middle > enter)
            enter = -half - middle;
        if (half - middle < leave)
            leave = half - middle;
        return !(leave < enter);
    };
    return passAxis(extent.X, offset.X, direction.X, oneOverDirection.X) && passAxis(extent.Y, offset.Y, direction.Y, oneOverDirection.Y)
        && passAxis(extent.Z, offset.Z, direction.Z, oneOverDirection.Z);
}

// the square of how far a point is outside of the bounds of a component
static FLOAT SquaredDistanceToBounds(const FVector& point, const FBoxSphereBounds& bounds)
{
    const auto outside = [](FLOAT p, FLOAT min, FLOAT max) { return p > max ? p - max : min > p ? p - min : 0.f; };
    const FBox box = GetBox(bounds);
    const FLOAT x = outside(point.X, box.Min.X, box.Max.X), y = outside(point.Y, box.Min.Y, box.Max.Y), z = outside(point.Z, box.Min.Z, box.Max.Z);
    return x * x + y * y + z * z;
}

// takes the tag of the current check, false when the component has it already
static bool TagPrimitive(UPrimitiveComponent* primitive)
{
    if (primitive->Tag == GPrimitiveHashTag)
        return false;
    primitive->Tag = GPrimitiveHashTag;
    return true;
}

// whether one of the two actors owns the other, directly or through others
static bool IsOwnerRelated(const AActor* a, const AActor* b)
{
    for (const AActor* actor = b; actor; actor = actor->Owner)
        if (actor == a)
            return true;
    for (const AActor* actor = a; actor; actor = actor->Owner)
        if (actor == b)
            return true;
    return false;
}

void FPrimitiveOctreeNode::RemoveAllPrimitives(FPrimitiveOctree& tree)
{
    while (Primitives.Num()) {
        UPrimitiveComponent* const primitive = Primitives(0);
        if (primitive->OctreeNodes.Num() > 0)
            tree.RemovePrimitive(primitive);
        else
            RemoveItem(Primitives, primitive);
    }
    if (Children)
        for (INT i = 0; i < 8; i++)
            Children[i].RemoveAllPrimitives(tree);
}

void FPrimitiveOctreeNode::SingleNodeFilter(UPrimitiveComponent* primitive, FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds)
{
    const INT child = FindChild(bounds, GetBox(primitive->Bounds));
    if (!Children || child == -1)
        StorePrimitive(primitive, tree, bounds);
    else
        Children[child].SingleNodeFilter(primitive, tree, GetChildBounds(bounds, child));
}

UBOOL FPrimitiveOctreeNode::MultiNodeFilter(UPrimitiveComponent* primitive, FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds)
{
    if (Children) {
        const FBox box = GetBox(primitive->Bounds);
        const FVector& center = bounds.Center;
        const FLOAT extent = bounds.Extent;
        // a component that fills the whole node stays here
        if (center.X - extent < box.Min.X || box.Max.X < center.X + extent || center.Y - extent < box.Min.Y || box.Max.Y < center.Y + extent
            || center.Z - extent < box.Min.Z || box.Max.Z < center.Z + extent) {
            INT children[8];
            const INT count = FindChildren(bounds, box, children);
            for (INT i = 0; i < count; i++)
                if (!Children[children[i]].MultiNodeFilter(primitive, tree, GetChildBounds(bounds, children[i])))
                    return 0;
            return 1;
        }
    }
    if (primitive->OctreeNodes.Num() >= MAX_NodesPerPrimitive)
        return 0;
    StorePrimitive(primitive, tree, bounds);
    return 1;
}

void FPrimitiveOctreeNode::StorePrimitive(UPrimitiveComponent* primitive, FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds)
{
    if (Primitives.Num() < MAX_PrimitivesPerNode || Children || bounds.Extent * 0.5f <= MIN_NodeExtent) {
        AddUniqueItem(Primitives, primitive);
        AddUniqueItem(primitive->OctreeNodes, Index);
        return;
    }
    // the node is full: it gets children, and all it has is filtered again
    Children = new FPrimitiveOctreeNode[8];
    for (INT i = 0; i < 8; i++) {
        Children[i].Index = tree.Nodes.Num();
        tree.Nodes.AddItem(&Children[i]);
    }
    TArray<UPrimitiveComponent*> pending = Primitives;
    AddUniqueItem(pending, primitive);
    Primitives.Empty();
    for (INT i = 0; i < pending.Num(); i++) {
        UPrimitiveComponent* const moved = pending(i);
        RemoveItem(moved->OctreeNodes, Index);
        if (moved->bWasSNFiltered)
            SingleNodeFilter(moved, tree, bounds);
        else if (!MultiNodeFilter(moved, tree, bounds))
            tree.FailedPrimitives.AddItem(moved);
    }
}

void FPrimitiveOctreeNode::GetPrimitives(TArray<UPrimitiveComponent*>& primitives)
{
    for (INT i = 0; i < Primitives.Num(); i++)
        if (TagPrimitive(Primitives(i)))
            primitives.AddItem(Primitives(i));
    if (Children)
        for (INT i = 0; i < 8; i++)
            Children[i].GetPrimitives(primitives);
}

void FPrimitiveOctreeNode::GetIntersectingPrimitives(const FBox& box, TArray<UPrimitiveComponent*>& primitives, const FOctreeNodeBounds& bounds)
{
    for (INT i = 0; i < Primitives.Num(); i++)
        if (TagPrimitive(Primitives(i)) && Intersects(box, GetBox(Primitives(i)->Bounds)))
            AddUniqueItem(primitives, Primitives(i));
    if (!Children)
        return;
    INT children[8];
    const INT count = FindChildren(bounds, box, children);
    for (INT i = 0; i < count; i++) {
        const FOctreeNodeBounds child = GetChildBounds(bounds, children[i]);
        const FVector& center = child.Center;
        const FLOAT extent = child.Extent;
        // nothing has to be compared any more in a child that is whole inside the box
        const bool bInside = !(center.X - extent < box.Min.X || box.Max.X < center.X + extent || center.Y - extent < box.Min.Y
            || box.Max.Y < center.Y + extent || center.Z - extent < box.Min.Z || box.Max.Z < center.Z + extent);
        if (bInside)
            Children[children[i]].GetPrimitives(primitives);
        else
            Children[children[i]].GetIntersectingPrimitives(box, primitives, child);
    }
}

// 8256a1f8: the child behind the side that the line passes first
static INT NextChild(FLOAT x, INT childX, FLOAT y, INT childY, FLOAT z, INT childZ)
{
    if (y <= x) {
        if (y < z)
            return childY;
    } else if (x < z)
        return childX;
    return childZ;
}

// the child in which the line enters a node
static INT FirstChild(const FVector& enter, const FVector& middle)
{
    if (enter.X > enter.Y) {
        if (enter.X > enter.Z)
            return (middle.Y < enter.X ? 2 : 0) | (middle.Z < enter.X ? 1 : 0);
    } else if (enter.Y > enter.Z)
        return (middle.X < enter.Y ? 4 : 0) | (middle.Z < enter.Y ? 1 : 0);
    return (middle.X < enter.Z ? 4 : 0) | (middle.Y < enter.Z ? 2 : 0);
}

void FPrimitiveOctreeNode::ActorZeroExtentLineCheck(FPrimitiveOctree& tree, FVector enter, FVector leave, const FOctreeNodeBounds& bounds)
{
    if (leave.X < 0.f || leave.Y < 0.f || leave.Z < 0.f)
        return;
    const FLOAT maxTime = (tree.TraceFlags & TRACE_NearestResult) && tree.NearestResult ? tree.NearestResult->Time : 1.f;
    if (enter.X > maxTime || enter.Y > maxTime || enter.Z > maxTime)
        return;

    for (INT i = 0; i < Primitives.Num(); i++) {
        UPrimitiveComponent* const primitive = Primitives(i);
        if (!TagPrimitive(primitive))
            continue;
        AActor* const owner = primitive->Owner;
        if (!owner)
            continue;
        if (tree.TraceFlags & TRACE_ShadowCast) {
            if (!primitive->CastShadow || !primitive->HasStaticShadowing() || !tree.SourceLight->AffectsPrimitive(primitive))
                continue;
        } else if (!primitive->BlockZeroExtent || !primitive->CollideActors || !owner->bCollideActors)
            continue;
        if (!LineBoxIntersect(primitive->Bounds.Origin, primitive->Bounds.BoxExtent, tree.Start, tree.Direction, tree.OneOverDirection)
            || IsOwnerRelated(owner, tree.SourceActor) || !owner->ShouldTrace(primitive, tree.SourceActor, tree.TraceFlags))
            continue;
        FCheckResult hit;
        hit.Time = 0.f;
        if (primitive->LineCheck(hit, tree.End, tree.Start, tree.Extent, tree.TraceFlags))
            continue;
        tree.AddResult(hit);
        if (!tree.NearestResult || tree.Result->Time < tree.NearestResult->Time)
            tree.NearestResult = tree.Result;
        if (tree.TraceFlags & TRACE_SingleResult)
            return;
    }
    if (!Children)
        return;

    // the times at which the line passes the middle, never or always along an axis it does not move on
    FVector middle = (enter + leave) * 0.5f;
    if (tree.ParallelAxes & 4)
        middle.X = tree.MirroredStart.X < bounds.Center.X ? FLT_MAX : -FLT_MAX;
    if (tree.ParallelAxes & 2)
        middle.Y = tree.MirroredStart.Y < bounds.Center.Y ? FLT_MAX : -FLT_MAX;
    if (tree.ParallelAxes & 1)
        middle.Z = tree.MirroredStart.Z < bounds.Center.Z ? FLT_MAX : -FLT_MAX;

    for (INT child = FirstChild(enter, middle); child < 8;) {
        const FVector childEnter = MakeVector(child & 4 ? middle.X : enter.X, child & 2 ? middle.Y : enter.Y, child & 1 ? middle.Z : enter.Z);
        const FVector childLeave = MakeVector(child & 4 ? leave.X : middle.X, child & 2 ? leave.Y : middle.Y, child & 1 ? leave.Z : middle.Z);
        Children[child ^ tree.ChildMirror].ActorZeroExtentLineCheck(tree, childEnter, childLeave, GetChildBounds(bounds, child));
        child = NextChild(childLeave.X, child & 4 ? 8 : child | 4, childLeave.Y, child & 2 ? 8 : child | 2, childLeave.Z, child & 1 ? 8 : child | 1);
    }
}

void FPrimitiveOctreeNode::ActorNonZeroExtentLineCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds)
{
    for (INT i = 0; i < Primitives.Num(); i++) {
        UPrimitiveComponent* const primitive = Primitives(i);
        if (!TagPrimitive(primitive))
            continue;
        AActor* const owner = primitive->Owner;
        if (!owner
            || !LineBoxIntersect(primitive->Bounds.Origin, primitive->Bounds.BoxExtent + tree.Extent, tree.Start, tree.Direction, tree.OneOverDirection)
            || !primitive->BlockNonZeroExtent || !primitive->CollideActors || !owner->bCollideActors || IsOwnerRelated(owner, tree.SourceActor)
            || !owner->ShouldTrace(primitive, tree.SourceActor, tree.TraceFlags))
            continue;
        FCheckResult hit;
        hit.Time = 0.f;
        if (primitive->LineCheck(hit, tree.End, tree.Start, tree.Extent, tree.TraceFlags))
            continue;
        tree.AddResult(hit);
        if (tree.TraceFlags & TRACE_SingleResult)
            return;
    }
    if (!Children)
        return;
    INT children[8];
    const INT count = FindChildren(bounds, tree.Box, children);
    for (INT i = 0; i < count; i++) {
        const FOctreeNodeBounds child = GetChildBounds(bounds, children[i]);
        const FVector extent = tree.Extent + MakeVector(child.Extent, child.Extent, child.Extent);
        if (!LineBoxIntersect(child.Center, extent, tree.Start, tree.Direction, tree.OneOverDirection))
            continue;
        Children[children[i]].ActorNonZeroExtentLineCheck(tree, child);
        if (tree.Result && (tree.TraceFlags & TRACE_SingleResult))
            return;
    }
}

void FPrimitiveOctreeNode::ActorEncroachmentCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds)
{
    AActor* const source = tree.SourceActor;
    for (INT i = 0; i < Primitives.Num(); i++) {
        UPrimitiveComponent* const primitive = Primitives(i);
        AActor* const owner = primitive->Owner;
        if (primitive->Tag == GPrimitiveHashTag || !owner || owner->OverlapTag == GPrimitiveHashTag)
            continue;
        primitive->Tag = GPrimitiveHashTag;
        owner->OverlapTag = GPrimitiveHashTag;
        if (!Intersects(GetBox(primitive->Bounds), tree.Box) || !primitive->CollideActors || !owner->bCollideActors)
            continue;
        const AActor* base = owner;
        while (base && base != source)
            base = base->Base;
        if (base || !owner->ShouldTrace(primitive, source, tree.TraceFlags) || (source->Physics == PHYS_Interpolating && owner->bWorldGeometry))
            continue;
        FCheckResult hit;
        if (source->IsOverlapping(owner, &hit)) {
            hit.Actor = owner;
            tree.AddResult(hit);
        }
    }
    if (!Children)
        return;
    INT children[8];
    const INT count = FindChildren(bounds, tree.Box, children);
    for (INT i = 0; i < count; i++)
        Children[children[i]].ActorEncroachmentCheck(tree, GetChildBounds(bounds, children[i]));
}

void FPrimitiveOctreeNode::ActorPointCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds)
{
    for (INT i = 0; i < Primitives.Num(); i++) {
        UPrimitiveComponent* const primitive = Primitives(i);
        if (!TagPrimitive(primitive))
            continue;
        AActor* const owner = primitive->Owner;
        if (!owner || !Intersects(GetBox(primitive->Bounds), tree.Box) || !(tree.bIsZeroExtent ? primitive->BlockZeroExtent : primitive->BlockNonZeroExtent)
            || !primitive->CollideActors || !owner->bCollideActors || !owner->ShouldTrace(primitive, nullptr, tree.TraceFlags))
            continue;
        FCheckResult hit;
        if (primitive->PointCheck(hit, tree.Start, tree.Extent, tree.TraceFlags))
            continue;
        tree.AddResult(hit);
        if (tree.TraceFlags & TRACE_SingleResult)
            return;
    }
    if (!Children)
        return;
    INT children[8];
    const INT count = FindChildren(bounds, tree.Box, children);
    for (INT i = 0; i < count; i++)
        Children[children[i]].ActorPointCheck(tree, GetChildBounds(bounds, children[i]));
}

// the result of a radius check names the actor and its component only
static void AddActorResult(FPrimitiveOctree& tree, UPrimitiveComponent* primitive)
{
    FCheckResult hit;
    hit.Time = 0.f;
    hit.Actor = primitive->Owner;
    hit.Component = primitive;
    tree.AddResult(hit);
}

void FPrimitiveOctreeNode::ActorRadiusCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds)
{
    for (INT i = 0; i < Primitives.Num(); i++) {
        UPrimitiveComponent* const primitive = Primitives(i);
        if (!TagPrimitive(primitive))
            continue;
        AActor* const owner = primitive->Owner;
        if (!owner || owner->OverlapTag == GPrimitiveHashTag)
            continue;
        owner->OverlapTag = GPrimitiveHashTag;
        const FVector offset = primitive->Bounds.Origin - tree.Start;
        if (offset.Z * offset.Z + offset.Y * offset.Y + offset.X * offset.X < tree.RadiusSquared)
            AddActorResult(tree, primitive);
    }
    if (!Children)
        return;
    INT children[8];
    const INT count = FindChildren(bounds, tree.Box, children);
    for (INT i = 0; i < count; i++)
        Children[children[i]].ActorRadiusCheck(tree, GetChildBounds(bounds, children[i]));
}

void FPrimitiveOctreeNode::ActorRadiusOverlapCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds, FLOAT radiusSquared)
{
    for (INT i = 0; i < Primitives.Num(); i++) {
        UPrimitiveComponent* const primitive = Primitives(i);
        if (!TagPrimitive(primitive))
            continue;
        AActor* const owner = primitive->Owner;
        if (!owner || owner->OverlapTag == GPrimitiveHashTag || !(radiusSquared >= SquaredDistanceToBounds(tree.Start, primitive->Bounds)))
            continue;
        AddActorResult(tree, primitive);
        owner->OverlapTag = GPrimitiveHashTag;
    }
    if (!Children)
        return;
    INT children[8];
    const INT count = FindChildren(bounds, tree.Box, children);
    for (INT i = 0; i < count; i++)
        Children[children[i]].ActorRadiusOverlapCheck(tree, GetChildBounds(bounds, children[i]), radiusSquared);
}

void FPrimitiveOctreeNode::ActorOverlapCheck(FPrimitiveOctree& tree, const FOctreeNodeBounds& bounds, FLOAT radiusSquared)
{
    for (INT i = 0; i < Primitives.Num(); i++) {
        UPrimitiveComponent* const primitive = Primitives(i);
        if (!TagPrimitive(primitive))
            continue;
        AActor* const owner = primitive->Owner;
        if (!owner || owner == tree.SourceActor || !primitive->CollideActors || !owner->bCollideActors || owner->OverlapTag == GPrimitiveHashTag)
            continue;
        // only the first component of an actor counts, even when the sphere misses it
        owner->OverlapTag = GPrimitiveHashTag;
        if (radiusSquared >= SquaredDistanceToBounds(tree.Start, primitive->Bounds))
            AddActorResult(tree, primitive);
    }
    if (!Children)
        return;
    INT children[8];
    const INT count = FindChildren(bounds, tree.Box, children);
    for (INT i = 0; i < count; i++)
        Children[children[i]].ActorOverlapCheck(tree, GetChildBounds(bounds, children[i]), radiusSquared);
}

void FPrimitiveOctreeNode::Draw(ULineBatchComponent* lines, FColor color, UBOOL bDrawChildren, const FOctreeNodeBounds& bounds) const
{
    DrawWireBox(lines, BoxAround(bounds.Center, MakeVector(bounds.Extent, bounds.Extent, bounds.Extent)), color);
    if (Children && bDrawChildren)
        for (INT i = 0; i < 8; i++)
            Children[i].Draw(lines, color, bDrawChildren, GetChildBounds(bounds, i));
}

void FPrimitiveOctreeNode::GetChildNodes(TArray<FPrimitiveOctreeNode*>& nodes)
{
    if (!Children)
        return;
    for (INT i = 0; i < 8; i++) {
        Children[i].GetChildNodes(nodes);
        nodes.AddItem(&Children[i]);
    }
}

FPrimitiveOctree::FPrimitiveOctree() : RootNode(new FPrimitiveOctreeNode)
{
    Nodes.AddItem(RootNode);
}

// 8256bbf0
FPrimitiveOctree::~FPrimitiveOctree()
{
    RootNode->RemoveAllPrimitives(*this);
    delete RootNode;
}

// 8256bb10
FPrimitiveHashBase* CreatePrimitiveHash()
{
    return new FPrimitiveOctree;
}

void FPrimitiveOctree::Tick()
{
    if (bShowOctree)
        RootNode->Draw(GWorld->LineBatcher, GetOctreeColor(), 1, RootBounds);
}

void FPrimitiveOctree::AddPrimitive(UPrimitiveComponent* primitive)
{
    if (primitive->OctreeNodes.Num() > 0)
        RemovePrimitive(primitive);
    const FBox box = GetBox(primitive->Bounds);
    if (box.Max.X < -HALF_WORLD_MAX || HALF_WORLD_MAX < box.Min.X || box.Max.Y < -HALF_WORLD_MAX || HALF_WORLD_MAX < box.Min.Y
        || box.Max.Z < -HALF_WORLD_MAX || HALF_WORLD_MAX < box.Min.Z)
        return;

    FailedPrimitives.Empty();
    const AActor* const owner = primitive->Owner;
    const bool bMultiNode = !GWorld->PersistentLevel->Actors.Num() || !GWorld->GetWorldInfo()->bBegunPlay || GIsAssociatingLevel || (owner && owner->bStatic);
    bool bSingleNode = true;
    if (bMultiNode) {
        primitive->bWasSNFiltered = 0;
        bSingleNode = !RootNode->MultiNodeFilter(primitive, *this, RootBounds);
        if (bSingleNode)
            RemovePrimitive(primitive);
    }
    if (bSingleNode) {
        primitive->bWasSNFiltered = 1;
        RootNode->SingleNodeFilter(primitive, *this, RootBounds);
    }
    // what a split could not place goes into one node each. the list can grow while this runs
    for (INT i = 0; i < FailedPrimitives.Num(); i++) {
        UPrimitiveComponent* const failed = FailedPrimitives(i);
        RemovePrimitive(failed);
        failed->bWasSNFiltered = 1;
        RootNode->SingleNodeFilter(failed, *this, RootBounds);
    }
}

void FPrimitiveOctree::RemovePrimitive(UPrimitiveComponent* primitive)
{
    for (INT i = 0; i < primitive->OctreeNodes.Num(); i++)
        RemoveItem(Nodes(primitive->OctreeNodes(i))->Primitives, primitive);
    primitive->OctreeNodes.Empty();
}

void FPrimitiveOctree::BeginCheck(FMemStack& mem)
{
    GPrimitiveHashTag++;
    Mem = &mem;
    Result = nullptr;
}

void FPrimitiveOctree::AddResult(const FCheckResult& hit)
{
    FCheckResult* const result = new (Mem->PushBytes(sizeof(FCheckResult))) FCheckResult(hit);
    result->Next = Result;
    Result = result;
}

FCheckResult* FPrimitiveOctree::ActorLineCheck(FMemStack& mem, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags,
    AActor* source, ULightComponent* light)
{
    BeginCheck(mem);
    End = end;
    Start = start;
    Extent = extent;
    SourceActor = source;
    SourceLight = light;
    TraceFlags = traceFlags;
    NearestResult = nullptr;
    Direction = end - start;
    OneOverDirection = MakeVector(1.f / Direction.X, 1.f / Direction.Y, 1.f / Direction.Z);
    bIsZeroExtent = extent.X == 0.f && extent.Y == 0.f && extent.Z == 0.f;

    if (!bIsZeroExtent) {
        Box.Min = MakeVector(std::min(start.X, end.X), std::min(start.Y, end.Y), std::min(start.Z, end.Z)) - extent;
        Box.Max = MakeVector(std::max(start.X, end.X), std::max(start.Y, end.Y), std::max(start.Z, end.Z)) + extent;
        Box.IsValid = 1;
        RootNode->ActorNonZeroExtentLineCheck(*this, RootBounds);
    } else {
        MirroredStart = Start;
        ParallelAxes = 0;
        ChildMirror = 0;
        FVector enter, leave;
        const auto setupAxis = [&](FLOAT FVector::* axis, INT bit) {
            FLOAT direction = Direction.*axis;
            if (direction < 0.f) {
                direction = -direction;
                MirroredStart.*axis = -(MirroredStart.*axis);
                ChildMirror |= bit;
            }
            const FLOAT toMin = RootBounds.Center.*axis - RootBounds.Extent - MirroredStart.*axis;
            const FLOAT toMax = RootBounds.Center.*axis + RootBounds.Extent - MirroredStart.*axis;
            if (direction > 0.f) {
                enter.*axis = toMin * (1.f / direction);
                leave.*axis = toMax * (1.f / direction);
            } else {
                enter.*axis = toMin > 0.f ? FLT_MAX : -FLT_MAX;
                leave.*axis = toMax > 0.f ? FLT_MAX : -FLT_MAX;
                ParallelAxes |= bit;
            }
        };
        setupAxis(&FVector::X, 4);
        setupAxis(&FVector::Y, 2);
        setupAxis(&FVector::Z, 1);
        // kept from the console: the largest leave time is taken, where the smallest one would tell whether the line hits the root
        if (std::max({enter.X, enter.Y, enter.Z}) < std::max({leave.X, leave.Y, leave.Z}))
            RootNode->ActorZeroExtentLineCheck(*this, enter, leave, RootBounds);
        if (traceFlags & TRACE_NearestResult) {
            Result = NearestResult;
            if (Result)
                Result->Next = nullptr;
        }
    }

    if (!Result || !(traceFlags & TRACE_NearestResult))
        return Result;
    FCheckResult* nearest = nullptr;
    FLOAT nearestTime = FLT_MAX;
    for (FCheckResult* hit = Result; hit; hit = hit->Next)
        if (hit->Time < nearestTime) {
            nearestTime = hit->Time;
            nearest = hit;
        }
    if (nearest)
        nearest->Next = nullptr;
    return nearest;
}

FCheckResult* FPrimitiveOctree::ActorPointCheck(FMemStack& mem, const FVector& location, const FVector& extent, DWORD traceFlags)
{
    BeginCheck(mem);
    Start = location;
    Extent = extent;
    bIsZeroExtent = extent.X == 0.f && extent.Y == 0.f && extent.Z == 0.f;
    TraceFlags = traceFlags;
    Box = BoxAround(location, extent);
    RootNode->ActorPointCheck(*this, RootBounds);
    return Result;
}

FCheckResult* FPrimitiveOctree::ActorRadiusCheck(FMemStack& mem, const FVector& location, FLOAT radius, UBOOL bUseOverlapCheck)
{
    BeginCheck(mem);
    Box = BoxAround(location, MakeVector(radius, radius, radius));
    Start = location;
    RadiusSquared = radius * radius;
    if (bUseOverlapCheck)
        RootNode->ActorRadiusOverlapCheck(*this, RootBounds, RadiusSquared);
    else
        RootNode->ActorRadiusCheck(*this, RootBounds);
    return Result;
}

FCheckResult* FPrimitiveOctree::ActorEncroachmentCheck(FMemStack& mem, AActor* actor, FVector location, FRotator rotation, DWORD traceFlags)
{
    Result = nullptr;
    if (!actor->CollisionComponent)
        return nullptr;
    BeginCheck(mem);
    TraceFlags = traceFlags;
    SourceActor = actor;
    // the actor stands at the place only while the check runs
    const FVector savedLocation = actor->Location;
    const FRotator savedRotation = actor->Rotation;
    actor->Location = location;
    actor->Rotation = rotation;
    if (actor->CollisionComponent->IsValidComponent() && actor->CollisionComponent->bAttached) {
        Box = GetBox(actor->CollisionComponent->Bounds);
        const FVector offset = actor->Location - savedLocation;
        Box.Min = Box.Min + offset;
        Box.Max = Box.Max + offset;
        RootNode->ActorEncroachmentCheck(*this, RootBounds);
    }
    actor->Location = savedLocation;
    actor->Rotation = savedRotation;
    return Result;
}

FCheckResult* FPrimitiveOctree::ActorOverlapCheck(FMemStack& mem, AActor* owner, const FVector& location, FLOAT radius)
{
    BeginCheck(mem);
    Box = BoxAround(location, MakeVector(radius, radius, radius));
    Start = location;
    SourceActor = owner;
    RootNode->ActorOverlapCheck(*this, RootBounds, radius * radius);
    return Result;
}

void FPrimitiveOctree::GetIntersectingPrimitives(const FBox& box, TArray<UPrimitiveComponent*>& primitives)
{
    GPrimitiveHashTag++;
    RootNode->GetIntersectingPrimitives(box, primitives, RootBounds);
}

void FPrimitiveOctree::GetPrimitives(TArray<UPrimitiveComponent*>& primitives)
{
    GPrimitiveHashTag++;
    RootNode->GetPrimitives(primitives);
}

UBOOL FPrimitiveOctree::Exec(const TCHAR* cmd, FOutputDevice&)
{
    if (ParseCommand(&cmd, TEXT("SHOWOCTREE"))) {
        bShowOctree = !bShowOctree;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("ANALYZEOCTREE"))) {
        // the console only walks the nodes, it prints nothing
        TArray<FPrimitiveOctreeNode*> nodes;
        RootNode->GetChildNodes(nodes);
        return 1;
    }
    return 0;
}
