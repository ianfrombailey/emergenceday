// actors that are made of rigid bodies or push them.
#include "NpActor.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnMemStack.h"
#include "UnMatrix.h"
#include "UnPhysicsScene.h"
#include "UnStaticMesh.h"
#include "UnTerrain.h"
#include "UnWorld.h"

#include <algorithm>
#include <cmath>

// 823bba68
void AKActor::physRigidBody(FLOAT deltaTime)
{
    if (GWorld->GetWorldInfo()->NetMode != NM_Standalone) {
        if (Role == ROLE_Authority) {
            if (GetCurrentRBState(RBState))
                RBState.bNewData = 1;
        } else if (RBState.bNewData == 1) {
            if (Physics == PHYS_RigidBody)
                ApplyNewRBState(RBState);
            RBState.bNewData = 0;
        }
    }
    Super::physRigidBody(deltaTime);

    // no contact told of a slide since the last time
    if (!bCurrentSlide && bSlideActive) {
        if (SlideEffectComponent)
            SlideEffectComponent->DeactivateSystem();
        if (SlideSoundComponent) {
            SlideSoundComponent->FadeOutStartTime = SlideSoundComponent->PlaybackTime;
            SlideSoundComponent->FadeOutTargetVolume = 0.f;
            SlideSoundComponent->FadeOutStopTime = SlideSoundComponent->PlaybackTime + 0.4f;
        }
        bSlideActive = 0;
        LastSlideTime = GWorld->GetTimeSeconds();
    }
    bCurrentSlide = 0;
}

// how a body moved before the hit. a component without a body has what the contact says
static void GetSpeedBeforeHit(const FRigidBodyCollisionInfo& info, FVector& velocity, FVector& angularVelocity)
{
    angularVelocity = MakeVector(0.f, 0.f, 0.f);
    URB_BodyInstance* const body = info.Component ? info.Component->GetRootBodyInstance() : nullptr;
    if (!body)
        return;
    if (!IsZero(body->PreviousVelocity))
        velocity = body->PreviousVelocity;
    angularVelocity = body->GetUnrealWorldAngularVelocity();
}

static const UPhysicalMaterial* GetHitMaterial(const UStaticMeshComponent* component)
{
    if (component->PhysMaterialOverride)
        return component->PhysMaterialOverride;
    const UStaticMesh* const mesh = component->StaticMesh;
    return mesh && mesh->BodySetup && mesh->BodySetup->PhysMaterial ? mesh->BodySetup->PhysMaterial : GEngine->DefaultPhysMaterial;
}

static void PlaceEffect(UParticleSystemComponent* effect, const FVector& location, const FRotator& rotation)
{
    effect->Translation = location;
    effect->Rotation = rotation;
    if (effect->bAttached)
        effect->UpdateTransform();
}

// 823bbdf8: sparks and sounds of hits and slides
void AKActor::OnRigidBodyCollision(const FRigidBodyCollisionInfo& info0, const FRigidBodyCollisionInfo& info1, const TArray<FRigidBodyContactInfo>& contacts)
{
    constexpr FLOAT TurnToSpeed = 70.f;
    static bool bUseFirstSound;
    Super::OnRigidBodyCollision(info0, info1, contacts);
    const FRigidBodyContactInfo& contact = contacts(0);
    FVector velocity0 = contact.ContactVelocity[0];
    FVector velocity1 = contact.ContactVelocity[1];
    FVector angular0;
    FVector angular1;
    GetSpeedBeforeHit(info0, velocity0, angular0);
    GetSpeedBeforeHit(info1, velocity1, angular1);

    const FVector turn = angular1 - angular0;
    const FLOAT turnSpeed = std::sqrt(Dot(turn, turn)) * TurnToSpeed;
    const FVector relative = velocity1 - velocity0;
    const FLOAT normalSpeed = Dot(contact.ContactNormal, relative);
    const FVector slide = relative - contact.ContactNormal * normalSpeed;
    const FLOAT slideSpeed = std::sqrt(Dot(slide, slide));
    const FLOAT impactSpeed = std::fabs(normalSpeed) < turnSpeed ? turnSpeed : std::fabs(normalSpeed);

    const UPhysicalMaterial* const material = GetHitMaterial(StaticMeshComponent);
    const FLOAT time = GWorld->GetTimeSeconds();
    const FMatrix worldToActor = MatrixInverse(LocalToWorld());
    const FVector location = TransformPoint(worldToActor, contact.ContactPosition);
    FVector normal = SafeNormal(TransformNormal(worldToActor, contact.ContactNormal));
    if (info0.Actor != this)
        normal = -normal;
    const FRotator rotation = VectorRotation(normal);

    bool bHasImpact = false;
    if (material->ImpactThreshold < impactSpeed && material->ImpactReFireDelay < time - LastImpactTime && !bSlideActive) {
        if (ImpactEffectComponent) {
            PlaceEffect(ImpactEffectComponent, location, rotation);
            ImpactEffectComponent->SetFloatParameter(NAME_ImpactVel, impactSpeed);
            ImpactEffectComponent->ActivateSystem();
        }
        // the two sounds take turns, so a new hit does not cut off the last one
        if (ImpactSoundComponent && ImpactSoundComponent2) {
            UAudioComponent* const sound = bUseFirstSound ? ImpactSoundComponent : ImpactSoundComponent2;
            sound->SetFloatParameter(NAME_ImpactVel, impactSpeed);
            sound->Play();
            bUseFirstSound = !bUseFirstSound;
        }
        bHasImpact = true;
        LastImpactTime = time;
    }

    bCurrentSlide = material->SlideThreshold < slideSpeed;
    if (!bSlideActive && bCurrentSlide && material->SlideReFireDelay < time - LastSlideTime && !bHasImpact) {
        if (SlideEffectComponent) {
            SlideEffectComponent->SetFloatParameter(NAME_SlideVel, slideSpeed);
            SlideEffectComponent->ActivateSystem();
        }
        if (SlideSoundComponent) {
            SlideSoundComponent->SetFloatParameter(NAME_SlideVel, slideSpeed);
            SlideSoundComponent->FadeInStartTime = SlideSoundComponent->PlaybackTime;
            SlideSoundComponent->FadeInTargetVolume = 1.f;
            SlideSoundComponent->FadeInStopTime = SlideSoundComponent->PlaybackTime + 0.5f;
            SlideSoundComponent->Play();
        }
        bSlideActive = 1;
    }
    if (bSlideActive) {
        if (SlideEffectComponent) {
            SlideEffectComponent->SetFloatParameter(NAME_SlideVel, slideSpeed);
            PlaceEffect(SlideEffectComponent, location, rotation);
        }
        if (SlideSoundComponent)
            SlideSoundComponent->SetFloatParameter(NAME_SlideVel, slideSpeed);
    }
}

