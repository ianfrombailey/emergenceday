// the physics modes of actors: changing them, turning, and what an actor stands on.
#include "UnMatrix.h"
#include "UnNavigation.h"

// 823be648
void AActor::SetPhysics(BYTE newPhysics, AActor* newFloor, FVector newFloorNormal)
{
    if (Physics == newPhysics)
        return;
    const BYTE oldPhysics = Physics;
    Physics = newPhysics;

    if (newPhysics == PHYS_Walking || newPhysics == PHYS_None || newPhysics == PHYS_Rotating || newPhysics == PHYS_Spider) {
        // these need something to stand on
        if (!newFloor)
            FindBase();
        else if (Base != newFloor)
            SetBase(newFloor, newFloorNormal);
    } else if (Base) {
        SetBase(nullptr);
    }

    if (Physics == PHYS_None || Physics == PHYS_Rotating) {
        Velocity = MakeVector(0.f, 0.f, 0.f);
        Acceleration = MakeVector(0.f, 0.f, 0.f);
    }
    if (PhysicsVolume && PhysicsVolume->IsProbing(ENGINE_PhysicsChangedFor)) {
        AActor* other = this;
        PhysicsVolume->ProcessEvent(PhysicsVolume->FindFunctionChecked(ENGINE_PhysicsChangedFor), &other);
    }

    if (Physics == PHYS_RigidBody) {
        if (CollisionComponent) {
            CollisionComponent->SetRBFixed(0);
            CollisionComponent->WakeRigidBody();
        }
    } else if (oldPhysics == PHYS_RigidBody && CollisionComponent) {
        CollisionComponent->SetRBFixed(1);
    }
}

// 823bde60
FLOAT AActor::GetTerminalVelocity()
{
    const APhysicsVolume* volume = PhysicsVolume;
    if (!volume)
        volume = static_cast<const APhysicsVolume*>(APhysicsVolume::StaticClass()->GetDefaultObject());
    return volume->TerminalVelocity;
}

// 823be4a0
void AActor::FindBase()
{
    const FVector start = CollisionComponent ? CollisionComponent->Translation + Location : Location;
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, MakeVector(start.X, start.Y, start.Z - 8.f), start, TRACE_BaseCheck, GetCylinderExtent());
    if (Base != hit.Actor)
        SetBase(hit.Actor, hit.Normal);
}

// 823be8c8
void AActor::performPhysics(FLOAT deltaSeconds)
{
    if (!PhysicsVolume)
        SetZone(0, 0);
    switch (Physics) {
    case PHYS_None:
        return;
    case PHYS_Walking:
        physWalking(deltaSeconds, 0);
        break;
    case PHYS_Falling:
        physFalling(deltaSeconds, 0);
        break;
    case PHYS_Projectile:
        physProjectile(deltaSeconds, 0);
        break;
    case PHYS_RigidBody:
        physRigidBody(deltaSeconds);
        break;
    case PHYS_Interpolating:
        physInterpolating(deltaSeconds);
        break;
    case PHYS_Rotating:
        break;
    default:
        SetPhysics(PHYS_None);
        break;
    }
    if (bDeleteMe)
        return;
    if (!IsZero(RotationRate))
        physicsRotation(deltaSeconds);

    // one of the actors that waited for the end of the move
    if (PendingTouch) {
        PendingTouch->eventPostTouch(this);
        AActor* const touched = PendingTouch;
        PendingTouch = touched->PendingTouch;
        touched->PendingTouch = nullptr;
    }
}

// 823beea8: turns by rate at most, the shorter way round. the result is 0 to 0xffff
INT fixedTurn(INT current, INT desired, INT rate)
{
    current &= 0xffff;
    desired &= 0xffff;
    rate = rate < 0 ? -rate : rate;
    if (current > desired) {
        if (current - desired < 0x8000)
            return (current - std::min(current - desired, rate)) & 0xffff;
        return (current + std::min(desired + 0x10000 - current, rate)) & 0xffff;
    }
    if (desired - current < 0x8000)
        return (current + std::min(desired - current, rate)) & 0xffff;
    return (current - std::min(current + 0x10000 - desired, rate)) & 0xffff;
}

