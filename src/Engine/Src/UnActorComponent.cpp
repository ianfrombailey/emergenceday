// attaching components to actors, skeletal meshes and scenes.
#include "PortCensus.h"
#include "Decomp.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnComponentReattach.h"
#include "UnWorld.h"

// 82bbe1d4: components that are edited wait here for their attach
static TMap<UActorComponent*, FComponentReattachContext*> EditReattachContexts;

void AddBox(FBox& box, const FBox& other); // 82324778

template <class T>
static INT RemoveAllItems(TArray<T>& array, const T& item)
{
    const INT count = array.Num();
    for (INT i = 0; i < array.Num(); i++)
        if (array(i) == item)
            array.Remove(i--);
    return count - array.Num();
}

// 823b69b8: a light or a mesh with static shadows changed, so the map has to be built again
void UActorComponent::MarkLightingRequiringRebuild()
{
    const UPrimitiveComponent* primitive = Cast<UPrimitiveComponent>(this);
    const ULightComponent* light = Cast<ULightComponent>(this);
    if (!(primitive && primitive->HasStaticShadowing()) && !(light && light->HasStaticShadowing()))
        return;
    if (static_cast<UPackage*>(GetOutermost())->PackageFlags & UPackage::PKG_PlayInEditor)
        return;
    for (UObject* outer = Outer; outer; outer = outer->Outer)
        if (Cast<UWorld>(outer)) {
            GWorld->GetWorldInfo()->SetMapNeedsLightingFullyRebuilt();
            return;
        }
}

void AWorldInfo::SetMapNeedsLightingFullyRebuilt()
{
    if (bMapNeedsLightingFullyRebuilt)
        return;
    bMapNeedsLightingFullyRebuilt = 1;
    MarkPackageDirty();
}

// 823b63f8
void UActorComponent::BeginDestroy()
{
    ConditionalDetach();
    UObject::BeginDestroy();
}

// 824114a0: a component goes away with what it is in
UBOOL UActorComponent::IsPendingKill() const { return Super::IsPendingKill() || Outer->IsPendingKill(); }

// 823b6458
UBOOL UActorComponent::NeedsLoadForClient() const
{
    return Outer->NeedsLoadForClient() && !(ObjectFlags & RF_NotForClient);
}

// 823b64d0
UBOOL UActorComponent::NeedsLoadForServer() const
{
    return Outer->NeedsLoadForServer() && !(ObjectFlags & RF_NotForServer);
}

// 823b6548
void UActorComponent::PreEditChange(UProperty* property)
{
    UObject::PreEditChange(property);
    if (!bAttached)
        return;
    if (IsPendingKill())
        ConditionalDetach();
    else
        EditReattachContexts.Set(this, new FComponentReattachContext(this));
}

// 823b6618
void UActorComponent::PostEditChange(UProperty* property)
{
    if (IsPendingKill()) {
        ConditionalDetach();
    } else if (FComponentReattachContext** context = EditReattachContexts.Find(this)) {
        if (*context) {
            delete *context;
            EditReattachContexts.Remove(this);
        }
    }
    UObject::PostEditChange(property);
}

// 823b67c0
UBOOL UActorComponent::IsValidComponent() const
{
    return !IsPendingKill();
}

// 823b67f8
void UActorComponent::Attach()
{
    bAttached = 1;
    if (Owner)
        Owner->AllComponents.AddItem(this);
}

// 823b6da8
void UActorComponent::Detach()
{
    bAttached = 0;
    if (Owner)
        RemoveAllItems<UActorComponent*>(Owner->AllComponents, this);
}

// 823b6840
void UActorComponent::ConditionalAttach(void* scene, AActor* owner, const FMatrix& parentToWorld)
{
    bDirty = 0;
    DetachFromAny();
    Scene = scene;
    Owner = owner;
    SetParentToWorld(parentToWorld);
    if (IsValidComponent())
        Attach();
}

// 823b68d0
void UActorComponent::ConditionalUpdateTransform(const FMatrix& parentToWorld)
{
    bDirty = 0;
    SetParentToWorld(parentToWorld);
    if (bAttached)
        UpdateTransform();
}

// 823b6938
void UActorComponent::ConditionalUpdateTransform()
{
    if (bAttached)
        UpdateTransform();
}

// 823b6960
void UActorComponent::ConditionalDetach()
{
    if (bAttached)
        Detach();
    Scene = nullptr;
    Owner = nullptr;
}

// 823b6b30: true when the component is no longer attached
UBOOL UActorComponent::DetachFromSkeletalMesh(USkeletalMeshComponent* component)
{
    component->DetachComponent(this);
    if (!bAttached)
        return 1;
    for (INT i = 0; i < component->Attachments.Num(); i++)
        if (USkeletalMeshComponent* child = Cast<USkeletalMeshComponent>(component->Attachments(i).Component))
            if (DetachFromSkeletalMesh(child))
                return 1;
    return 0;
}

