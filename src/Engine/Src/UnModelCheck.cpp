// lines and boxes against the bsp of a brush or a level.
#include "UnMatrix.h"
#include "UnModel.h"
#include "UnModelCheck.h"
#include "UnNavigation.h"
#include "UnWorld.h"

#include <cmath>
#include <cstring>

namespace {

constexpr BYTE NF_NotCsg = 0x01;
constexpr BYTE NF_BrightCorners = 0x10;
constexpr BYTE NF_IsNew = 0x20;
constexpr FLOAT PlaneSlack = 0.001f;

// 82becbc4: whether the line has been outside of the solid space yet
UBOOL GLineWasOutside = 0;

inline UBOOL IsCsg(const FBspNode& node, BYTE extraFlags)
{
    return node.NumVertices > 0 && !(node.NodeFlags & (NF_IsNew | NF_NotCsg | extraFlags));
}

inline FLOAT DistanceTo(const FPlane& plane, const FVector& p) { return p.X * plane.X + p.Y * plane.Y + p.Z * plane.Z - plane.W; }

// 8256ee78: false when the line from start to end gets into solid space. bOutside is what the space above the node is.
UBOOL LineCheckNode(FCheckResult& hit, const UModel& model, const FMatrix* toWorld, INT iHit, INT iNode, const FVector& end, FVector start,
    UBOOL bOutside, BYTE nodeFlags)
{
    const FMatrix adjoint = toWorld ? TransposeAdjoint(*toWorld) : MatrixIdentity;
    const FLOAT determinant = toWorld ? MatrixDeterminant(*toWorld) : 1.f;
    const BYTE sideFlags = nodeFlags & BYTE(~(NF_BrightCorners | NF_IsNew | NF_NotCsg));

    while (iNode != INDEX_NONE) {
        const FBspNode& node = model.Nodes(iNode);
        const FPlane plane = toWorld ? TransformPlane(node.Plane, *toWorld, determinant, adjoint) : node.Plane;
        const FLOAT startDistance = DistanceTo(plane, start);
        const FLOAT endDistance = DistanceTo(plane, end);

        if (startDistance > -PlaneSlack && endDistance > -PlaneSlack) {
            bOutside |= IsCsg(node, sideFlags);
            iNode = node.iFront;
        } else if (startDistance < PlaneSlack && endDistance < PlaneSlack) {
            bOutside &= !IsCsg(node, sideFlags);
            iNode = node.iBack;
        } else {
            // the near side first, then the rest of the line on the far side
            const UBOOL bFront = startDistance > 0.f;
            const FVector middle = start + (start - end) * (startDistance / (endDistance - startDistance));
            // (the near part lies on one side of this node's plane, and what that side is goes with it: 8256f0f4 to 8256f168)
            const UBOOL bNearOutside = bFront ? bOutside || IsCsg(node, nodeFlags) : bOutside && !IsCsg(node, nodeFlags);
            if (!LineCheckNode(hit, model, toWorld, iHit, bFront ? node.iFront : node.iBack, middle, start, bNearOutside, nodeFlags))
                return 0;
            if (bFront)
                bOutside = bOutside && !IsCsg(node, nodeFlags);
            else
                bOutside = bOutside || IsCsg(node, nodeFlags);
            iHit = iNode;
            iNode = bFront ? node.iBack : node.iFront;
            start = middle;
        }
    }

    if (bOutside) {
        GLineWasOutside = 1;
        return bOutside;
    }
    if (!GLineWasOutside && (nodeFlags & NF_BrightCorners))
        return 1;
    hit.Location = start;
    hit.Normal = model.Nodes(iHit).Plane;
    hit.Item = iHit;
    return 0;
}

// 82570018: the node on the plane of iNode whose polygon has the point, INDEX_NONE for none
INT FindNodeAtPoint(const UModel& model, INT iNode, const FVector& point)
{
    for (; iNode != INDEX_NONE; iNode = model.Nodes(iNode).iPlane) {
        const FBspNode& node = model.Nodes(iNode);
        if (!node.NumVertices)
            continue;
        const FVector normal = model.Surfs(node.iSurf).Plane;
        FVector previous = model.Points(model.Verts(node.iVertPool + node.NumVertices - 1).pVertex);
        FLOAT lastSide = 0.f;
        INT i = 0;
        for (; i < node.NumVertices; i++) {
            const FVector current = model.Points(model.Verts(node.iVertPool + i).pVertex);
            const FVector side = Cross(normal, current - previous);
            const FLOAT distance = Dot(point, side) - Dot(current, side);
            if ((distance < 0.f && lastSide > 0.f) || (distance > 0.f && lastSide < 0.f))
                break;
            lastSide = distance;
            previous = current;
        }
        if (i >= node.NumVertices)
            return iNode;
    }
    return INDEX_NONE;
}

inline FPlane MakePlane(const FVector& normal, FLOAT w)
{
    FPlane plane;
    static_cast<FVector&>(plane) = normal;
    plane.W = w;
    return plane;
}

inline DWORD SignBits(FLOAT v) { return v < 0.f ? 1 : v > 0.f ? 2 : 0; }

inline FLOAT ClampUnit(FLOAT t) { return t >= 0.f ? (t < 1.f ? t : 1.f) : 0.f; }

} // namespace

