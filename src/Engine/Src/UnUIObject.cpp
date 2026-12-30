// what a widget and a scene do differently from their base.
#include "EngineNames.h"
#include "UnGeomTests.h"
#include "UnKeyNames.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnUI.h"

// asks for the widget and all its style subscribers
static UObject* const AllResolvers = reinterpret_cast<UObject*>(static_cast<intptr_t>(-1));

// 821723c8
UUIScreenObject* UUIObject::GetParent() const
{
    if (Owner)
        return Owner;
    return OwnerScene;
}

// 821723e0
UUIObject* UUIObject::GetOwner() const { return Owner; }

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
    CreateWidgetID();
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
    ResolveStyles(1);
    UUIScreenObject::NotifyActiveSkinChanged();
}

// 822d32f8
UBOOL UUIObject::ReplaceActiveState(UUIState* state)
{
    const UBOOL replaced = UUIScreenObject::ReplaceActiveState(state);
    if (replaced)
        ResolveStyles(0);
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

// 822d0428: the tags from the scene down to this widget with dots between
FString UUIObject::GetWidgetPathName()
{
    FString path;
    if (UUIScreenObject* const parent = GetParent())
        path = parent->GetWidgetPathName() + TEXT(".");
    path += *WidgetTag.ToString();
    return path;
}

// 822d0518: templates have no id
void UUIObject::CreateWidgetID()
{
    if (WidgetID.A || WidgetID.B || WidgetID.C || WidgetID.D)
        return;
    for (const UObject* object = this; object; object = object->Outer)
        if (object->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
            return;
    MarkPackageDirty();
    static_cast<FGuid&>(WidgetID) = appCreateGuid();
}

static FMatrix MakeTranslation(FLOAT x, FLOAT y, FLOAT z)
{
    FMatrix m = MatrixIdentity;
    MatrixRow(m, 3) = MakeVector(x, y, z);
    return m;
}

// 822d0688
FMatrix UUIObject::GenerateTransformMatrix() const
{
    const FLOAT left = RenderBounds[UIFACE_Left];
    const FLOAT top = RenderBounds[UIFACE_Top];
    return MakeTranslation(-left, -top, -0.f) * Rotation.TransformMatrix * MakeTranslation(left, top, 0.f);
}

// 822d08f8
FMatrix UUIObject::GetTransformMatrix() const
{
    TArray<const UUIObject*> owners;
    for (const UUIObject* owner = GetOwner(); owner; owner = owner->GetOwner())
        owners.AddItem(owner);
    FMatrix transform = MatrixIdentity;
    for (INT i = owners.Num() - 1; i >= 0; i--)
        transform = transform * owners(i)->GenerateTransformMatrix();
    return transform * GenerateTransformMatrix();
}

// 822d05c0
UBOOL UUIObject::ContainsPoint(const FVector2D& point)
{
    const FMatrix transform = GetTransformMatrix();
    const FVector local = InverseTransformNormal(
        transform, MakeVector(point.X - transform.WPlane.X, point.Y - transform.WPlane.Y, -transform.WPlane.Z));
    return !(local.X < RenderBounds[UIFACE_Left] || RenderBounds[UIFACE_Right] < local.X || local.Y < RenderBounds[UIFACE_Top] ||
             RenderBounds[UIFACE_Bottom] < local.Y);
}

// 822d0d70: the point the widget turns around, in pixels from its left top corner
FVector UUIObject::GetAnchorPosition()
{
    const FLOAT width = RenderBounds[UIFACE_Right] - RenderBounds[UIFACE_Left];
    const FLOAT height = RenderBounds[UIFACE_Bottom] - RenderBounds[UIFACE_Top];
    FVector anchor = MakeVector(0.f, 0.f, 0.f);
    switch (Rotation.AnchorType) {
    case RA_Absolute: {
        FLOAT base, scale;
        GetFaceBase(this, UIFACE_Left, Rotation.Anchor.ScaleType[0], base, scale, 1);
        const FLOAT x = scale * Rotation.Anchor.Value[0] + base;
        GetFaceBase(this, UIFACE_Left, EVALPOS_PixelOwner, base, scale, 1);
        anchor.X = (x - base) / scale;
        GetFaceBase(this, UIFACE_Top, Rotation.Anchor.ScaleType[1], base, scale, 1);
        const FLOAT y = Rotation.Anchor.Value[1] * scale + base;
        GetFaceBase(this, UIFACE_Top, EVALPOS_PixelOwner, base, scale, 1);
        anchor.Y = (y - base) / scale;
        break;
    }
    case RA_UpperRight:
        anchor.X = width;
        break;
    case RA_LowerLeft:
        anchor.Y = height;
        break;
    case RA_LowerRight:
        anchor.X = width;
        anchor.Y = height;
        break;
    case RA_Center:
        anchor.X = width * 0.5f;
        anchor.Y = height * 0.5f;
        break;
    default:
        break;
    }
    return anchor;
}

static FMatrix MakeAnchoredRotation(const FRotator& rotation, const FVector& anchor)
{
    return MakeTranslation(-anchor.X, -anchor.Y, -0.f) * MakeRotationMatrix(rotation) * MakeTranslation(anchor.X, anchor.Y, 0.f);
}

// 822d0f38: turns the widget further by its rotation and finds the angle it has then
void UUIObject::UpdateWidgetRotation()
{
    Rotation.TransformMatrix = Rotation.TransformMatrix * MakeAnchoredRotation(Rotation.Rotation, GetAnchorPosition());
    Rotation.RotationAmount = static_cast<FLOAT>(VectorRotation(MatrixRow(Rotation.TransformMatrix, 0)).Yaw) * 0.005493248f;
    if (Rotation.RotationAmount < 0.f)
        Rotation.RotationAmount += 360.f;
}

// 822d1380
void UUIObject::SetWidgetRotation()
{
    Rotation.TransformMatrix = MakeAnchoredRotation(Rotation.Rotation, GetAnchorPosition());
}

// 822d17f0
void UUIObject::NotifyValueChanged(INT playerIndex)
{
    if (!IsDelegateSet(__OnValueChanged__Delegate))
        return;
    struct {
        UUIObject* Sender;
        INT PlayerIndex;
    } parms = { this, playerIndex == -1 ? GetBestPlayerIndex() : playerIndex };
    ProcessDelegate(ENGINE_OnValueChanged, &__OnValueChanged__Delegate, &parms);
}

// 822d1868
void UUIObject::Initialize(UUIScene* scene, UUIObject* owner)
{
    // a face docked to the scene had no target of its own in old packages
    if (GetLinkerVersion() < 0x12f)
        for (INT face = 0; face < UIFACE_MAX; face++)
            if (DockTargets.TargetFace[face] != UIFACE_MAX && !DockTargets.TargetWidget[face])
                DockTargets.TargetWidget[face] = this;
    DockTargets.OwnerWidget = this;
    CreateWidgetID();
    Owner = owner;
    OwnerScene = scene;
    if (!bInitialized) {
        CreateDefaultStates();
        UUIScreenObject::Initialize(scene, owner);
        bInitialized = 1;
    }
    for (INT i = 0; i < Children.Num(); i++) {
        UUIObject* const child = Children(i);
        child->InitializePlayerTracking();
        if (PlayerInputMask != 0xff) {
            struct {
                BYTE NewInputMask;
                UBOOL bRecurse; // (a bit field would share the byte's word, the script has it at 4)
            } parms = { PlayerInputMask, 1 };
            child->ProcessEvent(child->FindFunctionChecked(ENGINE_SetInputMask), &parms);
        }
        child->Initialize(OwnerScene, this);
        child->ProcessEvent(child->FindFunctionChecked(ENGINE_PostInitialize), nullptr);
    }
}

// 822d1b08
UBOOL UUIObject::SetDockTarget(BYTE sourceFace, UUIScreenObject* target, BYTE targetFace, FLOAT padding)
{
    if (!IsDockable() || target == this)
        return 0;
    if (const UUIObject* const widget = Cast<UUIObject>(target))
        if (widget->DockTargets.GetDockTarget(targetFace) == this && widget->DockTargets.GetDockTargetFace(targetFace) == sourceFace)
            return 0;
    Modify(0);
    if (sourceFace != UIFACE_MAX) {
        DockTargets.SetDockTarget(sourceFace, target, targetFace);
        DockTargets.DockPadding[sourceFace] = padding;
    }
    RequestSceneUpdate(1, 1, 0, 0);
    return 1;
}

// 822d1c50. the result only counts for the widget's own faces: a child that succeeds makes it 0.
UBOOL UUIObject::AddDockingNodes(TArray<FUIDockingNode>& dockingStack)
{
    UBOOL result = 1;
    for (BYTE face = 0; face < UIFACE_MAX; face++) {
        if (!AddDockingNode(dockingStack, face))
            result = 0;
        DockTargets.bResolved[face] = 0;
    }
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i)->AddDockingNodes(dockingStack))
            result = 0;
    return result;
}

