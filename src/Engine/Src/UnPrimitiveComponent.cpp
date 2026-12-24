// attaching things that can be drawn and hit, and their bounds.
#include "Decomp.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnClass.h"
#include "UnScene.h"
#include "UnWorld.h"

#include <algorithm>

static UBOOL IsInCollisionHash(const UPrimitiveComponent* component)
{
    return component->CollideActors && (!component->Owner || component->Owner->bCollideActors);
}

static UBOOL IsHiddenHere(const UPrimitiveComponent* component)
{
    return GIsGame ? component->HiddenGame : component->HiddenEditor;
}

// 823fd920: true when the shadows on it can be made ahead of time
UBOOL UPrimitiveComponent::HasStaticShadowing() const
{
    return bUsePrecomputedShadows && (!Owner || Owner->bStatic || (Owner->bNoDelete && !Owner->bMovable));
}

// 823fdd80
void UPrimitiveComponent::Attach()
{
    if (!LightingChannels.bInitialized) {
        const UBOOL bStatic = HasStaticShadowing();
        LightingChannels.Static = bStatic;
        LightingChannels.Dynamic = !bStatic;
        LightingChannels.CompositeDynamic = 0;
        LightingChannels.bInitialized = 1;
    }

    Super::Attach();
    SetTransformedToWorld();
    UpdateBounds();

    UWorld* world = GetScene(this)->GetWorld();
    if (IsInCollisionHash(this) && world)
        AddToPrimitiveHash(world->Hash, this);
    if (!IsHiddenHere(this))
        GetScene(this)->AddPrimitive(this);
}

// 823fdee8
void UPrimitiveComponent::UpdateTransform()
{
    SetTransformedToWorld();
    UpdateBounds();

    UWorld* world = GetScene(this)->GetWorld();
    if (IsInCollisionHash(this) && world) {
        RemoveFromPrimitiveHash(world->Hash, this);
        AddToPrimitiveHash(world->Hash, this);
    }
    GetScene(this)->RemovePrimitive(this);
    if (!IsHiddenHere(this))
        GetScene(this)->AddPrimitive(this);
    UpdateRBKinematicData();
}

// 823fe020
void UPrimitiveComponent::Detach()
{
    if (UWorld* world = GetScene(this)->GetWorld())
        RemoveFromPrimitiveHash(world->Hash, this);
    GetScene(this)->RemovePrimitive(this);
    BeginDetachFence(this);
    Super::Detach();
}

// 823f69a8
FBoxSphereBounds BoxBounds(const FBox& box)
{
    FBoxSphereBounds bounds;
    bounds.BoxExtent = (box.Max - box.Min) * 0.5f;
    bounds.Origin = box.Min + bounds.BoxExtent;
    const FVector& e = bounds.BoxExtent;
    bounds.SphereRadius = std::sqrt(e.Z * e.Z + (e.X * e.X + e.Y * e.Y));
    return bounds;
}

// 824cba18, 824571c8
FBoxSphereBounds UnionBounds(const FBoxSphereBounds& a, const FBoxSphereBounds& b)
{
    FBox box;
    box.Min = MakeVector(std::min(a.Origin.X - a.BoxExtent.X, b.Origin.X - b.BoxExtent.X), std::min(a.Origin.Y - a.BoxExtent.Y, b.Origin.Y - b.BoxExtent.Y),
                         std::min(a.Origin.Z - a.BoxExtent.Z, b.Origin.Z - b.BoxExtent.Z));
    box.Max = MakeVector(std::max(a.Origin.X + a.BoxExtent.X, b.Origin.X + b.BoxExtent.X), std::max(a.Origin.Y + a.BoxExtent.Y, b.Origin.Y + b.BoxExtent.Y),
                         std::max(a.Origin.Z + a.BoxExtent.Z, b.Origin.Z + b.BoxExtent.Z));
    box.IsValid = 1;
    FBoxSphereBounds result = BoxBounds(box);
    const auto reach = [&result](const FBoxSphereBounds& part) {
        const FVector offset = part.Origin - result.Origin;
        return part.SphereRadius + std::sqrt(offset.X * offset.X + offset.Z * offset.Z + offset.Y * offset.Y);
    };
    result.SphereRadius = std::min(result.SphereRadius, std::max(reach(a), reach(b)));
    return result;
}

static FLOAT Larger(FLOAT a, FLOAT b) { return a >= b ? a : b; }

// 822e8290
FBoxSphereBounds TransformBounds(const FBoxSphereBounds& bounds, const FMatrix& m)
{
    static const FLOAT signs[2] = {-1.f, 1.f};
    FBoxSphereBounds result;
    result.Origin = TransformPoint(m, bounds.Origin);
    result.BoxExtent = FVector{};
    for (FLOAT x : signs)
        for (FLOAT y : signs)
            for (FLOAT z : signs) {
                const FVector corner = TransformNormal(m, {x * bounds.BoxExtent.X, y * bounds.BoxExtent.Y, z * bounds.BoxExtent.Z});
                result.BoxExtent.X = Larger(corner.X, result.BoxExtent.X);
                result.BoxExtent.Y = Larger(corner.Y, result.BoxExtent.Y);
                result.BoxExtent.Z = Larger(corner.Z, result.BoxExtent.Z);
            }
    const auto squareLength = [&](INT row) { return Dot(MatrixRow(m, row), MatrixRow(m, row)); };
    result.SphereRadius = bounds.SphereRadius * std::sqrt(Larger(squareLength(0), Larger(squareLength(1), squareLength(2))));
    return result;
}

static void AddBox(FBox& box, const FBox& other)
{
    if (!other.IsValid)
        return;
    if (!box.IsValid) {
        box = other;
        return;
    }
    box.Min = {std::fmin(box.Min.X, other.Min.X), std::fmin(box.Min.Y, other.Min.Y), std::fmin(box.Min.Z, other.Min.Z)};
    box.Max = {std::fmax(box.Max.X, other.Max.X), std::fmax(box.Max.Y, other.Max.Y), std::fmax(box.Max.Z, other.Max.Z)};
}

FVector TotalScale(const UPrimitiveComponent* component)
{
    FVector scale = component->Scale3D * component->Scale;
    if (const AActor* owner = component->Owner) {
        const FVector ownerScale = owner->DrawScale3D * owner->DrawScale;
        scale = {scale.X * ownerScale.X, scale.Y * ownerScale.Y, scale.Z * ownerScale.Z};
    }
    return scale;
}

UBOOL IsUniform(const FVector& scale)
{
    return std::fabs(scale.X - scale.Y) < 1e-4f && std::fabs(scale.Y - scale.Z) < 1e-4f;
}

// 82458c08: the box around all bodies in the pose of the component, a point at its place when there are none
FBox UPhysicsAsset::CalcAABB(USkeletalMeshComponent* component)
{
    FBox box = {};
    const FVector scale = TotalScale(component);
    if (IsUniform(scale)) {
        for (INT i = 0; i < BodySetup.Num(); i++) {
            URB_BodySetup* setup = BodySetup(i);
            if (setup->BoneName == NAME_None || !component->SkeletalMesh)
                continue;
            const INT boneIndex = component->SkeletalMesh->MatchRefBone(setup->BoneName);
            if (boneIndex == -1)
                continue;
            FMatrix bone = component->GetBoneMatrix(boneIndex);
            RemoveScaling(bone);
            AddBox(box, CalcGeomAABB(setup->AggGeom, bone, scale));
        }
    }
    if (!box.IsValid) {
        box.Min = box.Max = MatrixRow(component->LocalToWorld, 3);
        box.IsValid = 1;
    }
    return box;
}
