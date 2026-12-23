// the part of a primitive that the rendering thread keeps: who sees it, from how far and in which layer.
#include "UnParticleRender.h"

constexpr FLOAT MaxCullDistance = 524288.f;

static BYTE GetValidDepthPriorityGroup(BYTE group) { return group <= SDPG_UnrealEdForeground ? group : static_cast<BYTE>(SDPG_World); }

// 823fca80
FPrimitiveSceneProxy::FPrimitiveSceneProxy(const UPrimitiveComponent* component)
    : bHiddenGame(component->HiddenGame), bHiddenEditor(component->HiddenEditor), bIsNavigationPoint(0),
      bOnlyOwnerSee(component->bOnlyOwnerSee), bOwnerNoSee(component->bOwnerNoSee), bMovable(0),
      bUseViewOwnerDepthPriorityGroup(component->bUseViewOwnerDepthPriorityGroup),
      DepthPriorityGroup(GetValidDepthPriorityGroup(component->DepthPriorityGroup & 7)),
      ViewOwnerDepthPriorityGroup(GetValidDepthPriorityGroup(component->ViewOwnerDepthPriorityGroup & 7)),
      CullDistance(component->CullDistance > 0.f ? component->CullDistance : MaxCullDistance)
{
    if (const AActor* owner = component->Owner) {
        bHiddenGame |= owner->bHidden;
        bHiddenEditor |= owner->bHiddenEd || owner->bHiddenEdGroup || (owner->Layer && !owner->Layer->bVisible);
        bIsNavigationPoint = owner->IsA(ANavigationPoint::StaticClass());
        bOnlyOwnerSee |= owner->bOnlyOwnerSee;
        bMovable = owner->bMovable;
        if (bOnlyOwnerSee || bOwnerNoSee || bUseViewOwnerDepthPriorityGroup)
            for (const AActor* actor = owner; actor; actor = actor->Owner)
                Owners.AddItem(actor);
    }

    Decals.Empty(component->DecalList.Num());
    for (INT i = 0; i < component->DecalList.Num(); i++)
        Decals.AddItem(new FDecalInteraction(*static_cast<const FDecalInteraction*>(component->DecalList(i))));
}

// 823fd0b8
FPrimitiveSceneProxy::~FPrimitiveSceneProxy()
{
    for (INT i = 0; i < Decals.Num(); i++)
        delete Decals(i);
}

UBOOL FPrimitiveSceneProxy::IsOwnedByViewer(const FSceneView* view) const { return Owners.FindItem(view->ViewActor) != -1; }

// 82402bf0
BYTE FPrimitiveSceneProxy::GetDepthPriorityGroup(const FSceneView* view) const
{
    return bUseViewOwnerDepthPriorityGroup && IsOwnedByViewer(view) ? ViewOwnerDepthPriorityGroup : DepthPriorityGroup;
}

// 823fd7a8
UBOOL FPrimitiveSceneProxy::IsShown(const FSceneView* view) const
{
    const QWORD showFlags = view->Family->ShowFlags;
    if (showFlags & SHOW_Editor) {
        if (bHiddenEditor || (bIsNavigationPoint && !(showFlags & SHOW_NavigationNodes)))
            return 0;
    } else {
        if (bHiddenGame || (bOnlyOwnerSee && !IsOwnedByViewer(view)) || (bOwnerNoSee && IsOwnedByViewer(view)))
            return 0;
    }

    FLOAT distanceSquared = 0.f;
    if (view->ViewOriginW > 0.f) {
        const FVector offset = PrimitiveSceneInfo->Bounds.Origin - view->ViewOrigin;
        distanceSquared = offset.X * offset.X + offset.Y * offset.Y + offset.Z * offset.Z;
    }
    return !(distanceSquared > CullDistance * CullDistance);
}
