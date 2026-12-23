// copies of an object with all that is inside it.
#include "UnClass.h"
#include "UnOutputDevices.h"

namespace {

// an object that is copied
struct FDuplicatedObject {
    UObject* Copy;
    TMap<FName, UComponent*> Components; // of the copy, by the names of their templates
};
using FDuplicatedObjects = TMap<UObject*, FDuplicatedObject*>;

// 82104ab0: writes the values of the objects, and makes a copy of each object inside the first one that they refer to
class FDuplicateWriter : public FArchive {
public:
    FDuplicateWriter(FDuplicatedObjects& objects, TArray<BYTE>& bytes, QWORD flagMask, FObjectInstancingGraph* graph)
        : Objects(objects), Bytes(bytes), FlagMask(flagMask), Graph(graph)
    {
        ArIsSaving = 1;
        ArIsPersistent = 1;
        ArPortFlags |= PPF_Duplicate;
    }

    using FArchive::operator<<;
    FArchive& operator<<(UObject*& object) override
    {
        GetCopy(object);
        Serialize(&object, sizeof(object));
        return *this;
    }
    FArchive& operator<<(FName& name) override
    {
        FName copy = name;
        Serialize(&copy.Index, sizeof(copy.Index));
        Serialize(&copy.Number, sizeof(copy.Number));
        return *this;
    }
    void Serialize(void* data, INT length) override
    {
        if (!data || length <= 0)
            return;
        // the write position only leaves the end when something seeks
        if (Offset == Bytes.Num())
            Bytes.Add(length, 1, DEFAULT_ALIGNMENT);
        std::memcpy(Bytes.GetData() + Offset, data, length);
        Offset += length;
    }
    INT Tell() override { return Offset; }
    void Seek(INT position) override { Offset = position; }

    // 82430148: enters an object and its copy, and the components the copy got when it was made
    UObject* AddObject(UObject* source, UObject* copy);
    // 82430348: the copy of an object, made when its outer has one. null for what is outside.
    UObject* GetCopy(UObject* object);

    TArray<UObject*> Unserialized; // 0x84

private:
    FDuplicatedObjects& Objects;   // 0x6c
    TArray<BYTE>& Bytes;           // 0x70
    INT Offset = 0;                // 0x74
    QWORD FlagMask;                // 0x78
    FObjectInstancingGraph* Graph; // 0x80
};

// 82104a50: reads the values back and turns the objects into their copies
class FDuplicateReader : public FArchive {
public:
    FDuplicateReader(FDuplicatedObjects& objects, const TArray<BYTE>& bytes) : Objects(objects), Bytes(bytes)
    {
        ArIsLoading = 1;
        ArIsPersistent = 1;
        ArPortFlags |= PPF_Duplicate;
    }

    using FArchive::operator<<;
    FArchive& operator<<(UObject*& object) override
    {
        UObject* source = object;
        Serialize(&source, sizeof(source));
        FDuplicatedObject* const* found = Objects.Find(source);
        object = found ? (*found)->Copy : source;
        return *this;
    }
    FArchive& operator<<(FName& name) override
    {
        Serialize(&name.Index, sizeof(name.Index));
        Serialize(&name.Number, sizeof(name.Number));
        return *this;
    }
    void Serialize(void* data, INT length) override
    {
        if (!length)
            return;
        std::memcpy(data, Bytes.GetData() + Offset, length);
        Offset += length;
    }
    INT Tell() override { return Offset; }
    void Seek(INT position) override { Offset = position; }

private:
    FDuplicatedObjects& Objects; // 0x6c
    const TArray<BYTE>& Bytes;   // 0x70
    INT Offset = 0;              // 0x74
};

}

// 822a9818: the components in an object by the names of their templates
void UObject::CollectComponents(TMap<FName, UComponent*>& components)
{
    TArray<UComponent*> list;
    CollectComponents(list, 0);
    components = TMap<FName, UComponent*>();
    for (INT i = 0; i < list.Num(); i++)
        components.Set(TemplateNameOf(list(i)), list(i));
}