// 823bf530
void AActor::physicsRotation(FLOAT deltaTime)
{
    FRotator rotation = Rotation;
    const FRotator step = RotationRate * deltaTime;
    if (Physics == PHYS_Rotating) {
        rotation = rotation + step;
    } else {
        if (step.Yaw && DesiredRotation.Yaw != rotation.Yaw)
            rotation.Yaw = fixedTurn(rotation.Yaw, DesiredRotation.Yaw, step.Yaw);
        if (step.Pitch && DesiredRotation.Pitch != rotation.Pitch)
            rotation.Pitch = fixedTurn(rotation.Pitch, DesiredRotation.Pitch, step.Pitch);
        if (step.Roll && DesiredRotation.Roll != rotation.Roll)
            rotation.Roll = fixedTurn(rotation.Roll, DesiredRotation.Roll, step.Roll);
    }
    if (!(rotation == Rotation)) {
        FCheckResult hit;
        GWorld->MoveActor(this, MakeVector(0.f, 0.f, 0.f), rotation, 0, hit);
    }
}

static FMatrix MakeTransform(const FRotator& rotation, const FVector& origin)
{
    FMatrix m = MakeRotationMatrix(rotation);
    MatrixRow(m, 3) = origin;
    return m;
}

// 82321008: only for a base without a bone
void AActor::UpdateRelativeRotation()
{
    if (!Base || Base->bWorldGeometry || BaseBoneName != NAME_None)
        return;
    RelativeRotation = MatrixRotator(MakeRotationMatrix(Rotation) * MatrixInverse(MakeRotationMatrix(Base->Rotation)));
}

// 82321c38
void AActor::SetBase(AActor* newBase, FVector newFloor, UBOOL bNotifyActor, USkeletalMeshComponent* skelComp, FName boneName)
{
    for (AActor* a = newBase; a; a = a->Base)
        if (a == this)
            return;
    if (newBase == Base && skelComp == BaseSkelComponent && boneName == BaseBoneName)
        return;

    const auto notifyBase = [this](FName event) {
        if (Base->IsProbing(event)) {
            AActor* other = this;
            Base->ProcessEvent(Base->FindFunctionChecked(event), &other);
        }
    };
    if (Base && !Base->bWorldGeometry) {
        RemoveItem(Base->Attached, this);
        notifyBase(ENGINE_Detach);
    }
    Base = newBase;
    BaseSkelComponent = nullptr;
    BaseBoneName = NAME_None;

    if (Base && !Base->bWorldGeometry) {
        if (!bHardAttach || Role == ROLE_Authority) {
            RelativeLocation = Location - Base->Location;
            UpdateRelativeRotation();
        }

        // a socket gives the bone and the place on it
        const USkeletalMeshSocket* socket = nullptr;
        if (skelComp && skelComp->SkeletalMesh) {
            socket = skelComp->SkeletalMesh->FindSocket(boneName);
            if (socket)
                boneName = socket->BoneName;
        }
        INT bone = -1;
        if (skelComp && boneName != NAME_None && !skelComp->ParentAnimComponent)
            bone = skelComp->MatchRefBone(boneName);

        if (bone != -1 && skelComp->bAttached && skelComp->Owner) {
            if (socket) {
                RelativeLocation = socket->RelativeLocation;
                RelativeRotation = socket->RelativeRotation;
            } else {
                FMatrix boneMatrix = skelComp->GetBoneMatrix(bone);
                RemoveScaling(boneMatrix);
                const FMatrix relative = MakeTransform(Rotation, Location) * MatrixInverse(boneMatrix);
                RelativeLocation = MatrixRow(relative, 3);
                RelativeRotation = MatrixRotator(relative);
            }
            BaseSkelComponent = skelComp;
            BaseBoneName = boneName;
        } else if (bHardAttach) {
            const FMatrix relative = MakeTransform(Rotation, Location) * MatrixInverse(MakeTransform(Base->Rotation, Base->Location));
            RelativeLocation = MatrixRow(relative, 3);
            RelativeRotation = MatrixRotator(relative);
        }
    }

    if (Base && !Base->bWorldGeometry) {
        AddUniqueItem<AActor*>(Base->Attached, this);
        notifyBase(ENGINE_Attach);
    }
    if (bNotifyActor && IsProbing(ENGINE_BaseChange))
        ProcessEvent(FindFunctionChecked(ENGINE_BaseChange), nullptr);
}

// 82473d18
USkeletalMeshSocket* USkeletalMesh::FindSocket(FName socketName)
{
    if (socketName != NAME_None)
        for (INT i = 0; i < Sockets.Num(); i++)
            if (Sockets(i) && Sockets(i)->SocketName == socketName)
                return Sockets(i);
    return nullptr;
}

