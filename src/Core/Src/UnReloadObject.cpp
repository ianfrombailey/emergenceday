// saves objects to memory and loads them again over new defaults.
#include "UnClass.h"
#include <cstring>

FReloadObjectArc::~FReloadObjectArc() { delete InstanceGraph; }

void FReloadObjectArc::SetRootObject(UObject* root)
{
    if (root && !InstanceGraph) {
        InstanceGraph = new FObjectInstancingGraph;
        InstanceGraph->SetDestinationRoot(root, nullptr); // 824114f8
        if (ArIsLoading)
            for (INT i = 0; i < CompleteObjects.Num(); i++) {
                UObject* object = CompleteObjects(i);
                if (UComponent* component = Cast<UComponent>(object))
                    InstanceGraph->AddComponent(Cast<UComponent>(component->ObjectArchetype), component);
                else if (object)
                    InstanceGraph->SourceToDestinationMap.Set(object->ObjectArchetype, object);
            }
    }
    RootObject = root;
    if (!root && InstanceGraph) {
        delete InstanceGraph;
        InstanceGraph = nullptr;
    }
}

static void InstanceTemplates(UObject* object, FObjectInstancingGraph* graph)
{
    UClass* const c = object->Class;
    if (c->HasAnyClassFlags(CLASS_HasInstancedProps) && !(GUglyHackFlags & 1))
        c->InstanceSubobjects(object, object->ObjectArchetype, object, graph);
    if (c->HasAnyClassFlags(CLASS_HasComponents))
        c->InstanceComponentTemplates(reinterpret_cast<BYTE*>(object), reinterpret_cast<BYTE*>(object->ObjectArchetype), object, graph);
}

void FReloadObjectArc::SerializeObject(UObject* object)
{
    if (!object)
        return;
    TArray<UObject*>& done = ArIsLoading ? LoadedObjects : SavedObjects;
    if (done.FindItem(object) != -1)
        return;
    done.AddUniqueItem(object);

    UObject* const outerRoot = RootObject;
    SetRootObject(object);
    if (ArIsLoading) {
        InstanceGraph->Field18 = 0;
        object->InitializeProperties(nullptr, InstanceGraph);
    }
    if (object->HasAnyFlags(RF_ClassDefaultObject))
        object->Class->SerializeDefaultObject(object, *this);
    else {
        object->Serialize(*this);
        if (ArIsLoading)
            object->PostLoad();
    }
    if (ArIsLoading && InstanceGraph) {
        InstanceGraph->Field18 = 1;
        InstanceTemplates(object, InstanceGraph);
    }
    SetRootObject(outerRoot);
}

// an object that lies inside the root is saved with its values at the first place that points to it.
// a positive number is one of those, a negative one an object outside.
FArchive& FReloadObjectArc::operator<<(UObject*& object)
{
    if (ArIsLoading) {
        INT index = 0;
        Serialize(&index, sizeof(index));
        if (!index)
            object = nullptr;
        else if (index < 0)
            object = ReferencedObjects(-index - 1);
        else {
            object = CompleteObjects(index - 1);
            if (LoadedObjects.FindItem(object) == -1)
                LoadObject(object);
        }
        return *this;
    }
    if (!ArIsSaving)
        return *this;

    INT index = 0;
    if (object && !object->HasAnyFlags(RF_Transient) && !object->IsPendingKill()) {
        const INT complete = CompleteObjects.FindItem(object);
        const INT referenced = ReferencedObjects.FindItem(object);
        if (complete != -1)
            index = complete + 1;
        else if (referenced != -1)
            index = -referenced - 1;
        else {
            const UObject* outer = object->Outer;
            while (outer && outer != RootObject)
                outer = outer->Outer;
            if (outer == RootObject && SavedObjects.FindItem(object) == -1) {
                SavedObjects.AddItem(object);
                index = CompleteObjects.AddUniqueItem(object) + 1;
                Writer.Serialize(&index, sizeof(index));
                ObjectMap.Set(object, Writer.Tell());
                object->Serialize(*this);
                return *this;
            }
            index = -ReferencedObjects.AddUniqueItem(object) - 1;
        }
    }
    Writer.Serialize(&index, sizeof(index));
    return *this;
}
void FReloadObjectArc::LoadObject(UObject* object)
{
    LoadedObjects.AddItem(object);
    ReadOffset = *ObjectMap.Find(object);
    InstanceGraph->Field18 = 0;
    object->InitializeProperties(nullptr, InstanceGraph);
    object->Serialize(*this);
    InstanceGraph->Field18 = 1;
    InstanceTemplates(object, InstanceGraph);
    InstanceGraph->Field18 = 0;
}

FArchive& FReloadObjectArc::operator<<(FName& name)
{
    FName copy = name;
    Serialize(&copy.Index, sizeof(copy.Index));
    Serialize(&copy.Number, sizeof(copy.Number));
    if (ArIsLoading)
        name = copy;
    return *this;
}
void FReloadObjectArc::Serialize(void* data, INT length)
{
    if (ArIsLoading) {
        if (length) {
            std::memcpy(data, Bytes.GetData() + ReadOffset, length);
            ReadOffset += length;
        }
    } else if (ArIsSaving)
        Writer.Serialize(data, length);
}
INT FReloadObjectArc::Tell() { return ArIsLoading ? ReadOffset : Writer.Tell(); }
void FReloadObjectArc::Seek(INT position)
{
    if (ArIsLoading)
        ReadOffset = position;
    else if (ArIsSaving)
        Writer.Seek(position);
}
