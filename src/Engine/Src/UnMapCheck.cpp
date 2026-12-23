// what the map check of the editor says about actors and their components.
#include "EngineClasses.h"
#include "EngineEnums.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnOutputDevice.h"

// 823b1f60
void AActor::CheckForErrors()
{
    const auto warn = [this](const TCHAR* format, const TCHAR* group, INT action = MCACTION_NONE) {
        GWarn->MapCheck_Add(MCTYPE_WARNING, this, *Printf(format, *GetName()), action, group);
    };
    if (Class->HasAnyClassFlags(CLASS_Deprecated)) {
        warn(TEXT("%s is obsolete and must be removed!!!"), TEXT("ActorIsObselete"), MCACTION_DELETE);
        return;
    }
    if (static_cast<AActor*>(Class->GetDefaultObject())->bStatic && !bStatic)
        warn(TEXT("%s bStatic false, but is bStatic by default - map will fail in netplay"), TEXT("StaticFalse"));
    if (static_cast<AActor*>(Class->GetDefaultObject())->bNoDelete && !bNoDelete)
        warn(TEXT("%s bNoDelete false, but is bNoDelete by default - map will fail in netplay"), TEXT("NoDeleteFalse"));
    if (!bStatic && Mass == 0.f)
        warn(TEXT("%s mass must be greater than zero!"), TEXT(""));
    if (bStatic && Physics != PHYS_None)
        warn(TEXT("%s bStatic true, but has Physics set to something other than PHYS_None!"), TEXT("StaticPhysNone"));
    if (DrawScale3D.Z * DrawScale3D.Y * DrawScale3D.X * DrawScale == 0.f)
        warn(TEXT("%s has invalid DrawScale/ DrawScale3D"), TEXT("InvalidDrawscale"));
    for (INT i = 0; i < Components.Num(); i++)
        if (Components(i))
            Components(i)->CheckForErrors();
    if (Physics == PHYS_RigidBody && !CollisionComponent)
        warn(TEXT("%s is set to PHYS_RigidBody but has no CollisionComponent"), TEXT("PhysRigidBodyNoCollisionComp"));
}

// 823b62d8
void UActorComponent::CheckForErrors()
{
    if (Owner && Class->HasAnyClassFlags(CLASS_Deprecated))
        GWarn->MapCheck_Add(MCTYPE_WARNING, Owner, *Printf(TEXT("%s::%s is obsolete and must be removed!!!"), *GetName(), *Owner->GetName()),
                            MCACTION_DELETE, TEXT(""));
}
