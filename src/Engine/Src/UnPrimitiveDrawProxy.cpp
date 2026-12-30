// the part of a primitive that the rendering thread keeps: who sees it, from how far and in which layer.
#include <cstdlib>
#include "UnClass.h"
#include "UnOutputDevices.h"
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

#if defined(__vita__)
    // the passes of the groups after the world's do not reach the picture here: what the game puts into one by itself is named
    static INT told = 0;
    if (DepthPriorityGroup != SDPG_World && told < 40 && GLog) {
        told++;
        GLog->Logf(TEXT("depth group %d: %s of %s"), static_cast<INT>(DepthPriorityGroup), *component->GetName(), component->Owner ? *component->Owner->GetName() : TEXT("nobody"));
    }
#endif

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
    // the aim camera puts the player and the weapon into the foreground group, drawn after the world with passes of its own.
    // here they stay in the world's group: the same picture but for a weapon held into a wall, and no second set of passes
    // while the aim is held. EDAY_AIM_FOREGROUND=1: the disc's way
    // 2: the player and what they carry are there all the time, a test of the group's passes
    static const char* const text = std::getenv("EDAY_AIM_FOREGROUND");
    static const bool asDisc = text != nullptr, always = text && *text == '2';
    if (always && IsOwnedByViewer(view))
        return SDPG_Foreground;
    return asDisc && bUseViewOwnerDepthPriorityGroup && IsOwnedByViewer(view) ? ViewOwnerDepthPriorityGroup : DepthPriorityGroup;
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