static BYTE OppositeFace(BYTE face) { return face < UIFACE_MAX ? (face + 2) % 4 : static_cast<BYTE>(UIFACE_MAX); }

// 822d1d00: adds the face after the one its place depends on. 0 when faces depend on each other in a ring.
UBOOL UUIObject::AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face)
{
    for (INT i = 0; i < dockingStack.Num(); i++)
        if (dockingStack(i).Widget == this && dockingStack(i).Face == face)
            return 1;
    if (DockTargets.bLinking[face]) {
        if (GIsGame) {
            UUIScene* const scene = GetScene();
            scene->ProcessEvent(scene->FindFunctionChecked(ENGINE_LogDockingStack), nullptr);
        }
        return 0;
    }

    UBOOL result = 1;
    DockTargets.bLinking[face] = 1;
    if (UUIObject* const target = DockTargets.GetDockTarget(face)) {
        result = target->AddDockingNode(dockingStack, DockTargets.GetDockTargetFace(face)) != 0;
    } else if (!DockTargets.TargetWidget[face]) {
        // the right and bottom follow the left and top. those follow only an opposite face that is docked.
        const BYTE opposite = OppositeFace(face);
        if (face == UIFACE_Right || face == UIFACE_Bottom || DockTargets.TargetWidget[opposite])
            result = AddDockingNode(dockingStack, opposite) != 0;
    }
    dockingStack.AddItem({ this, face });
    DockTargets.bLinking[face] = 0;
    return result;
}