// 825707e8
UBOOL IntersectPlanes(FVector& point, FVector& direction, const FPlane& a, const FPlane& b)
{
    direction = Cross(a, b);
    const FLOAT sizeSquared = SizeSquared(direction);
    if (!(sizeSquared >= 1.0000001e-6f)) {
        point = direction = MakeVector(0.f, 0.f, 0.f);
        return 0;
    }
    point = (Cross(b, direction) * a.W + Cross(direction, a) * b.W) * (1.f / sizeSquared);
    direction = NormalizeOrKeep(direction);
    return 1;
}

// 8256db08
FBoxCheck::FBoxCheck(FCheckResult& hit, const UModel& model, AActor* owner, const FVector& extent, DWORD nodeFlags)
    : Hit(hit), Model(model), Owner(owner), LocalToWorld(owner ? owner->LocalToWorld() : MatrixIdentity), Extent(extent), NodeFlags(nodeFlags),
      LocalToWorldAdjoint(TransposeAdjoint(LocalToWorld)), Determinant(MatrixDeterminant(LocalToWorld))
{
}

void FBoxCheck::SetupHull(const FBspNode& node)
{
    constexpr INT FlipBit = 0x40000000;
    const INT* list = &Model.LeafHulls(node.iCollisionBound);
    for (NumHulls = 0; list[NumHulls] != INDEX_NONE && NumHulls < MaxHulls; NumHulls++) {
        const INT entry = list[NumHulls];
        FPlane& plane = Hulls[NumHulls];
        plane = Model.Nodes(entry & ~FlipBit).Plane;
        if (Owner)
            plane = TransformPlane(plane, LocalToWorld, Determinant, LocalToWorldAdjoint);
        if (entry & FlipBit)
            plane = MakePlane(-plane, -plane.W);
        HullNodes[NumHulls] = entry & ~FlipBit;
        HullSigns[NumHulls] = SignBits(plane.X) | SignBits(plane.Y) << 2 | SignBits(plane.Z) << 4;
    }
    // the bounds of the hull are floats behind the end mark
    std::memcpy(&HullMin, list + NumHulls + 1, sizeof(FVector));
    std::memcpy(&HullMax, list + NumHulls + 4, sizeof(FVector));
}

UBOOL FBoxCheck::ClipLine(const FPlane& plane, INT)
{
    constexpr FLOAT Parallel = 1e-5f;
    const FLOAT pushOut = std::fabs(Extent.X * plane.X) + std::fabs(Extent.Y * plane.Y) + std::fabs(Extent.Z * plane.Z);
    const FLOAT startDistance = DistanceTo(plane, Start);
    const FLOAT endDistance = DistanceTo(plane, End);
    FLOAT distance = startDistance - pushOut;
    if (endDistance < startDistance && distance >= -pushOut && distance < 0.f)
        distance = 0.f;
    const FLOAT approach = startDistance - endDistance;
    const FLOAT time = distance / approach;
    if (approach < -Parallel) {
        if (time < LeaveTime)
            LeaveTime = time;
    } else if (approach > Parallel) {
        if (time > EnterTime) {
            EnterTime = time;
            EnterNormal = plane;
        }
    } else if (startDistance > pushOut && endDistance > pushOut)
        return 0;
    return EnterTime < LeaveTime;
}

