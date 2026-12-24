// the meshes and lines that show the slots of a cover link.
#include "UnAnim.h"
#include "UnClass.h"
#include "UnDebugRender.h"
#include "UnMatrix.h"
#include "UnNavigation.h"
#include "UnStaticMesh.h"
#include "UnWorld.h"

constexpr QWORD SHOW_Paths = QWORD(1) << 46;
constexpr QWORD SHOW_Cover = QWORD(1) << 62;

namespace {

constexpr FColor Red{0, 0, 255, 255};
constexpr FColor FallbackRed{0, 0, 128, 255};
constexpr FColor ForcedRed{0, 0, 192, 255};
constexpr FColor Green{0, 255, 0, 255};
constexpr FColor Blue{255, 0, 0, 255};
constexpr FColor Grey{128, 128, 128, 255};

ACoverLink* ResolveLink(const FNavReference& reference)
{
    if (reference.Nav)
        return Cast<ACoverLink>(reference.Nav);
    const FGuid& guid = reference.Guid;
    return guid.A || guid.B || guid.C || guid.D ? Cast<ACoverLink>(GWorld->FindNavigationPointByGuid(guid)) : nullptr;
}
FVector SlotOrLinkLocation(ACoverLink* link, INT slot) { return slot < 0 ? link->Location : link->GetSlotLocation(slot); }

// 824c9ef0: whether a selected slot of a selected link lies over this one
UBOOL OverlapsSelectedSlot(const ACoverLink* link, INT slot)
{
    const TArray<FCoverReference>& claims = link->Slots(slot).OverlapClaims;
    for (INT i = 0; i < claims.Num(); i++) {
        const ACoverLink* const other = Cast<ACoverLink>(claims(i).Nav);
        if (other && IsSelectedActor(other) && other->Slots(claims(i).SlotIdx).bSelected)
            return 1;
    }
    return 0;
}

struct FCoverMeshSceneProxy final : FDebugRenderSceneProxy {
    struct FMeshInfo {
        const UStaticMesh* Mesh;       // 0x00
        INT SlotIndex;                 // 0x04, -1 for the parts that cannot be picked
        FMatrix LocalToWorld;          // 0x10
        UBOOL bSelected;               // 0x50
        TRefCountPtr<HHitProxy> HitProxy; // 0x54
    };

    explicit FCoverMeshSceneProxy(const UCoverMeshComponent* component); // 824ca068
    HHitProxy* CreateHitProxies(const UPrimitiveComponent* component, TArray<TRefCountPtr<HHitProxy>>& hitProxies) override;
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override;
    // 824cb410
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override
    {
        FPrimitiveViewRelevance relevance;
        relevance.bDynamicRelevance = IsShown(view) && (view->Family->ShowFlags & (SHOW_Paths | SHOW_Cover));
        relevance.bWorldDPG = 1;
        return relevance;
    }
    // 824cb4b8
    DWORD GetMemoryFootprint() const override
    {
        return FDebugRenderSceneProxy::GetMemoryFootprint() + sizeof(*this) - sizeof(FDebugRenderSceneProxy) + Meshes.Num() * sizeof(FMeshInfo)
            + CoverLines.Num() * sizeof(FDebugLine) + CoverDashedLines.Num() * sizeof(FDashedLine) + CoverArrows.Num() * sizeof(FArrowLine);
    }

private:
    void AddMesh(const UStaticMesh* mesh, INT slotIndex, const FMatrix& localToWorld, UBOOL bSelected);
    void AddSlotMeshes(const UCoverMeshComponent* component, const ACoverLink* link, INT index, const FMatrix& localToWorld);
    void AddFireLinks(ACoverLink* link, INT index);