// 822d1f70
void UUIObject::ResolveFacePosition(BYTE face) { DockTargets.ResolveFacePosition(this, face); }

// 822d1fd0
void UUIObject::SetDataStoreMarkup(const FString& newMarkup)
{
    if (void* const subscriber = GetInterfaceAddress(UUIDataStoreSubscriber::StaticClass()))
        static_cast<IUIDataStoreSubscriber*>(subscriber)->SetDataStoreBinding(newMarkup, -1);
}

// 822d2038
UBOOL UUIObject::SetWidgetStyle(UUIStyle* style, FName styleProperty)
{
    TArray<UObject*> resolvers;
    resolvers.AddItem(this);
    for (INT i = 0; i < StyleSubscribers.Num(); i++)
        if (StyleSubscribers(i).Object && StyleSubscribers(i).Interface)
            resolvers.AddItem(StyleSubscribers(i).Object);

    UBOOL changed = 0;
    for (INT i = 0; i < resolvers.Num(); i++) {
        TMap<FName, FUIStyleReference*> references;
        GetStyleReferences(references, styleProperty, resolvers(i));
        TArray<FUIStyleReference*> found;
        references.MultiFind(styleProperty, found);
        for (INT j = found.Num() - 1; j >= 0; j--) {
            FUIStyleReference* const reference = found(j);
            if (!style) {
                changed = reference->SetStyle(nullptr) || changed;
                continue;
            }
            if (!style->StyleID.A && !style->StyleID.B && !style->StyleID.C && !style->StyleID.D)
                continue;
            changed = reference->SetStyle(style) || changed;
            if (PrivateFlags & PRIVATE_ManagedStyle)
                reference->AssignedStyleID = {};
            else
                resolvers(i)->Modify(changed);
        }
    }
    return changed;
}