// 823b6bc8
void UActorComponent::DetachFromAny()
{
    if (!bAttached)
        return;
    if (!Owner) {
        ConditionalDetach();
        return;
    }
    Owner->DetachComponent(this);
    if (!bAttached)
        return;
    // Owner is gone as soon as a mesh lets the component go
    for (INT i = 0; i < Owner->AllComponents.Num(); i++)
        if (USkeletalMeshComponent* mesh = Cast<USkeletalMeshComponent>(Owner->AllComponents(i)))
            if (DetachFromSkeletalMesh(mesh))
                return;
}

// 823725e0
void AActor::DetachComponent(UActorComponent* component)
{
    if (component && RemoveAllItems(Components, component) > 0)
        component->ConditionalDetach();
}

// 821911e0
FMatrix AActor::LocalToWorld() const
{
    FMatrix m = MakeRotationMatrix(Rotation);
    MatrixRow(m, 0) = MatrixRow(m, 0) * (DrawScale3D.X * DrawScale);
    MatrixRow(m, 1) = MatrixRow(m, 1) * (DrawScale3D.Y * DrawScale);
    MatrixRow(m, 2) = MatrixRow(m, 2) * (DrawScale3D.Z * DrawScale);
    MatrixRow(m, 3) = Location - TransformNormal(m, PrePivot);
    return m;
}

// 823b6d70
void UWindPointSourceComponent::SetParentToWorld(const FMatrix& parentToWorld)
{
    Position = MatrixRow(parentToWorld, 3);
}

// 823b6df0
void UWindDirectionalSourceComponent::SetParentToWorld(const FMatrix& parentToWorld)
{
    Direction = SafeNormal(MatrixRow(parentToWorld, 0));
}

// 82458eb0
INT UPhysicsAsset::FindConstraintIndex(FName constraintName)
{
    for (INT i = 0; i < ConstraintSetup.Num(); i++)
        if (ConstraintSetup(i)->JointName == constraintName)
            return i;
    return -1;
}

// 823b5cb0
void AActor::ClearComponents()
{
    for (INT i = 0; i < Components.Num(); i++)
        if (Components(i))
            Components(i)->ConditionalDetach();
}

// 823b5f18
void AActor::UpdateComponents(UBOOL bCollisionUpdate)
{
    if (bCollisionUpdate) {
        if (!CollisionComponent)
            return;
        const FMatrix actorToWorld = LocalToWorld();
        if (CollisionComponent->bAttached)
            CollisionComponent->ConditionalUpdateTransform(actorToWorld);
        else
            CollisionComponent->ConditionalAttach(GWorld->Scene, this, actorToWorld);
        return;
    }
    // most actors have nothing to update in a frame
    UBOOL bAnything = 0;
    for (INT i = 0; i < Components.Num() && !bAnything; i++)
        bAnything = Components(i) && (!Components(i)->bAttached || Components(i)->bDirty);
    for (INT i = 0; i < AllComponents.Num() && !bAnything; i++)
        bAnything = AllComponents(i) && AllComponents(i)->bDirty;
    if (!bAnything)
        return;
    CENSUS_SCOPE("game/actors", "components of an actor updated");
    const FMatrix actorToWorld = LocalToWorld();
    for (INT i = 0; i < Components.Num(); i++) {
        UActorComponent* const component = Components(i);
        if (!component)
            continue;
        if (!component->bAttached)
            component->ConditionalAttach(GWorld->Scene, this, actorToWorld);
        else if (component->bDirty)
            component->ConditionalUpdateTransform(actorToWorld);
    }
    // what hangs on other components
    for (INT i = 0; i < AllComponents.Num(); i++)
        if (AllComponents(i) && AllComponents(i)->bDirty)
            AllComponents(i)->ConditionalUpdateTransform(actorToWorld);
}

// 823b60a8
void AActor::ForceUpdateComponents(UBOOL bCollisionUpdate)
{
    for (INT i = 0; i < Components.Num(); i++)
        if (Components(i))
            Components(i)->bDirty = 1;
    if (!IsPendingKill() && !(ObjectFlags & (RF_ClassDefaultObject | RF_ArchetypeObject)))
        UpdateComponents(bCollisionUpdate);
}

// 82321240: the box around all attached primitives, those that do not collide only when asked for
FBox AActor::GetComponentsBoundingBox(UBOOL bNonColliding)
{
    FBox box = {};
    for (INT i = 0; i < Components.Num(); i++) {
        const UPrimitiveComponent* const primitive = Cast<UPrimitiveComponent>(Components(i));
        if (primitive && primitive->bAttached && (bNonColliding || primitive->CollideActors))
            AddBox(box, {primitive->Bounds.Origin - primitive->Bounds.BoxExtent, primitive->Bounds.Origin + primitive->Bounds.BoxExtent, 1});
    }
    return box;
}