    ACoverLink* Link;                     // 0x64
    TArray<FMeshInfo> Meshes;             // 0x68
    TArray<FDebugLine> CoverLines;        // 0x74
    TArray<FDashedLine> CoverDashedLines; // 0x80
    TArray<FArrowLine> CoverArrows;       // 0x8c
};

// 824cb538
void FCoverMeshSceneProxy::AddMesh(const UStaticMesh* mesh, INT slotIndex, const FMatrix& localToWorld, UBOOL bSelected)
{
    if (mesh)
        Meshes.AddItem({mesh, slotIndex, localToWorld, bSelected, nullptr});
}

void FCoverMeshSceneProxy::AddSlotMeshes(const UCoverMeshComponent* component, const ACoverLink* link, INT index, const FMatrix& localToWorld)
{
    const FCoverSlot& slot = link->Slots(index);
    const FCoverMeshes& meshes = component->Meshes(slot.CoverType);
    const auto add = [&](const UStaticMesh* mesh) { AddMesh(mesh, -1, localToWorld, slot.bSelected); };
    AddMesh(meshes.Base, index, localToWorld, slot.bSelected);
    add(link->bAutoAdjust ? component->AutoAdjustOn : component->AutoAdjustOff);
    if (link->bDisabled || !slot.bEnabled)
        add(component->Disabled);
    if (slot.bLeanLeft)
        add(meshes.LeanLeft);
    if (slot.bLeanRight)
        add(meshes.LeanRight);
    if (slot.bAllowCoverSlip) {
        if (slot.bCanCoverSlip_Left)
            add(meshes.SlipLeft);
        if (slot.bCanCoverSlip_Right)
            add(meshes.SlipRight);
    }
    if (slot.bAllowSwatTurn) {
        if (slot.bCanSwatTurn_Left)
            add(meshes.SwatLeft);
        if (slot.bCanSwatTurn_Right)
            add(meshes.SwatRight);
    }
    if (slot.CoverType == CT_MidLevel) {
        if (slot.bAllowMantle && slot.bCanMantle)
            add(meshes.Mantle);
        if (slot.bAllowClimbUp)
            add(meshes.Climb);
        if (slot.bAllowPopup && slot.bCanPopUp)
            add(meshes.PopUp);
    }
}

// lines from a selected slot to all it can fire at, one for each way of firing
void FCoverMeshSceneProxy::AddFireLinks(ACoverLink* link, INT index)
{
    const FCoverSlot& slot = link->Slots(index);
    const auto addLines = [&](const FFireLink& fireLink, const FVector& end, const FColor& color) {
        for (INT i = 0; i < fireLink.CoverActions.Num(); i++)
            CoverArrows.AddItem({link->GetSlotViewPoint(index, fireLink.CoverType, fireLink.CoverActions(i)), end, color});
    };
    for (INT i = 0; i < slot.FireLinks.Num(); i++) {
        const FFireLink& fireLink = slot.FireLinks(i);
        ACoverLink* const target = ResolveLink(fireLink.TargetLink);
        if (!target || fireLink.CoverActions.Num() <= 0)
            continue;
        const BYTE type = target->Slots(fireLink.TargetSlotIdx).CoverType;
        const FVector end = target->GetSlotViewPoint(fireLink.TargetSlotIdx, type, type == CT_MidLevel ? CA_PopUp : CA_Default);
        addLines(fireLink, end, fireLink.bFallbackLink ? FallbackRed : Red);
    }
    for (INT i = 0; i < slot.ForcedFireLinks.Num(); i++) {
        const FFireLink& fireLink = slot.ForcedFireLinks(i);
        ACoverLink* const target = ResolveLink(fireLink.TargetLink);
        if (target && fireLink.CoverActions.Num() > 0)
            addLines(fireLink, SlotOrLinkLocation(target, fireLink.TargetSlotIdx), ForcedRed);
    }
    for (INT i = 0; i < slot.ExposedFireLinks.Num(); i++) {
        const FCoverReference& exposed = slot.ExposedFireLinks(i);
        if (ACoverLink* const target = ResolveLink(exposed))
            CoverArrows.AddItem({link->GetSlotViewPoint(index, CT_None, CA_Default), SlotOrLinkLocation(target, exposed.SlotIdx), Grey});
    }
}

FCoverMeshSceneProxy::FCoverMeshSceneProxy(const UCoverMeshComponent* component)
    : FDebugRenderSceneProxy(component), Link(Cast<ACoverLink>(component->Owner))
{
    if (ANavigationPoint* const nav = Cast<ANavigationPoint>(component->Owner)) {
        if (IsSelectedActor(nav) && nav->CylinderComponent) {
            const UCylinderComponent* const cylinder = nav->CylinderComponent;
            Cylinders.AddItem({cylinder->LocalToWorld.WPlane, cylinder->CollisionRadius, cylinder->CollisionHeight, GEngine->C_ScaleBoxHi});
        }
        for (INT i = 0; i < nav->PathList.Num(); i++)
            if (nav->PathList(i))
                nav->PathList(i)->AddToDebugRenderProxy(this);
        constexpr FLOAT StarHeight = 40.f;
        constexpr FLOAT StarSize = 5.f;
        if (nav->bBlocked)
            Stars.AddItem({MakeVector(nav->Location.X, nav->Location.Y, nav->Location.Z + StarHeight), Red, StarSize});
    }
    if (!Link)
        return;

    constexpr FLOAT DirectionLength = 64.f;
    constexpr FLOAT DashSize = 32.f;
    constexpr INT QuarterTurn = 0x4000;
    const UBOOL bLinkSelected = IsSelectedActor(Link);
    FVector previous{};
    for (INT i = 0; i < Link->Slots.Num(); i++) {
        if (!bLinkSelected && !OverlapsSelectedSlot(Link, i))
            continue;
        const FVector location = Link->GetSlotLocation(i);
        const FRotator rotation = Link->GetSlotRotation(i);
        CoverArrows.AddItem({location, location + MatrixRow(MakeRotationMatrix(rotation), 0) * DirectionLength, Green});
        AddSlotMeshes(component, Link, i,
                      MakeRotationTranslationMatrix(rotation + FRotator{0, QuarterTurn, 0}, location + component->LocationOffset));
        if (i > 0)
            CoverLines.AddItem({previous, location, Red});
        else if (Link->bLooped)
            CoverLines.AddItem({SlotOrLinkLocation(Link, Link->Slots.Num() - 1), location, Red});
        if (Link->Slots(i).bSelected)
            AddFireLinks(Link, i);
        CoverDashedLines.AddItem({Link->Location, location, Blue, DashSize});
        previous = location;
    }
}

// 824cafe8: each slot can be picked by itself
HHitProxy* FCoverMeshSceneProxy::CreateHitProxies(const UPrimitiveComponent* component, TArray<TRefCountPtr<HHitProxy>>& hitProxies)
{
    for (INT i = 0; i < Meshes.Num(); i++)
        if (Meshes(i).SlotIndex != -1) {
            Meshes(i).HitProxy = new HActorComplex(Link, TEXT("Slot"), Meshes(i).SlotIndex);
            hitProxies.AddItem(Meshes(i).HitProxy);
        }
    return FDebugRenderSceneProxy::CreateHitProxies(component, hitProxies);
}

// 824cb128
void FCoverMeshSceneProxy::DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup)
{
    constexpr FLOAT ArrowSize = 8.f;
    if (view->Family->ShowFlags & SHOW_Paths)
        FDebugRenderSceneProxy::DrawDynamicElements(pdi, view, depthPriorityGroup);
    for (INT i = 0; i < CoverLines.Num(); i++)
        pdi->DrawLine(CoverLines(i).Start, CoverLines(i).End, MakeLinearColor(CoverLines(i).Color), SDPG_World);
    for (INT i = 0; i < CoverArrows.Num(); i++)
        DrawLineArrow(pdi, CoverArrows(i).Start, CoverArrows(i).End, CoverArrows(i).Color, ArrowSize);
    for (INT i = 0; i < CoverDashedLines.Num(); i++) {
        const FDashedLine& line = CoverDashedLines(i);
        DrawDashedLine(pdi, line.Start, line.End, line.Color, line.DashSize, SDPG_World);
    }
    for (INT i = 0; i < Meshes.Num(); i++) {
        const FMeshInfo& info = Meshes(i);
        const FStaticMeshRenderData& lod = info.Mesh->LODModels(0);
        pdi->SetHitProxy(info.HitProxy);
        for (INT j = 0; j < lod.Elements.Num(); j++) {
            const FStaticMeshElement& element = lod.Elements(j);
            FMeshElement mesh;
            mesh.IndexBuffer = &lod.IndexBuffer;
            mesh.VertexFactory = &lod.VertexFactory;
            mesh.MaterialInstance = element.Material->GetInstance(info.bSelected);
            mesh.LocalToWorld = info.LocalToWorld;
            mesh.WorldToLocal = MatrixInverse(info.LocalToWorld);
            mesh.PreviousLocalToWorld = info.LocalToWorld;
            mesh.FirstIndex = element.FirstIndex;
            mesh.NumPrimitives = element.NumTriangles;
            mesh.MinVertexIndex = element.MinVertexIndex;
            mesh.MaxVertexIndex = element.MaxVertexIndex;
            mesh.CastShadow = 0;
            mesh.ReverseCulling = MatrixDeterminant(info.LocalToWorld) < 0.f;
            mesh.DepthPriorityGroup = SDPG_World;
            pdi->DrawMesh(mesh);
        }
    }
}

} // namespace

// 824cb958
FPrimitiveSceneProxy* UCoverMeshComponent::CreateSceneProxy() { return new FCoverMeshSceneProxy(this); }
// 824cb638: around the link, its slots and all they can fire at
void UCoverMeshComponent::UpdateBounds()
{
    Super::UpdateBounds();
    ACoverLink* const link = Cast<ACoverLink>(Owner);
    if (!link)
        return;
    const auto around = [](const FVector& center, FLOAT size) {
        const FVector extent = MakeVector(size, size, size);
        FBox box{};
        AddPoint(box, center - extent);
        AddPoint(box, center + extent);
        return box;
    };
    FBox box = around(link->Location, link->AlignDist);
    for (INT i = 0; i < link->Slots.Num(); i++) {
        AddBox(box, around(link->GetSlotLocation(i), link->StandHeight));
        const TArray<FFireLink>& fireLinks = link->Slots(i).FireLinks;
        for (INT j = 0; j < fireLinks.Num(); j++)
            if (ACoverLink* const target = Cast<ACoverLink>(fireLinks(j).TargetLink.Nav))
                AddPoint(box, SlotOrLinkLocation(target, fireLinks(j).TargetSlotIdx));
    }
    Bounds = UnionBounds(Bounds, BoxBounds(box));
}