// 822d23e0
UBOOL UUIObject::ResolveStyles(UBOOL bClearExisting, FName styleProperty)
{
    UBOOL resolved = 0;
    UUISkin* const skin = OwnerScene->SceneClient->ActiveSkin;
    const UBOOL managed = (PrivateFlags & PRIVATE_ManagedStyle) != 0;
    TMap<FName, FUIStyleReference*> references;
    GetStyleReferences(references, styleProperty, nullptr);
    if (bClearExisting == 1 && !managed)
        for (INT i = 0; i < references.Num(); i++)
            references.Pairs(i).Value->ResolvedStyle = nullptr;

    TArray<FName> properties;
    for (INT i = 0; i < references.Num(); i++)
        properties.AddUniqueItem(references.Pairs(i).Key);
    for (INT i = 0; i < properties.Num(); i++) {
        TArray<FUIStyleReference*> found;
        references.MultiFind(properties(i), found);
        INT arrayIndex = 0;
        for (INT j = found.Num() - 1; j >= 0; j--, arrayIndex++) {
            FUIStyleReference* const reference = found(j);
            UUIStyle* const previous = reference->ResolvedStyle;
            if (!managed && skin && (!previous || previous->Outer != skin))
                reference->ResolveStyle(skin);
            OnStyleResolved(reference->ResolvedStyle, properties(i), arrayIndex, reference->ResolvedStyle != previous);
            resolved = 1;
        }
    }
    for (INT i = 0; i < StyleSubscribers.Num(); i++)
        if (StyleSubscribers(i).Object && StyleSubscribers(i).Interface)
            resolved = static_cast<IUIStyleResolver*>(StyleSubscribers(i).Interface)->NotifyResolveStyle(skin, bClearExisting, nullptr, styleProperty) || resolved;
    return resolved;
}

// 822d2770
void UUIObject::ToggleStyleDirtiness(UBOOL bDirty, UUIState* state)
{
    TMap<FName, FUIStyleReference*> references;
    GetStyleReferences(references, NAME_None, AllResolvers);
    if (!state)
        for (INT i = StateStack.Num() - 1; i >= 0 && !state; i--)
            state = StateStack(i);
    for (INT i = 0; i < references.Num(); i++) {
        const UUIStyle* const style = references.Pairs(i).Value->ResolvedStyle;
        UUIStyle_Data* const data = state && style ? style->GetStyleForState(state) : nullptr;
        data->SetDirtiness(bDirty);
    }
}

// 822d2928
UBOOL UUIObject::UsesStyle(UUIStyle* style)
{
    TMap<FName, FUIStyleReference*> references;
    GetStyleReferences(references, NAME_None, AllResolvers);
    for (INT i = 0; i < references.Num(); i++) {
        const FUIStyleReference* const reference = references.Pairs(i).Value;
        const UUIStyle* used = reference->ResolvedStyle;
        if (!used)
            used = reference->FindStyle(static_cast<UUISkin*>(style->Outer));
        if (used && used->IsReferencingStyle(style))
            return 1;
    }
    return 0;
}