// 823ca188: the move that is left after a second wall
void AActor::TwoWallAdjust(const FVector& desiredDir, FVector& delta, const FVector& hitNormal, const FVector& oldHitNormal, FLOAT hitTime)
{
    if (!(Dot(oldHitNormal, hitNormal) > 0.f)) {
        // 90 degrees or less between them: goes along the corner
        const FVector corner = SafeNormal(Cross(hitNormal, oldHitNormal));
        delta = corner * (Dot(delta, corner) * (1.f - hitTime));
        if (Dot(desiredDir, delta) < 0.f)
            delta = delta * -1.f;
    } else {
        delta = (delta - hitNormal * Dot(delta, hitNormal)) * (1.f - hitTime);
        if (!(Dot(delta, desiredDir) > 0.f))
            delta = MakeVector(0.f, 0.f, 0.f);
    }
}

constexpr FLOAT STEP_DOWN = 35.f; // how far a step goes up and down

// 823be078: a move that slides along walls and goes up steps
UBOOL AActor::MoveSmooth(FVector delta)
{
    FCheckResult hit;
    const UBOOL bMoved = GWorld->MoveActor(this, delta, Rotation, 0, hit);
    if (!(hit.Time < 1.f))
        return bMoved;
    const FVector dir = SafeNormal(delta);
    const FVector gravDir = MakeVector(0.f, 0.f, -1.f);
    const FLOAT upDown = Dot(gravDir, dir);
    if (std::fabs(hit.Normal.Z) < 0.2f && upDown < 0.5f && upDown > -0.2f) {
        stepUp(gravDir, dir, delta * (1.f - hit.Time), hit);
        return bMoved;
    }
    FVector along = (delta - hit.Normal * Dot(delta, hit.Normal)) * (1.f - hit.Time);
    if (Dot(along, delta) < 0.f)
        return bMoved;
    const FVector oldHitNormal = hit.Normal;
    GWorld->MoveActor(this, along, Rotation, 0, hit);
    if (hit.Time < 1.f) {
        SmoothHitWall(hit.Normal, hit.Actor);
        TwoWallAdjust(dir, along, hit.Normal, oldHitNormal, hit.Time);
        GWorld->MoveActor(this, along, Rotation, 0, hit);
    }
    return bMoved;
}

// 823c22f8: goes up by a step, forward, and down again
void AActor::stepUp(const FVector& gravDir, const FVector& desiredDir, const FVector& delta, FCheckResult& hit)
{
    const FVector down = gravDir * STEP_DOWN;
    if (std::fabs(hit.Normal.Z) < 0.08f) {
        GWorld->MoveActor(this, down * -1.f, Rotation, 0, hit);
        GWorld->MoveActor(this, delta, Rotation, 0, hit);
    } else {
        // a slope, goes along it
        GWorld->MoveActor(this, MakeVector(delta.X, delta.Y, delta.Z + hit.Normal.Z * std::sqrt(SizeSquared(delta))), Rotation, 0, hit);
    }

    if (hit.Time < 1.f) {
        if (std::fabs(hit.Normal.Z) < 0.08f && SizeSquared(delta) * hit.Time > 144.f) {
            // came far enough to try the next step
            GWorld->MoveActor(this, down, Rotation, 0, hit);
            stepUp(gravDir, desiredDir, delta * (1.f - hit.Time), hit);
            return;
        }
        processHitWall(hit.Normal, hit.Actor);
        if (Physics == PHYS_Falling)
            return;

        hit.Normal.Z = 0.f;
        hit.Normal = SafeNormal(hit.Normal);
        const FVector oldHitNormal = hit.Normal;
        FVector along = (delta - hit.Normal * Dot(delta, hit.Normal)) * (1.f - hit.Time);
        if (!(Dot(along, delta) < 0.f)) {
            GWorld->MoveActor(this, along, Rotation, 0, hit);
            if (hit.Time < 1.f) {
                processHitWall(hit.Normal, hit.Actor);
                if (Physics == PHYS_Falling)
                    return;
                TwoWallAdjust(desiredDir, along, hit.Normal, oldHitNormal, hit.Time);
                GWorld->MoveActor(this, along, Rotation, 0, hit);
            }
        }
    }
    GWorld->MoveActor(this, down, Rotation, 0, hit);
}
