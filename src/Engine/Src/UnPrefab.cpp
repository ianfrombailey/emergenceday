// prefabs and their instances in a map: an instance keeps what was changed in it, apart from its place, so that a new version can be laid under it.
#include <cmath>
#include "Decomp.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnMath.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnReplaceObjectRef.h"

namespace {
// writes the values of the objects of an instance, with the names as texts (0x1b8 bytes, 82121838)
class FPrefabUpdateArc : public FReloadObjectArc {
public:
    FPrefabUpdateArc()
    {
        ArIsLoading = 0;
        ArIsSaving = 1;
        ArIsPersistent = 1;
        ArPortFlags = 0x200;
    }

    using FReloadObjectArc::operator<<;
    // 824f4478
    FArchive& operator<<(FName& name) override
    {
        INT index = -1;
        if (ArIsLoading) {
            static_cast<FArchive&>(*this) << index;
            name = FName(*SavedNames(index));
        } else if (ArIsSaving) {
            const FString text = name.ToString();
            index = SavedNames.FindItem(text);
            if (index == -1)
                index = SavedNames.AddItem(text);
            static_cast<FArchive&>(*this) << index;
        }
        return *this;
    }

    void MoveTo(APrefabInstance* instance)
    {
        instance->PI_Bytes = Bytes;
        instance->PI_CompleteObjects = CompleteObjects;
        instance->PI_ReferencedObjects = ReferencedObjects;
        instance->PI_SavedNames = SavedNames;
        instance->PI_ObjectMap = ObjectMap;
    }

private:
    TArray<FString> SavedNames; // 0x1ac
};

// 824f3ae8
void TransformActor(UObject* object, const FMatrix& transform)
{
    AActor* actor = Cast<AActor>(object);
    if (!actor)
        return;
    const FMatrix place = MakeRotationTranslationMatrix(actor->Rotation, actor->Location) * transform;
    actor->Location = MatrixRow(place, 3);
    actor->Rotation = MatrixRotator(place);
}

UBOOL IsInTemplate(const UObject* object)
{
    for (; object; object = object->Outer)
        if (object->ObjectFlags & (RF_ArchetypeObject | RF_ClassDefaultObject))
            return 1;
    return 0;
}
} // namespace

// 824f3e28: the values are written as they would be with the instance at the origin and with references to the prefab's own objects
void APrefabInstance::SavePrefabDifferences()
{
    TMap<UObject*, UObject*> instanceToArchetype;
    for (INT i = 0; i < ArchetypeToInstanceMap.Num(); i++)
        if (UObject* instance = ArchetypeToInstanceMap.Pairs(i).Value)
            instanceToArchetype.Set(instance, ArchetypeToInstanceMap.Pairs(i).Key);

    const FMatrix toWorld = MakeRotationTranslationMatrix(Rotation, Location);
    const FMatrix toPrefab = MatrixInverse(toWorld);

    FPrefabUpdateArc archive;
    for (INT i = 0; i < ArchetypeToInstanceMap.Num(); i++) {
        UObject* archetype = ArchetypeToInstanceMap.Pairs(i).Key;
        UObject* instance = ArchetypeToInstanceMap.Pairs(i).Value;
        if (!instance)
            continue;
        AActor* actor = Cast<AActor>(instance);
        if (actor) {
            // the original takes the base of the prefab instance away here, not of the actor
            if (actor->Base && actor->Base->Outer != actor->Outer)
                SetBase(nullptr);
            actor->ClearComponents();
        }
        FArchiveReplaceObjectRef(instance, instanceToArchetype, 0, 1, 1);
        TransformActor(instance, toPrefab);
        if (actor) {
            const AActor* archetypeActor = static_cast<AActor*>(archetype);
            const FVector offset = actor->Location - archetypeActor->Location;
            if (std::sqrt(offset.X * offset.X + (offset.Y * offset.Y + offset.Z * offset.Z)) < 0.1f)
                actor->Location = archetypeActor->Location;
        }
        archive.SerializeObject(instance);

        FArchiveReplaceObjectRef(instance, ArchetypeToInstanceMap, 0, 1, 1);
        TransformActor(instance, toWorld);
        if (actor)
            actor->ForceUpdateComponents(0);
    }

    PI_PackageVersion = GPackageFileVersion;
    PI_LicenseePackageVersion = GPackageFileLicenseeVersion;
    archive.MoveTo(this);
}

// 824f3990
void APrefabInstance::PreSave()
{
    EditorUpdateBase();
    if (IsInTemplate(this))
        return;
    if (static_cast<UPackage*>(GetOutermost())->PackageFlags & UPackage::PKG_Cooked) {
        PI_Bytes.Empty();
        PI_CompleteObjects.Empty();
        PI_ReferencedObjects.Empty();
        PI_SavedNames.Empty();
        PI_ObjectMap.Empty();
    } else
        SavePrefabDifferences();
}

// 824f3c90
void APrefabInstance::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (INT i = 0; i < ArchetypeToInstanceMap.Num(); i++) {
        AddReferencedObject(objects, ArchetypeToInstanceMap.Pairs(i).Key);
        AddReferencedObject(objects, ArchetypeToInstanceMap.Pairs(i).Value);
    }
    for (INT i = 0; i < PI_ObjectMap.Num(); i++)
        AddReferencedObject(objects, PI_ObjectMap.Pairs(i).Key);
}

// 824f42d8
FString UPrefab::GetDesc()
{
    INT numActors = 0;
    for (INT i = 0; i < PrefabArchetypes.Num(); i++)
        if (PrefabArchetypes(i)->IsA(AActor::StaticClass()))
            numActors++;
    if (!PrefabSequence)
        return Printf(TEXT("%d Actors, No Kismet"), numActors);
    TArray<USequenceObject*> objects;
    PrefabSequence->FindSeqObjectsByClass(USequenceObject::StaticClass(), objects, 1);
    return Printf(TEXT("%d Actors, %d Kismet Objs"), numActors, objects.Num());
}
