// the debug shapes of navigation points, cover groups and routes.
#include "UnDebugRender.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnMatrix.h"
#include "UnNavigation.h"
#include "UnSkelControl.h"
#include "UnWorld.h"

constexpr QWORD SHOW_Paths = QWORD(1) << 46;

namespace {

constexpr BYTE SHAPES_DepthPriority = SDPG_World;
constexpr INT CylinderSides = 16;
constexpr FLOAT ArrowSize = 8.f;
constexpr FLOAT ArrowEndHeight = 16.f;

constexpr FColor Red{0, 0, 255, 255};
constexpr FColor Green{0, 255, 0, 255};
constexpr FColor Blue{255, 0, 0, 255};
constexpr FColor Pink{255, 128, 255, 255};

FVector Raised(const FVector& v, FLOAT height) { return MakeVector(v.X, v.Y, v.Z + height); }

ANavigationPoint* Resolve(const FNavReference& reference)
{
    if (reference.Nav)
        return reference.Nav;
    const FGuid& guid = reference.Guid;
    return guid.A || guid.B || guid.C || guid.D ? GWorld->FindNavigationPointByGuid(guid) : nullptr;
}

struct FPathRenderingSceneProxy final : FDebugRenderSceneProxy {
    // 824cbe40
    explicit FPathRenderingSceneProxy(const UPathRenderingComponent* component) : FDebugRenderSceneProxy(component)
    {
        ANavigationPoint* const nav = Cast<ANavigationPoint>(component->Owner);
        if (!nav)
            return;
        for (INT i = 0; i < nav->PathList.Num(); i++)
            if (nav->PathList(i))
                nav->PathList(i)->AddToDebugRenderProxy(this);
        constexpr FLOAT StarSize = 5.f;
        if (nav->bBlocked)
            Stars.AddItem({Raised(nav->Location, 40.f), Red, StarSize});
        if (nav->FearCost > 0)
            Stars.AddItem({Raised(nav->Location, 60.f), Pink, StarSize});
        if (IsSelectedActor(nav) && nav->CylinderComponent) {
            const UCylinderComponent* const cylinder = nav->CylinderComponent;
            Cylinders.AddItem({cylinder->LocalToWorld.WPlane, cylinder->CollisionRadius, cylinder->CollisionHeight, GEngine->C_ScaleBoxHi});
        }
    }
    // 824cc0d8
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override
    {
        FPrimitiveViewRelevance relevance;
        relevance.bDynamicRelevance = IsShown(view) && (view->Family->ShowFlags & SHOW_Paths);
        relevance.bWorldDPG = 1;
        return relevance;
    }
};

struct FCoverGroupSceneProxy final : FDebugRenderSceneProxy {
    // 824c9700: lines to the links, green to those that can be used, and the size of the automatic choice
    explicit FCoverGroupSceneProxy(const UCoverGroupRenderingComponent* component) : FDebugRenderSceneProxy(component)
    {
        const ACoverGroup* const group = Cast<ACoverGroup>(component->Owner);
        constexpr FLOAT DashSize = 32.f;
        for (INT i = 0; i < group->CoverLinkRefs.Num(); i++) {
            ACoverLink* const link = Cast<ACoverLink>(Resolve(group->CoverLinkRefs(i)));
            if (link && (IsSelectedActor(link) || IsSelectedActor(group)))
                DashedLines.AddItem({group->Location, link->Location, link->IsEnabled() ? Green : Red, DashSize});
        }
        if (IsSelectedActor(group) && group->AutoSelectHeight > 0.f && group->AutoSelectRadius > 0.f) {
            const FLOAT halfHeight = group->AutoSelectHeight * 0.5f;
            Cylinders.AddItem({Raised(group->Location, -halfHeight), group->AutoSelectRadius, halfHeight, Green});
        }
    }
};

struct FRouteSceneProxy final : FDebugRenderSceneProxy {
    // 824cc550: arrows along a selected route, and lines from its actor to both ends
    explicit FRouteSceneProxy(const URouteRenderingComponent* component) : FDebugRenderSceneProxy(component)
    {
        const ARoute* const route = Cast<ARoute>(component->Owner);
        const INT count = route->NavList.Num();
        if (!count)
            return;
        if (IsSelectedActor(route))
            for (INT i = 1; i < count; i++) {
                AddArrow(route->NavList(i - 1), route->NavList(i));
                // the arrow that closes a circle points from its start to its end
                if (route->RouteType == ERT_Circle && i == count - 1)
                    AddArrow(route->NavList(0), route->NavList(i));
            }
        constexpr FLOAT DashSize = 16.f;
        const ANavigationPoint* const first = Resolve(route->NavList(0));
        const ANavigationPoint* const last = Resolve(route->NavList(count - 1));
        if (first)
            DashedLines.AddItem({route->Location, first->Location, Green, DashSize});
        if (last)
            DashedLines.AddItem({route->Location, last->Location, Red, DashSize});
    }

private:
    void AddArrow(const FNavReference& from, const FNavReference& to)
    {
        const ANavigationPoint* const start = Resolve(from);
        const ANavigationPoint* const end = Resolve(to);
        if (start && end)
            ArrowLines.AddItem({start->Location, Raised(end->Location, ArrowEndHeight), Blue});
    }
};

} // namespace

// 821ad900
FDebugRenderSceneProxy::FDebugRenderSceneProxy(const UPrimitiveComponent* component) : FPrimitiveSceneProxy(component) {}
// 821ad980
FDebugRenderSceneProxy::~FDebugRenderSceneProxy() = default;

