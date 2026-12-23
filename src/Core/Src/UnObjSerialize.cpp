// reading and writing objects.
#include "UnLinker.h"
#include "UnMisc.h"

UBOOL IsTemplate(const UObject* object, QWORD flags)
{
    for (; object; object = object->Outer)
        if (object->HasAnyFlags(flags))
            return 1;
    return 0;
}

// 822a9008
static FArchive& operator<<(FArchive& ar, FStateFrame::FPushedState& state)
{
    INT offset = ar.ArIsSaving ? static_cast<INT>(state.Code - state.Node->Script.GetData()) : -1;
    SerializeObject(ar, state.State);
    SerializeObject(ar, state.Node);
    ar << offset;
    if (offset != -1)
        state.Code = state.Node->Script.GetData() + offset;
    return ar;
}

void UObject::SerializeNetIndex(FArchive& ar)
{
    if (ar.ArPortFlags & 0x800)
        return;
    INT index = NetIndex;
    if (ar.ArVer >= 0x142)
        ar << index;
    else if (Linker && LinkerIndex != -1)
        index = LinkerIndex;
    else
        return;
    SetNetIndex(index);
}

// 822a9148
void UObject::Serialize(FArchive& ar)
{
    ObjectFlags |= RF_DebugSerialize;
    const UBOOL isClass = Class == UClass::StaticClass();
    if (!isClass) {
        ar.Preload(Class);
        if (ar.ArIsLoading)
            Class->PropagateStructDefaults();
        if (!HasAnyFlags(RF_ClassDefaultObject) && Class->ClassDefaultObject && Class->GetPropertiesSize() > 0)
            ar.Preload(Class->GetDefaultObject());
    }

    if (!ar.ArIsLoading && !ar.ArIsSaving) {
        ar << Name;
        ar.ArAllowEliminatingReferences--;
        if (!ar.ArIgnoreOuterRef)
            ar << Outer;
        ar.ArAllowEliminatingReferences++;
        if (!ar.ArIgnoreClassRef)
            SerializeObject(ar, Class);
        SerializeObject(ar, Linker);
        if (!ar.ArIgnoreArchetypeRef) {
            ar.ArAllowEliminatingReferences--;
            ar << ObjectArchetype;
            ar.ArAllowEliminatingReferences++;
        }
    }

    if (!HasAnyFlags(RF_HasStack)) {
        delete StateFrame;
        StateFrame = nullptr;
    } else {
        if (!StateFrame)
            StateFrame = new FStateFrame(this);
        SerializeObject(ar, StateFrame->Node);
        SerializeObject(ar, StateFrame->StateNode);
        ar << StateFrame->ProbeMask << StateFrame->LatentAction << StateFrame->StateStack;
        if (!StateFrame->Node) {
            StateFrame->Code = nullptr;
        } else {
            ar.Preload(StateFrame->Node);
            INT offset = StateFrame->Code ? static_cast<INT>(StateFrame->Code - StateFrame->Node->Script.GetData()) : -1;
            ar << offset;
            StateFrame->Code = offset != -1 ? StateFrame->Node->Script.GetData() + offset : nullptr;
        }
    }

    if (IsA(UComponent::StaticClass()))
        static_cast<UComponent*>(this)->PreSerialize(ar);
    SerializeNetIndex(ar);

    BYTE* data = reinterpret_cast<BYTE*>(this);
    if (!isClass) {
        const UBOOL isDefault = HasAnyFlags(RF_ClassDefaultObject);
        BYTE* archetype = reinterpret_cast<BYTE*>(ObjectArchetype);
        if (ar.ArIsLoading || ar.ArIsSaving) {
            ar.ArSerializingDefaults += isDefault;
            UStruct* defaultsStruct = isDefault ? Class->GetSuperClass() : Class;
            Class->SerializeTaggedProperties(ar, data, defaultsStruct, archetype);
            ar.ArSerializingDefaults -= isDefault;
        } else if (ar.ArPortFlags) {
            Class->SerializeBinEx(ar, data, archetype, archetype ? ObjectArchetype->Class->GetPropertiesSize() : 0);
        } else {
            Class->SerializeBin(ar, data, 0);
        }
    }
    const INT size = Class->GetPropertiesSize();
    ar.CountBytes(size, size);
}

FComponentCollector::FComponentCollector(TArray<UComponent*>& components, UObject* limitOuter, UBOOL directOnly, UBOOL recursive)
    : Components(components), LimitOuter(limitOuter), DirectOnly(directOnly), Recursive(recursive)
{
    ArIsObjectReferenceCollector = 1;
    ArIgnoreArchetypeRef = 1;
}

FArchive& FComponentCollector::operator<<(UObject*& object)
{
    if (!object)
        return *this;
    if (LimitOuter && object->Outer != LimitOuter) {
        if (DirectOnly)
            return *this;
        const UObject* outer = object->Outer;
        while (outer && outer != LimitOuter)
            outer = outer->Outer;
        if (!outer)
            return *this;
    }
    if (object->IsA(UComponent::StaticClass()))
        Components.AddUniqueItem(static_cast<UComponent*>(object));
    if (Recursive && Visited.FindItem(object) == -1) {
        Visited.AddItem(object);
        object->Serialize(*this);
    }
    return *this;
}