// 822d2a90: the references of the widget, of one of its subscribers or of all of them, by the name of their property
void UUIObject::GetStyleReferences(TMap<FName, FUIStyleReference*>& references, FName styleProperty, UObject* resolver)
{
    TArray<UObject*> resolvers;
    if (!resolver) {
        resolvers.AddItem(this);
    } else if (resolver == AllResolvers) {
        resolvers.AddItem(this);
        for (INT i = 0; i < StyleSubscribers.Num(); i++)
            if (StyleSubscribers(i).Object && StyleSubscribers(i).Interface)
                resolvers.AddUniqueItem(StyleSubscribers(i).Object);
    } else {
        resolvers.AddItem(resolver);
    }

    for (INT i = 0; i < resolvers.Num(); i++) {
        BYTE* const object = reinterpret_cast<BYTE*>(resolvers(i));
        TArray<UProperty*> properties;
        GetStyleReferenceProperties(properties, resolvers(i));
        for (INT j = 0; j < properties.Num(); j++) {
            UProperty* const property = properties(j);
            if (styleProperty != NAME_None && property->GetFName() != styleProperty)
                continue;
            BYTE* const data = object + property->Offset;
            if (property->IsA(UStructProperty::StaticClass())) {
                for (INT k = 0; k < property->ArrayDim; k++)
                    references.AddPair(property->GetFName(), reinterpret_cast<FUIStyleReference*>(data + property->ElementSize * k));
            } else {
                const INT size = Cast<UArrayProperty>(property)->Inner->ElementSize;
                TArray<BYTE>& array = *reinterpret_cast<TArray<BYTE>*>(data);
                for (INT k = 0; k < array.Num(); k++)
                    references.AddPair(property->GetFName(), reinterpret_cast<FUIStyleReference*>(&array(0) + size * k));
            }
        }
    }
}

// 822d2e20: the properties that are a style reference or an array of them. const and native ones do not count.
void UUIObject::GetStyleReferenceProperties(TArray<UProperty*>& properties, UObject* resolver)
{
    static const FName styleReference(TEXT("UIStyleReference"));
    TArray<UClass*> classes;
    if (!resolver) {
        classes.AddItem(Class);
    } else if (resolver == AllResolvers) {
        classes.AddItem(Class);
        for (INT i = 0; i < StyleSubscribers.Num(); i++)
            if (StyleSubscribers(i).Object && StyleSubscribers(i).Interface)
                classes.AddUniqueItem(StyleSubscribers(i).Object->Class);
    } else {
        classes.AddItem(resolver->Class);
    }
    for (INT i = 0; i < classes.Num(); i++)
        for (UProperty* property = classes(i)->PropertyLink; property; property = property->PropertyLinkNext) {
            if (property->PropertyFlags & 0x20001000)
                continue;
            const UStructProperty* reference = Cast<UStructProperty>(property);
            if (!reference)
                if (const UArrayProperty* const array = Cast<UArrayProperty>(property))
                    reference = Cast<UStructProperty>(array->Inner);
            if (reference && reference->Struct->GetFName() == styleReference)
                properties.AddUniqueItem(property);
        }
}

// 822d30a0
void UUIObject::PostEditChange(UProperty* property)
{
    if (property && property->GetFName() == FName(TEXT("RotationAmount"))) {
        Rotation.Rotation.Yaw = static_cast<INT>(Rotation.RotationAmount * 182.0444f);
        UpdateWidgetRotation();
        RequestSceneUpdate(0, 1, 0, 0);
    }
    UObject::PostEditChange(property);
}

// 822d31a8
void UUIObject::PostRename()
{
    if (WidgetTag == GetFName())
        return;
    WidgetTag = GetFName();
    MarkPackageDirty();
}

// 822d3290
UBOOL UUIObject::ActivateState(UUIState* stateToActivate, INT playerIndex)
{
    const UBOOL activated = UUIScreenObject::ActivateState(stateToActivate, playerIndex);
    if (activated)
        ResolveStyles(0);
    return activated;
}

// 822d3358
UBOOL UUIObject::DeactivateState(UUIState* stateToRemove, INT playerIndex)
{
    const UBOOL deactivated = UUIScreenObject::DeactivateState(stateToRemove, playerIndex);
    if (deactivated)
        ResolveStyles(0);
    return deactivated;
}

namespace {

// a widget that can be moved to, with its rectangle on the screen
struct FNavigationCandidate {
    UUIObject* Widget;
    FVector LeftTop;
    FVector RightBottom;

    explicit FNavigationCandidate(UUIObject* widget)
        : Widget(widget), LeftTop(MakeVector(widget->RenderBounds[UIFACE_Left], widget->RenderBounds[UIFACE_Top], 0.f)),
          RightBottom(MakeVector(widget->RenderBounds[UIFACE_Right], widget->RenderBounds[UIFACE_Bottom], 0.f))
    {
    }