UBOOL FBoxCheck::ClipPoint(const FPlane& plane, INT item)
{
    const FLOAT distance = DistanceTo(plane, End);
    const FLOAT pushOut = std::fabs(Extent.Z * plane.Z) + std::fabs(Extent.Y * plane.Y) + std::fabs(Extent.X * plane.X);
    if (distance > 0.f && distance < BestDistance) {
        if (pushOut <= distance)
            return 0;
        // the shortest way out so far
        BestDistance = distance;
        Hit.Location = End + plane * 1.02f * (pushOut - distance);
        Hit.Normal = plane;
        Hit.Actor = Owner;
        Hit.Item = item;
        Hit.Time = 0.f;
    }
    return !(pushOut <= distance);
}

UBOOL FBoxCheck::ClipToHull(FClip clip)
{
    for (INT i = 0; i < NumHulls; i++)
        if (!(this->*clip)(Hulls[i], HullNodes[i]))
            return 0;

    // the planes stand a tenth of a unit away from the bounds, inside for +x and +y as in the game
    constexpr FLOAT Slack = 0.1f;
    const FPlane planes[6] = {
        MakePlane(MakeVector(0.f, 0.f, -1.f), Slack - HullMin.Z),
        MakePlane(MakeVector(0.f, 0.f, 1.f), HullMax.Z + Slack),
        MakePlane(MakeVector(-1.f, 0.f, 0.f), Slack - HullMin.X),
        MakePlane(MakeVector(1.f, 0.f, 0.f), HullMax.X - Slack),
        MakePlane(MakeVector(0.f, -1.f, 0.f), Slack - HullMin.Y),
        MakePlane(MakeVector(0.f, 1.f, 0.f), HullMax.Y - Slack),
    };
    for (const FPlane& plane : planes)
        if (!(this->*clip)(Owner ? TransformPlane(plane, LocalToWorld, Determinant, LocalToWorldAdjoint) : plane, INDEX_NONE))
            return 0;

    // a box that slides over an edge of the hull touches it with one of its own edges, these are the planes for that
    static const FVector axes[3] = { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, { 0.f, 0.f, 1.f } };
    for (INT i = 0; i < NumHulls; i++) {
        for (INT j = 0; j < i; j++) {
            const DWORD signs = HullSigns[i] | HullSigns[j];
            for (INT axis = 0; axis < 3; axis++) {
                if ((signs >> (axis * 2) & 3) != 3 || !(Dot(Cross(Hulls[j], axes[axis]), Cross(Hulls[i], axes[axis])) > 0.001f))
                    continue;
                FVector point, direction;
                IntersectPlanes(point, direction, Hulls[i], Hulls[j]);
                FVector normal = Cross(axes[axis], direction);
                normal = normal * (1.f / std::sqrt(SizeSquared(normal)));
                if (Dot(normal, Hulls[i]) < 0.f)
                    normal = -normal;
                if (!(this->*clip)(MakePlane(normal, Dot(normal, point)), INDEX_NONE))
                    return 0;
            }
        }
    }
    return 1;
}

