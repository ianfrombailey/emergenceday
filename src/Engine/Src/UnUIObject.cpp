// what a widget and a scene do differently from their base.
#include "EngineNames.h"
#include "UnKeyNames.h"
#include "UnUI.h"

// 821723c8
UUIScreenObject* UUIObject::GetParent() const
{
    if (Owner)
        return Owner;
    return OwnerScene;
}

// 821723e0
UUIObject* UUIObject::GetWidget() { return this; }

// 827e42d8
UUIScene* UUIObject::GetScene() { return OwnerScene; }

// 821723e8
FName UUIObject::GetTag() const { return WidgetTag; }

// 822d1a18
void UUIObject::RequestSceneUpdate(UBOOL bDockingStackChanged, UBOOL bPositionsChanged, UBOOL bNavLinksOutdated, UBOOL bWidgetStylesChanged)
{
    if (UUIScene* scene = GetScene())
        scene->RequestSceneUpdate(bDockingStackChanged, bPositionsChanged, bNavLinksOutdated, bWidgetStylesChanged);
}

// 822d1a78
void UUIObject::RequestFormattingUpdate()
{
    if (UUIScene* scene = GetScene())
        scene->RequestFormattingUpdate();
}

// 822d1ac0
void UUIObject::UpdateScene()
{
    if (UUIScene* scene = GetScene())
        scene->UpdateScene();
}

// 822d1618
void UUIObject::Created(UUIScreenObject* creator)
{
    InitializeStyleSubscribers();
    if (WidgetTag == NAME_None)
        WidgetTag = GetFName();
    UUIScreenObject::Created(creator);

    const FScriptDelegate& onCreate = __OnCreate__Delegate;
    if (onCreate.FunctionName != NAME_None && onCreate.Object && !onCreate.Object->IsPendingKill()) {
        struct {
            UUIObject* CreatedWidget;
            UUIScreenObject* CreatorContainer;
        } parms = { this, creator };
        ProcessDelegate(ENGINE_OnCreate, &__OnCreate__Delegate, &parms);
    }
}

// 822d16f0
void UUIObject::NotifyAddedChild(UUIScreenObject* widgetOwner, UUIObject* newChild)
{
    UUIScreenObject::NotifyAddedChild(widgetOwner, newChild);
    if (UUIScreenObject* parent = GetParent())
        parent->NotifyAddedChild(widgetOwner, newChild);
}

// 822d1748
void UUIObject::NotifyRemovedChild(UUIScreenObject* widgetOwner, UUIObject* oldChild)
{
    UUIScreenObject::NotifyRemovedChild(widgetOwner, oldChild);
    if (UUIScreenObject* parent = GetParent())
        parent->NotifyRemovedChild(widgetOwner, oldChild);
}

// 822d17a0
void UUIObject::NotifyActiveSkinChanged()
{
    ResolveStyles(1, nullptr);
    UUIScreenObject::NotifyActiveSkinChanged();
}

// 822d32f8
UBOOL UUIObject::ReplaceActiveState(UUIState* state)
{
    const UBOOL replaced = UUIScreenObject::ReplaceActiveState(state);
    if (replaced)
        ResolveStyles(0, nullptr);
    return replaced;
}

// 822d1f80
INT UUIObject::NumResolvedFaces()
{
    INT count = 0;
    for (BYTE resolved : DockTargets.bResolved)
        count += resolved != 0;
    return count;
}

// 82172400
UBOOL UUIObject::IsFaceResolved(BYTE face) { return DockTargets.bResolved[face] != 0; }

UUIScene* UUIScene::GetScene() { return this; }

// 821726c0
FName UUIScene::GetTag() const { return SceneTag; }

// 82172738
void UUIScene::RequestSceneUpdate(UBOOL bDockingStackChanged, UBOOL bPositionsChanged, UBOOL bNavLinksOutdated, UBOOL bWidgetStylesChanged)
{
    bUpdateDockingStack = bUpdateDockingStack || bDockingStackChanged;
    bUpdateScenePositions = bUpdateScenePositions || bPositionsChanged;
    bUpdateNavigationLinks = bUpdateNavigationLinks || bNavLinksOutdated;
    bRefreshWidgetStyles = bRefreshWidgetStyles || bWidgetStylesChanged;
}

// 821727d0
void UUIScene::RequestFormattingUpdate() { bRefreshStringFormatting = 1; }

// 822ce8b8
void UUIScene::GetSupportedUIActionKeyNames(TArray<FName>& keyNames)
{
    UUIScreenObject::GetSupportedUIActionKeyNames(keyNames);
    keyNames.AddItem(UIKEY_CloseScene);
}

// 82172710
INT UUIScene::NumResolvedFaces() { return bUpdateScenePositions ? 0 : UIFACE_MAX; }

// 82172728
UBOOL UUIScene::IsFaceResolved(BYTE face) { return !bUpdateScenePositions; }
