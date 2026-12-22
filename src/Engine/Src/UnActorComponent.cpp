// attaching components to actors, skeletal meshes and scenes.
#include "Decomp.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnComponentReattach.h"

// 82bbe1d4: components that are edited wait here for their attach
static TMap<UActorComponent*, FComponentReattachContext*> EditReattachContexts;

template <class T>
static INT RemoveAllItems(TArray<T>& array, const T& item)
{
    const INT count = array.Num();
    for (INT i = 0; i < array.Num(); i++)
        if (array(i) == item)
            array.Remove(i--);
    return count - array.Num();
}

// 823b63f8
void UActorComponent::BeginDestroy()
{
    ConditionalDetach();
    UObject::BeginDestroy();
}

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