void FBoxCheck::CheckNode(INT iParent, INT iNode, UBOOL, UBOOL bOutside)
{
    constexpr FLOAT ExtentScale = 1.1f; // 82bc64b0
    while (iNode != INDEX_NONE) {
        iParent = iNode;
        const FBspNode& node = Model.Nodes(iNode);
        const FPlane plane = Owner ? TransformPlane(node.Plane, LocalToWorld, Determinant, LocalToWorldAdjoint) : node.Plane;
        const FLOAT startDistance = DistanceTo(plane, Start);
        const FLOAT endDistance = DistanceTo(plane, End);
        const FLOAT pushOut = std::fabs(Extent.Z * ExtentScale * plane.Z) + std::fabs(plane.Y * (Extent.Y * ExtentScale))
            + std::fabs(Extent.X * ExtentScale * plane.X);
        const UBOOL bUse[2] = { startDistance <= pushOut || endDistance <= pushOut, startDistance >= -pushOut || endDistance >= -pushOut };
        const INT children[2] = { node.iBack, node.iFront };
        const UBOOL bChildOutside[2] = { bOutside && !IsCsg(node, 0), bOutside || IsCsg(node, 0) };

        const INT nearSide = startDistance >= endDistance;
        if (bUse[nearSide])
            CheckNode(iNode, children[nearSide], nearSide, bChildOutside[nearSide]);
        if (!bUse[!nearSide])
            return;
        bOutside = bChildOutside[!nearSide];
        iNode = children[!nearSide];
    }

    if (bOutside || Model.Nodes(iParent).iCollisionBound == INDEX_NONE)
        return;
    SetupHull(Model.Nodes(iParent));
    EnterTime = -1.f;
    LeaveTime = Hit.Time;
    EnterNormal = MakeVector(0.f, 0.f, 0.f);
    if (!ClipToHull(&FBoxCheck::ClipLine))
        return;
    if (EnterTime > -1.f && EnterTime < LeaveTime && LeaveTime > 0.f) {
        Hit.Time = EnterTime;
        Hit.Normal = EnterNormal;
        Hit.Actor = Owner;
        bHit = 1;
    }
}

UBOOL FBoxCheck::CheckPoint(INT iParent, INT iNode, UBOOL bOutside)
{
    constexpr FLOAT ExtentScale = 1.1f; // 82bc64b0
    UBOOL bFree = 1;
    while (iNode != INDEX_NONE) {
        iParent = iNode;
        const FBspNode& node = Model.Nodes(iNode);
        const FPlane plane = Owner ? TransformPlane(node.Plane, LocalToWorld, Determinant, LocalToWorldAdjoint) : node.Plane;
        const FLOAT distance = DistanceTo(plane, End);
        const FLOAT pushOut = std::fabs(plane.Z * (Extent.Z * ExtentScale)) + std::fabs(plane.Y * (Extent.Y * ExtentScale))
            + std::fabs(Extent.X * ExtentScale * plane.X);
        const UBOOL bCsg = IsCsg(node, BYTE(NodeFlags));
        if (distance > -pushOut && !CheckPoint(iNode, node.iFront, bOutside || bCsg))
            bFree = 0;
        bOutside = bOutside && !bCsg;
        if (distance > pushOut)
            return bFree;
        iNode = node.iBack;
    }

    if (bOutside || Model.Nodes(iParent).iCollisionBound == INDEX_NONE)
        return bFree;
    SetupHull(Model.Nodes(iParent));
    return ClipToHull(&FBoxCheck::ClipPoint) ? 0 : bFree;
}

// 8256ea38: false for a place in solid space. a hit has the shortest way out for a box, and for a point the side of a node.
UBOOL ModelPointCheck(UModel* model, FCheckResult& hit, AActor* owner, const FMatrix*, FVector location, FVector extent)
{
    hit.Time = 0.f;
    hit.Location = location;
    hit.Normal = MakeVector(0.f, 0.f, 0.f);
    hit.Actor = owner;
    UBOOL bOutside = model->RootOutside;
    if (!model->Nodes.Num())
        return bOutside;

    if (extent.X != 0.f || extent.Y != 0.f || extent.Z != 0.f) {
        FBoxCheck box(hit, *model, owner, extent, 0);
        box.End = location;
        box.BestDistance = 100000.f;
        return box.CheckPoint(0, 0, bOutside);
    }

    const FMatrix toWorld = owner ? owner->LocalToWorld() : MatrixIdentity;
    const FMatrix adjoint = TransposeAdjoint(toWorld);
    const FLOAT determinant = MatrixDeterminant(toWorld);
    INT iNode = 0;
    do {
        const FBspNode& node = model->Nodes(iNode);
        const UBOOL bFront = !(DistanceTo(TransformPlane(node.Plane, toWorld, determinant, adjoint), location) <= 0.f);
        bOutside = bFront ? bOutside || IsCsg(node, 0) : bOutside && !IsCsg(node, 0);
        hit.Item = iNode * 2 + bFront;
        iNode = bFront ? node.iFront : node.iBack;
    } while (iNode != INDEX_NONE);
    return bOutside;
}

