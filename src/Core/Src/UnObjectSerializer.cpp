// references held by things that are not objects.
#include "UnObjectSerializer.h"

#include "UnObjectCollector.h"

IMPLEMENT_CLASS(UObjectSerializer)

UObjectSerializer* UObjectSerializer::Instance;

void UObjectSerializer::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    for (INT i = 0; i < SerializableObjects.Num(); i++)
        SerializableObjects(i)->Serialize(ar);
}

void UObjectSerializer::FinishDestroy()
{
    if (!HasAnyFlags(RF_ClassDefaultObject))
        Instance = nullptr;
    Super::FinishDestroy();
}

void UObjectSerializer::AddReferencedObjects(TArray<UObject*>& objects)
{
    TArray<UObject*> found;
    FArchiveObjectReferenceCollector collector(found);
    Serialize(collector);
    for (INT i = 0; i < found.Num(); i++)
        AddReferencedObject(objects, found(i));
}
