// the factories that make a component from an asset, and small overrides of components.
#include "UnMatrix.h"
#include "UnNavigation.h"

// 823b7568
UBOOL UStaticMeshComponentFactory::FactoryIsValid() { return StaticMesh != nullptr; }

// 823b6f28
UPrimitiveComponent* UStaticMeshComponentFactory::CreatePrimitiveComponent(UObject* inOuter)
{
    if (inOuter == INVALID_OBJECT)
        inOuter = GObjTransientPkg;
    auto* const component = static_cast<UStaticMeshComponent*>(StaticConstructObject(UStaticMeshComponent::StaticClass(), inOuter));
    component->CollideActors = CollideActors;
    component->BlockActors = BlockActors;
    component->BlockZeroExtent = BlockZeroExtent;
    component->BlockNonZeroExtent = BlockNonZeroExtent;
    component->BlockRigidBody = BlockRigidBody;
    component->HiddenGame = HiddenGame;
    component->HiddenEditor = HiddenEditor;
    component->CastShadow = CastShadow;
    component->Materials = Materials;
    component->StaticMesh = StaticMesh;
    return component;
}

// 823b6c80
void UDrawQuadComponent::UpdateBounds()
{
    constexpr FLOAT Thickness = 16.f;
    const FVector origin = TransformPoint(LocalToWorld, MakeVector(0.f, 0.f, 0.f));
    Bounds = {origin, MakeVector(Thickness, Width, Height), Width >= Height ? Width : Height};
}

static UBOOL AnyUnreachable(const TArray<UActorComponent*>& components)
{
    for (INT i = 0; i < components.Num(); i++)
        if (components(i) && (components(i)->ObjectFlags & RF_Unreachable))
            return 1;
    return 0;
}

// 823b5e18
UBOOL AActor::IsReachableWithComponents()
{
    return !(ObjectFlags & RF_Unreachable) && !AnyUnreachable(Components) && !AnyUnreachable(AllComponents);
}

// 823b6158
void AActor::CacheLighting(const FLightingCacheOptions& options)
{
    for (INT i = 0; i < Components.Num(); i++)
        if (Components(i))
            Components(i)->CacheLighting(options);
}