    // 822d33c0: the ends of the edge at a face
    void GetEdge(BYTE face, FVector& start, FVector& end) const
    {
        start = LeftTop;
        end = RightBottom;
        switch (face) {
        case UIFACE_Left:
            end.X = LeftTop.X;
            break;
        case UIFACE_Top:
            end.Y = LeftTop.Y;
            break;
        case UIFACE_Right:
            start.X = RightBottom.X;
            break;
        case UIFACE_Bottom:
            start.Y = RightBottom.Y;
            break;
        default:
            break;
        }
    }

    // whether the other one lies wholly on that side of this one
    UBOOL IsBeyond(BYTE face, const FNavigationCandidate& other) const
    {
        switch (face) {
        case UIFACE_Left:
            return other.RightBottom.X <= LeftTop.X;
        case UIFACE_Top:
            return other.RightBottom.Y <= LeftTop.Y;
        case UIFACE_Right:
            return RightBottom.X <= other.LeftTop.X;
        default:
            return RightBottom.Y <= other.LeftTop.Y;
        }
    }
};

UBOOL CanBeTarget(const UUIObject* widget) { return !widget || !(widget->PrivateFlags & PRIVATE_NotFocusable); }

} // namespace

// 822d3458: each face leads to the nearest sibling on that side
void UUIObject::RebuildAutomaticNavigationLinks()
{
    UUIScreenObject* const parent = GetParent();
    if (!parent || !CanAcceptFocus(0))
        return;
    UBOOL allForced = 1;
    for (const UUIObject* forced : NavigationTargets.ForcedNavigationTarget)
        allForced = allForced && forced;
    if (allForced)
        return;

    const FNavigationCandidate self(this);
    const TArray<UUIObject*> siblings = parent->Children;
    TArray<FNavigationCandidate*> candidates;
    for (INT i = 0; i < siblings.Num(); i++)
        if (siblings(i) != this && siblings(i)->CanAcceptFocus(0))
            candidates.AddItem(new FNavigationCandidate(siblings(i)));

    for (BYTE face = 0; face < UIFACE_MAX; face++) {
        UUIObject* target = NavigationTargets.ForcedNavigationTarget[face];
        if (!target) {
            FVector start, end;
            self.GetEdge(face, start, end);
            FLOAT nearest = 3.4028235e38f;
            for (INT i = 0; i < candidates.Num(); i++) {
                const FNavigationCandidate& candidate = *candidates(i);
                if (!self.IsBeyond(face, candidate))
                    continue;
                FVector otherStart, otherEnd, own, other;
                candidate.GetEdge(OppositeFace(face), otherStart, otherEnd);
                SegmentDistToSegment(start, end, otherStart, otherEnd, own, other);
                const FLOAT distance = std::sqrt((other.X - own.X) * (other.X - own.X) + (other.Y - own.Y) * (other.Y - own.Y));
                if (distance < nearest) {
                    target = candidate.Widget;
                    nearest = distance;
                }
            }
        }
        if (CanBeTarget(target))
            NavigationTargets.NavigationTarget[face] = target;
    }
    for (INT i = 0; i < candidates.Num(); i++)
        delete candidates(i);
}

// 822d3948
UBOOL UUIObject::SetNavigationTarget(BYTE face, UUIObject* target)
{
    if (!IsValidNavigationTarget(face, target))
        return 0;
    if (face != UIFACE_MAX && CanBeTarget(target)) {
        const UBOOL changed = NavigationTargets.NavigationTarget[face] != target;
        NavigationTargets.NavigationTarget[face] = target;
        if (changed)
            RequestSceneUpdate(0, 0, 1, 0);
    }
    return 1;
}

// sets the four targets. 1 when one of them is new.
static UBOOL SetTargets(UUIObject* (&targets)[4], UUIObject* const (&values)[4])
{
    UBOOL changed = 0;
    for (INT face = 0; face < 4; face++) {
        changed = changed || targets[face] != values[face];
        targets[face] = values[face];
    }
    return changed;
}

