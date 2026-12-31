// physics volumes: which one is at a place, and its gravity.
#include "UnMemStack.h"
#include "UnNavigation.h"

// 82bfa09c
UWorld* GWorld = nullptr;
UEngine* GEngine = nullptr;

// 823a24a8
APhysicsVolume* AActor::GetAPhysicsVolume() { return Cast<APhysicsVolume>(this); }

// 823bde30
FLOAT AWorldInfo::GetGravityZ()
{
    if (WorldGravityZ == 0.f)
        WorldGravityZ = GlobalGravityZ != 0.f ? GlobalGravityZ : DefaultGravityZ;
    return WorldGravityZ;
}

// 823bdeb0
FLOAT APhysicsVolume::GetGravityZ() { return GWorld->GetWorldInfo()->GetGravityZ(); }

// 823bded8
FLOAT AActor::GetGravityZ()
{
    AActor* source = PhysicsVolume ? static_cast<AActor*>(PhysicsVolume) : GWorld->GetWorldInfo();
    if (Physics == PHYS_RigidBody)
        return WorldInfo->RBPhysicsGravityScaling * source->GetGravityZ();
    return source->GetGravityZ();
}

// 8238f3e0
UBOOL APhysicsVolume::WillHurt(APawn* p) { return bPainCausing && DamagePerSec > 0.f && p->HurtByVolume(this); }

// 823a1f70
APhysicsVolume* AWorldInfo::GetDefaultPhysicsVolume()
{
    if (!PhysicsVolume) {
        PhysicsVolume = static_cast<APhysicsVolume*>(
            GWorld->SpawnActor(ADefaultPhysicsVolume::StaticClass(), FName(NAME_None), MakeVector(0.f, 0.f, 0.f), MakeRotator(0, 0, 0)));
        PhysicsVolume->Priority = -1000000;
        PhysicsVolume->bNoDelete = 1;
    }
    return PhysicsVolume;
}

// 823a2030
APhysicsVolume* AWorldInfo::GetPhysicsVolume(const FVector& location, AActor* actor, UBOOL bUseTouch)
{
    APhysicsVolume* best = GWorld->GetWorldInfo()->GetDefaultPhysicsVolume();
    if (actor) {
        // something that is attached is in the volume of its base
        if ((actor->Base && actor->BaseSkelComponent) || (!actor->bCollideActors && !actor->bCollideWorld && GIsGame)) {
            if (!actor->Base)
                return best;
            return actor->Base->PhysicsVolume ? actor->Base->PhysicsVolume : best;
        }
        if (bUseTouch) {
            for (INT i = 0; i < actor->Touching.Num(); i++) {
                // the place of an actor that is gone stays, empty
                APhysicsVolume* const volume = Cast<APhysicsVolume>(actor->Touching(i));
                if (volume && volume->Priority > best->Priority && (volume->bPhysicsOnContact || volume->Encompasses(location)))
                    best = volume;
            }
            return best;
        }
    }
    FMemMark mark(GMem);
    for (FCheckResult* hit = GWorld->Hash->ActorPointCheck(GMem, location, MakeVector(0.f, 0.f, 0.f), TRACE_PhysicsVolumes); hit; hit = hit->Next) {
        APhysicsVolume* volume = static_cast<APhysicsVolume*>(hit->Actor);
        if (volume && volume->Priority > best->Priority)
            best = volume;
    }
    mark.Pop();
    return best;
}