// 82402e48
void DrawLineArrow(FPrimitiveDrawInterface* pdi, const FVector& start, const FVector& end, const FColor& color, FLOAT arrowSize)
{
    const FVector way = end - start;
    const FLOAT length = Size(way);
    const FVector x = way * (1.f / length);
    FVector y, z;
    FindAxesAcross(x, y, z);
    FMatrix m = MatrixIdentity;
    MatrixRow(m, 0) = x;
    MatrixRow(m, 1) = y;
    MatrixRow(m, 2) = z;
    MatrixRow(m, 3) = start;
    DrawDirectionalArrow(pdi, m, color, length, arrowSize, SHAPES_DepthPriority);
}

// 82402c50
void FDebugRenderSceneProxy::DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup)
{
    for (INT i = 0; i < Lines.Num(); i++)
        pdi->DrawLine(Lines(i).Start, Lines(i).End, MakeLinearColor(Lines(i).Color), SHAPES_DepthPriority);
    for (INT i = 0; i < ArrowLines.Num(); i++)
        DrawLineArrow(pdi, ArrowLines(i).Start, ArrowLines(i).End, ArrowLines(i).Color, ArrowSize);
    for (INT i = 0; i < Cylinders.Num(); i++)
        DrawWireCylinder(pdi, Cylinders(i).Base, MakeVector(1.f, 0.f, 0.f), MakeVector(0.f, 1.f, 0.f), MakeVector(0.f, 0.f, 1.f), Cylinders(i).Color,
            Cylinders(i).Radius, Cylinders(i).HalfHeight, CylinderSides, SHAPES_DepthPriority);
    for (INT i = 0; i < Stars.Num(); i++)
        DrawWireStar(pdi, Stars(i).Position, Stars(i).Size, Stars(i).Color, SHAPES_DepthPriority);
    for (INT i = 0; i < DashedLines.Num(); i++)
        DrawDashedLine(pdi, DashedLines(i).Start, DashedLines(i).End, DashedLines(i).Color, DashedLines(i).DashSize, SHAPES_DepthPriority);
}
// 824cca10
FPrimitiveViewRelevance FDebugRenderSceneProxy::GetViewRelevance(const FSceneView* view)
{
    FPrimitiveViewRelevance relevance;
    relevance.bDynamicRelevance = IsShown(view);
    relevance.bWorldDPG = 1;
    return relevance;
}
// 824c99b0
DWORD FDebugRenderSceneProxy::GetMemoryFootprint() const
{
    return sizeof(*this) + Cylinders.Num() * sizeof(FWireCylinder) + ArrowLines.Num() * sizeof(FArrowLine) + Stars.Num() * sizeof(FWireStar)
        + DashedLines.Num() * sizeof(FDashedLine) + Lines.Num() * sizeof(FDebugLine);
}

// 823b0f30
void UReachSpec::AddToDebugRenderProxy(FDebugRenderSceneProxy* proxy)
{
    if (!Start || !End.Nav || End.Nav->IsPendingKill())
        return;
    const FPlane color = PathColor();
    proxy->ArrowLines.AddItem({Start->Location, Raised(End.Nav->Location, ArrowEndHeight), MakeColor(FLinearColor{color.X, color.Y, color.Z, color.W})});
}

// 824cc1c0
FPrimitiveSceneProxy* UPathRenderingComponent::CreateSceneProxy() { return new FPathRenderingSceneProxy(this); }
// 824cc220: around the ends of all paths
void UPathRenderingComponent::UpdateBounds()
{
    FBox box{};
    if (const ANavigationPoint* const nav = Cast<ANavigationPoint>(Owner))
        for (INT i = 0; i < nav->PathList.Num(); i++) {
            const UReachSpec* const path = nav->PathList(i);
            if (path && path->Start && path->End.Nav) {
                AddPoint(box, path->Start->Location);
                AddPoint(box, path->End.Nav->Location);
            }
        }
    Bounds = BoxBounds(box);
}

// 824c9d00
FPrimitiveSceneProxy* UCoverGroupRenderingComponent::CreateSceneProxy() { return new FCoverGroupSceneProxy(this); }
// 824c9a08: around the actor, the links and their slots
void UCoverGroupRenderingComponent::UpdateBounds()
{
    const ACoverGroup* const group = Cast<ACoverGroup>(Owner);
    if (!group)
        return;
    FBox box{};
    AddPoint(box, group->Location);
    for (INT i = 0; i < group->CoverLinkRefs.Num(); i++)
        if (ACoverLink* const link = Cast<ACoverLink>(Resolve(group->CoverLinkRefs(i)))) {
            AddPoint(box, link->Location);
            for (INT slot = 0; slot < link->Slots.Num(); slot++)
                AddPoint(box, link->GetSlotLocation(slot));
        }
    Bounds = BoxBounds(box);
}
// 824ccc60
FPrimitiveSceneProxy* URouteRenderingComponent::CreateSceneProxy() { return new FRouteSceneProxy(this); }
// 824cca70
void URouteRenderingComponent::UpdateBounds()
{
    FBox box{};
    const ARoute* const route = Cast<ARoute>(Owner);
    if (route && route->NavList.Num()) {
        AddPoint(box, route->Location);
        for (INT i = 0; i < route->NavList.Num(); i++)
            if (const ANavigationPoint* const nav = Resolve(route->NavList(i)))
                AddPoint(box, nav->Location);
    }
    Bounds = BoxBounds(box);
}