// 822d3a00
UBOOL UUIObject::SetNavigationTargets(UUIObject* left, UUIObject* top, UUIObject* right, UUIObject* bottom)
{
    if (IsValidNavigationTarget(UIFACE_Left, left) && IsValidNavigationTarget(UIFACE_Top, top) &&
        IsValidNavigationTarget(UIFACE_Right, right) && IsValidNavigationTarget(UIFACE_Bottom, bottom))
        if (SetTargets(NavigationTargets.NavigationTarget, { left, top, right, bottom }))
            RequestSceneUpdate(0, 0, 1, 0);
    return 1;
}

// 822d3b30
UBOOL UUIObject::SetForcedNavigationTarget(BYTE face, UUIObject* target, UBOOL bIsNullOverride)
{
    if (!IsValidNavigationTarget(face, target))
        return 0;
    Modify(0);
    if (face != UIFACE_MAX) {
        const UBOOL nullOverride = target ? 0 : bIsNullOverride;
        const UBOOL changed = NavigationTargets.ForcedNavigationTarget[face] != target || NavigationTargets.bNullOverride[face] != nullOverride;
        NavigationTargets.ForcedNavigationTarget[face] = target;
        NavigationTargets.bNullOverride[face] = static_cast<BYTE>(nullOverride);
        if (changed)
            RequestSceneUpdate(0, 0, 1, 0);
    }
    return 1;
}

// 822d3c18
UBOOL UUIObject::SetForcedNavigationTargets(UUIObject* left, UUIObject* top, UUIObject* right, UUIObject* bottom)
{
    if (!IsValidNavigationTarget(UIFACE_Left, left) || !IsValidNavigationTarget(UIFACE_Top, top) ||
        !IsValidNavigationTarget(UIFACE_Right, right) || !IsValidNavigationTarget(UIFACE_Bottom, bottom))
        return 0;
    Modify(0);
    if (SetTargets(NavigationTargets.ForcedNavigationTarget, { left, top, right, bottom }))
        RequestSceneUpdate(0, 0, 1, 0);
    return 1;
}

// 822d3d70
UBOOL UUIObject::IsValidNavigationTarget(BYTE face, UUIObject* target) const { return face != UIFACE_MAX && target != this; }

// 822d3d90
UBOOL UUIObject::CanAcceptFocus(INT playerIndex)
{
    return PrivateFlags & PRIVATE_NotFocusable ? 0 : UUIScreenObject::CanAcceptFocus(playerIndex);
}

// where a right or bottom face of the type is measured from and what its value is multiplied with
static void GetFarFaceBase(UUIObject* widget, BYTE nearFace, FLOAT& base, FLOAT& scale)
{
    base = 0.f;
    scale = 1.f;
    const BYTE type = widget->Position.ScaleType[nearFace + 2];
    UUIScreenObject* container = nullptr;
    switch (type) {
    case EVALPOS_PixelOwner:
    case EVALPOS_PercentageOwner:
        container = widget->GetParent();
        if (container)
            break;
        [[fallthrough]];
    case EVALPOS_PixelScene:
    case EVALPOS_PercentageScene:
        container = widget->GetScene();
        if (container != widget)
            break;
        [[fallthrough]];
    case EVALPOS_PercentageViewport: {
        FVector2D size;
        if (widget->GetViewportSize(size))
            scale = nearFace == UIFACE_Left ? size.X : size.Y;
        else
            scale = nearFace == UIFACE_Left ? 800.f : 600.f;
        return;
    }
    default:
        return;
    }
    if (!container)
        return;
    FLOAT nearBase, nearScale;
    GetFaceBase(widget, nearFace, widget->Position.ScaleType[nearFace], nearBase, nearScale, 0);
    base = widget->Position.Value[nearFace] * nearScale + nearBase;
    if (type != EVALPOS_PixelOwner && type != EVALPOS_PixelScene)
        scale = GetFaceExtent(container->Position, container, nearFace == UIFACE_Top, EVALPOS_PixelViewport);
}