// 8256ecb8: only whether the line is free, in the space of the model
UBOOL ModelFastLineCheck(UModel* model, INT iNode, const FVector& lineEnd, const FVector& start, BYTE bOutside)
{
    FVector end = lineEnd;
    while (iNode != INDEX_NONE) {
        const FBspNode& node = model->Nodes(iNode);
        const FLOAT startDistance = DistanceTo(node.Plane, start);
        const FLOAT endDistance = DistanceTo(node.Plane, end);
        const BYTE bStartFront = !std::signbit(startDistance);
        const BYTE bEndFront = !std::signbit(endDistance);
        const UBOOL bNotCsg = node.NodeFlags & NF_NotCsg;
        if (bStartFront != bEndFront) {
            const FVector middle = start + (end - start) * (startDistance / (startDistance - endDistance));
            if (!ModelFastLineCheck(model, bEndFront ? node.iFront : node.iBack, middle, end, bNotCsg ? bOutside : bEndFront))
                return 0;
            end = middle;
        }
        iNode = bStartFront ? node.iFront : node.iBack;
        if (!bNotCsg)
            bOutside = bStartFront;
    }
    return bOutside;
}

// 82570220: the matrix of the caller is not used, the owner gives its own
UBOOL ModelLineCheck(UModel* model, FCheckResult& hit, AActor* owner, const FMatrix*, FVector end, FVector start, FVector extent, DWORD flags)
{
    const DWORD nodeFlags = flags & 0x1000 ? 4 : 0;
    if (!model->Nodes.Num())
        return model->RootOutside;

    const FVector direction = end - start;
    if (extent.X == 0.f && extent.Y == 0.f && extent.Z == 0.f) {
        GLineWasOutside = 0;
        const FMatrix ownerToWorld = owner ? owner->LocalToWorld() : MatrixIdentity;
        const UBOOL result = LineCheckNode(hit, *model, owner ? &ownerToWorld : nullptr, 0, 0, end, start, model->RootOutside, BYTE(nodeFlags));
        if (result)
            return result;

        // half a unit back from the surface
        const FLOAT sizeSquared = SizeSquared(direction);
        hit.Time = ClampUnit(Dot(hit.Location - start, direction) / sizeSquared - 0.5f / std::sqrt(sizeSquared));
        hit.Actor = owner;
        hit.Location = start + direction * hit.Time;
        if (flags & 0x800) {
            hit.Item = FindNodeAtPoint(*model, hit.Item, hit.Location);
            hit.Material = hit.Item == INDEX_NONE ? nullptr : model->Surfs(model->Nodes(hit.Item).iSurf).Material;
        }
        if (owner) {
            hit.Normal = TransformNormal(TransposeAdjoint(ownerToWorld), hit.Normal);
            if (owner->DrawScale != 1.f || owner->DrawScale3D.X != 1.f || owner->DrawScale3D.Y != 1.f || owner->DrawScale3D.Z != 1.f)
                hit.Normal = NormalizeOrKeep(hit.Normal);
        }
        if (Dot(hit.Normal, -direction) < 0.f)
            hit.Normal = -hit.Normal;
        return result;
    }

    hit.Time = 2.f;
    FBoxCheck box(hit, *model, owner, extent, nodeFlags);
    box.End = end;
    box.Start = start;
    box.Delta = direction;
    box.Distance = std::sqrt(SizeSquared(direction));
    box.bHit = 0;
    box.CheckNode(0, 0, 0, model->RootOutside);
    if (!box.bHit)
        return 1;

    // a tenth of a unit back, but at most a tenth of the way when that is more
    const FLOAT unit = 1.f / box.Distance;
    FLOAT back = unit * 0.1f;
    if (back <= 0.1f)
        back = unit <= 0.1f ? unit : 0.1f;
    hit.Time = ClampUnit(hit.Time - back);
    hit.Location = start + direction * hit.Time;
    return hit.Time == 1.f;
}