UObject* FDuplicateWriter::AddObject(UObject* source, UObject* copy)
{
    FDuplicatedObject* info = new FDuplicatedObject;
    Objects.Set(source, info);
    info->Copy = copy;

    TMap<FName, UComponent*> components;
    source->CollectComponents(components);
    for (INT i = 0; i < components.Num(); i++) {
        UComponent* const component = components.Pairs(i).Value;
        UObject* const componentCopy = GetCopy(component);
        info->Components.Set(components.Pairs(i).Key, componentCopy ? static_cast<UComponent*>(componentCopy) : component);
    }
    Unserialized.AddItem(source);
    return copy;
}

UObject* FDuplicateWriter::GetCopy(UObject* object)
{
    if (!object)
        return nullptr;
    if (FDuplicatedObject* const* found = Objects.Find(object))
        return (*found)->Copy;
    UObject* const outer = GetCopy(object->Outer);
    if (!outer)
        return nullptr;
    return AddObject(object, UObject::StaticConstructObject(object->Class, outer, FName(*object->GetName()), object->ObjectFlags & FlagMask,
        object->ObjectArchetype, GError, INVALID_OBJECT, Graph));
}

UObject* UObject::StaticDuplicateObject(UObject* source, UObject* root, UObject* destOuter, const TCHAR* destName, QWORD flagMask)
{
    FName name = NAME_None;
    if (destName && appStrcmp(destName, TEXT("")))
        name = FName(destName);

    // components are not made while the copies are read, the values say which there are
    FObjectInstancingGraph graph;
    graph.InstanceComponents = 0;
    graph.Field18 = 0;
    graph.Field1C = 1;
    UObject* const dest = StaticConstructObject(source->Class, destOuter, name, source->ObjectFlags & flagMask, source->ObjectArchetype,
        GError, INVALID_OBJECT, &graph);

    FDuplicatedObjects objects;
    TArray<BYTE> bytes;
    FDuplicateWriter writer(objects, bytes, flagMask, &graph);
    writer.AddObject(source, dest);
    UObject* const rootCopy = writer.GetCopy(root);
    graph.SetDestinationRoot(dest, dest->ObjectArchetype);

    // writing an object can add more of them
    TArray<UObject*> serialized;
    while (writer.Unserialized.Num()) {
        UObject* const object = writer.Unserialized(writer.Unserialized.Num() - 1);
        writer.Unserialized.Remove(writer.Unserialized.Num() - 1);
        object->Serialize(writer);
        serialized.AddItem(object);
    }
    FDuplicateReader reader(objects, bytes);
    for (INT i = 0; i < serialized.Num(); i++)
        objects.FindRef(serialized(i))->Copy->Serialize(reader);

    for (INT i = 0; i < objects.Num(); i++) {
        UObject* const copy = objects.Pairs(i).Value->Copy;
        if (UComponent* component = Cast<UComponent>(copy)) {
            UComponent* const archetype = Cast<UComponent>(component->ObjectArchetype);
            if (archetype) {
                graph.SourceToDestinationMap.Set(archetype, component);
                if (!archetype->HasAnyFlags(RF_ClassDefaultObject))
                    graph.ComponentMap.Set(archetype, component);
            }
        } else if (copy)
            graph.SourceToDestinationMap.Set(copy->ObjectArchetype, copy);
    }

    graph.InstanceComponents = 1;
    graph.Field18 = 1;
    for (INT i = 0; i < objects.Num(); i++) {
        UObject* const copy = objects.Pairs(i).Value->Copy;
        copy->Class->InstanceComponentTemplates(reinterpret_cast<BYTE*>(copy), reinterpret_cast<BYTE*>(copy->ObjectArchetype), copy, &graph);
        copy->PostDuplicate();
        copy->PostLoad();
    }
    for (INT i = 0; i < objects.Num(); i++)
        delete objects.Pairs(i).Value;
    return rootCopy;
}