// left top, right top, left bottom, right bottom
void UUIObject::GetCorners(FVector2D (&corners)[4])
{
    const FMatrix transform = Owner ? GetTransformMatrix() : GenerateTransformMatrix();
    FVector2D origin;
    if (!GetViewportOrigin(origin))
        origin.X = origin.Y = 0.f;
    FLOAT base, scale;
    GetFaceBase(this, UIFACE_Left, Position.ScaleType[UIFACE_Left], base, scale, 0);
    const FLOAT left = Position.Value[UIFACE_Left] * scale + base + origin.X;
    GetFaceBase(this, UIFACE_Top, Position.ScaleType[UIFACE_Top], base, scale, 0);
    const FLOAT top = Position.Value[UIFACE_Top] * scale + base + origin.Y;
    GetFarFaceBase(this, UIFACE_Left, base, scale);
    const FLOAT right = Position.Value[UIFACE_Right] * scale + base + origin.X;
    GetFarFaceBase(this, UIFACE_Top, base, scale);
    const FLOAT bottom = Position.Value[UIFACE_Bottom] * scale + base + origin.Y;
    for (INT i = 0; i < 4; i++) {
        const FVector corner = TransformPoint(transform, MakeVector(i & 1 ? right : left, i & 2 ? bottom : top, 0.f));
        corners[i].X = corner.X;
        corners[i].Y = corner.Y;
    }
}

static UBOOL IsIdentity(const FMatrix& m)
{
    const FLOAT* const a = &m.XPlane.X;
    const FLOAT* const b = &MatrixIdentity.XPlane.X;
    for (INT i = 0; i < 16; i++)
        if (a[i] != b[i])
            return 0;
    return 1;
}

static FLOAT Smallest(FLOAT a, FLOAT b, FLOAT c, FLOAT d)
{
    const FLOAT ab = a - b < 0.f ? a : b;
    const FLOAT cd = c - d < 0.f ? c : d;
    return cd < ab ? cd : ab;
}
static FLOAT Largest(FLOAT a, FLOAT b, FLOAT c, FLOAT d)
{
    const FLOAT ab = a - b < 0.f ? b : a;
    const FLOAT cd = c - d < 0.f ? d : c;
    return ab < cd ? cd : ab;
}

// 822d3db0
void UUIObject::GetPositionExtents(FLOAT& minX, FLOAT& maxX, FLOAT& minY, FLOAT& maxY, UBOOL rotated)
{
    if (!rotated || IsIdentity(Owner ? GetTransformMatrix() : GenerateTransformMatrix())) {
        minX = RenderBounds[UIFACE_Left];
        maxX = RenderBounds[UIFACE_Right];
        minY = RenderBounds[UIFACE_Top];
        maxY = RenderBounds[UIFACE_Bottom];
        return;
    }
    FVector2D c[4];
    GetCorners(c);
    minX = Smallest(c[0].X, c[1].X, c[2].X, c[3].X);
    maxX = Largest(c[0].X, c[1].X, c[2].X, c[3].X);
    minY = Smallest(c[0].Y, c[1].Y, c[2].Y, c[3].Y);
    maxY = Largest(c[0].Y, c[1].Y, c[2].Y, c[3].Y);
}

// 822d42a0
FLOAT UUIObject::GetPositionExtent(BYTE face)
{
    if (IsIdentity(Owner ? GetTransformMatrix() : GenerateTransformMatrix()))
        return RenderBounds[face];
    FVector2D c[4];
    GetCorners(c);
    switch (face) {
    case UIFACE_Left:
        return Smallest(c[0].X, c[1].X, c[2].X, c[3].X);
    case UIFACE_Top:
        return Smallest(c[0].Y, c[1].Y, c[2].Y, c[3].Y);
    case UIFACE_Right:
        return Largest(c[0].X, c[1].X, c[2].X, c[3].X);
    case UIFACE_Bottom:
        return Largest(c[0].Y, c[1].Y, c[2].Y, c[3].Y);
    default:
        return 0.f;
    }
}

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