constexpr INT MaxRigidBodyStates = 16;

static NxActor* GetAssetActor(const UPhysicsAssetInstance* asset, INT index)
{
    const URB_BodyInstance* const body = asset && index < asset->Bodies.Num() ? asset->Bodies(index) : nullptr;
    return body ? body->GetNxActor() : nullptr;
}

// 823bc700
void AKAsset::GetAssetPhysicsState()
{
    const UPhysicsAssetInstance* const asset = SkeletalMeshComponent->PhysicsAssetInstance;
    for (INT i = 0; i < MaxRigidBodyStates; i++)
        if (const NxActor* const actor = GetAssetActor(asset, i)) {
            ReadBodyState(actor, RigidBodyStates[i]);
            RigidBodyStates[i].bNewData = 1;
        }
}

// 823bc938
void AKAsset::SetAssetPhysicsState(UBOOL bWakeBodies)
{
    const UPhysicsAssetInstance* const asset = SkeletalMeshComponent->PhysicsAssetInstance;
    if (!asset)
        return;
    for (INT i = 0; i < MaxRigidBodyStates; i++) {
        FRigidBodyState& state = RigidBodyStates[i];
        if (state.bNewData != 1)
            continue;
        if (NxActor* const actor = GetAssetActor(asset, i)) {
            actor->setGlobalPosition(U2NPosition(state.Position));
            actor->setGlobalOrientationQuat(U2NQuat(state.Quaternion));
            actor->setLinearVelocity(GetNetLinearVelocity(state));
            actor->setAngularVelocity(GetNetAngularVelocity(state));
            if (bWakeBodies)
                actor->wakeUp(0.4f);
        }
        state.bNewData = 0;
    }
}

// 823bcf50: pushes against the way it looks
UBOOL ARB_Thruster::Tick(FLOAT deltaSeconds, INT tickType)
{
    const UBOOL bTicked = Super::Tick(deltaSeconds, tickType);
    if (!bTicked || !bThrustEnabled || !Base)
        return bTicked;
    const FVector force = MatrixRow(LocalToWorld(), 0) * -ThrustStrength;
    NxActor* actor = nullptr;
    if (BaseSkelComponent)
        actor = BaseSkelComponent->GetNxActor(BaseBoneName);
    else if (Base->CollisionComponent)
        actor = Base->CollisionComponent->GetNxActor();
    if (actor)
        AddForceToInstance(force, Location, actor);
    return bTicked;
}

// 823bd6c8
void ARB_RadialForceActor::TickSpecial(FLOAT)
{
    if (!bForceActive)
        return;
    FMemMark mark(GMem);
    for (const FCheckResult* hit = GWorld->Hash->ActorOverlapCheck(GMem, this, Location, ForceRadius); hit; hit = hit->Next)
        if (hit->Component)
            hit->Component->AddRadialForce(Location, ForceRadius, ForceStrength, ForceFalloff);
}

// 823bb590
void ATerrain::InitRBPhys()
{
    if (!GWorld->RBPhysScene)
        return;
    for (INT i = 0; i < TerrainComponents.Num(); i++)
        if (TerrainComponents(i) && TerrainComponents(i)->bAttached)
            TerrainComponents(i)->InitComponentRBPhys(1);
}

// 823bb628
void ATerrain::TermRBPhys(FRBPhysScene* scene)
{
    for (INT i = 0; i < TerrainComponents.Num(); i++)
        if (TerrainComponents(i))
            TerrainComponents(i)->TermComponentRBPhys(scene);
}