void UObject::CollectComponents(TArray<UComponent*>& components, UBOOL directOnly)
{
    components.Empty();
    FComponentCollector collector(components, this, directOnly, 1);
    Serialize(collector);
}

UComponent* UObject::FindComponent(FName name, UBOOL recursive)
{
    if (!Class->HasAnyClassFlags(CLASS_HasComponents))
        return nullptr;
    UObject* root = this;
    while (root->Outer && root->Outer->Class != UPackage::StaticClass())
        root = root->Outer;
    TArray<UComponent*> components;
    FComponentCollector collector(components, root, 0, recursive);
    Serialize(collector);
    for (INT i = 0; i < components.Num(); i++)
        if (components(i)->TemplateName == name)
            return components(i);
    if (HasAnyFlags(RF_ClassDefaultObject))
        return static_cast<UComponent*>(Class->ComponentNameToDefaultObjectMap.FindRef(name));
    return nullptr;
}

// 822a8ac0: gives a loaded object its own copies of what its archetype holds
void UObject::ConditionalPostLoadSubobjects(FObjectInstancingGraph* graph)
{
    if (!HasAnyFlags(RF_NeedPostLoadSubobjects))
        return;
    if (IsTemplate(this, RF_ClassDefaultObject)) {
        ObjectFlags &= ~RF_NeedPostLoadSubobjects;
        return;
    }
    // the outer goes first, and may do this one with it
    if (Outer && Outer->HasAnyFlags(RF_NeedPostLoadSubobjects)) {
        if (Outer->HasAnyFlags(RF_NeedPostLoad))
            Outer->ConditionalPostLoad();
        else
            Outer->ConditionalPostLoadSubobjects();
    }
    if (!HasAnyFlags(RF_NeedPostLoadSubobjects))
        return;
    ObjectFlags &= ~RF_NeedPostLoadSubobjects;

    FObjectInstancingGraph own;
    own.SetDestinationRoot(this, nullptr);
    own.Field1C = 1;
    if (!graph)
        graph = &own;
    if (Class->HasAnyClassFlags(CLASS_HasInstancedProps) && !(GUglyHackFlags & 1))
        Class->InstanceSubobjects(this, ObjectArchetype, this, graph);
    if (!Class->HasAnyClassFlags(CLASS_HasComponents))
        return;

    TArray<UComponent*> components;
    CollectComponents(components, 0);
    if (GetLinkerVersion() < 0x135) {
        const FObjectExport& own = Linker->ExportMap(LinkerIndex);
        for (INT i = 0; i < own.ComponentMap.Pairs.Num(); i++) {
            UObject* made = Linker->CreateExport(own.ComponentMap.Pairs(i).Value);
            if (!made || !made->IsA(UComponent::StaticClass()))
                continue;
            if (!HasAnyFlags(RF_Public) && made->HasAnyFlags(RF_Public)) {
                made->ObjectFlags &= ~RF_Public;
                made->MarkPackageDirty();
            }
            components.AddUniqueItem(static_cast<UComponent*>(made));
        }
    }
    for (INT i = 0; i < components.Num(); i++) {
        UObject* source = components(i)->ObjectArchetype;
        if (!source || !source->IsA(UComponent::StaticClass()))
            continue;
        graph->SourceToDestinationMap.Set(source, components(i));
        if (!source->HasAnyFlags(RF_ClassDefaultObject))
            graph->ComponentMap.Set(source, components(i));
    }
    Class->InstanceComponentTemplates(reinterpret_cast<BYTE*>(this), reinterpret_cast<BYTE*>(ObjectArchetype), this, graph);
}

// 82411050: the component this one is a copy of. the original also looks in TemplateOwnerClass, and drops the result.
UComponent* UComponent::ResolveSourceDefaultObject()
{
    return Outer->ObjectArchetype->FindComponent(TemplateName == NAME_None ? GetFName() : TemplateName, 1);
}

// 82411178
void UComponent::PreSerialize(FArchive& ar)
{
    SerializeObject(ar, TemplateOwnerClass);
    if (IsTemplate(this, RF_ClassDefaultObject) || !ar.ArIsPersistent) {
        ar << TemplateName;
    } else if (ar.ArIsLoading && ar.ArVer < 0x10b) {
        FName old{};
        ar << old;
    }
    if (!ar.ArIsLoading || !ar.ArIsPersistent)
        return;

    if (!TemplateOwnerClass) {
        if (TemplateName != NAME_None || !IsTemplate(this, RF_ClassDefaultObject | RF_ArchetypeObject))
            return;
        if (UComponent* source = ResolveSourceDefaultObject()) {
            ar.Preload(source);
            SetArchetype(source, 1);
            if (TemplateName != NAME_None)
                MarkPackageDirty();
        }
        return;
    }

    // its archetype was not saved, or its class asks for the one of the owner
    const auto takesNew = [this] { return ObjectArchetype->Class->HasAnyClassFlags(CLASS_TakesNewArchetype); };
    if (ObjectArchetype != Class->GetDefaultObject() && !takesNew())
        return;
    ar.Preload(TemplateOwnerClass);
    UComponent* source = ResolveSourceDefaultObject();
    if (!source) {
        ObjectFlags |= RF_ZombieComponent;
        return;
    }
    if (source == ObjectArchetype)
        return;
    ar.Preload(source);
    if (Class != source->Class && !takesNew())
        return;
    MarkPackageDirty();
    SetArchetype(source, 1);
}
