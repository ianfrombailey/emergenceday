// the table of objects: making, finding, naming and destroying them.
#include "PortCensus.h"
#include "UnConfig.h"
#include "UnEditPropertyChain.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnObjectCollector.h"

TArray<UObject*> UObject::GObjObjects;
TArray<INT> UObject::GObjAvailable;
UObject* UObject::GObjHash[ObjectHashBins];
UObject* UObject::GObjHashOuter[ObjectHashBins];
UBOOL UObject::GObjInitialized;
INT UObject::GObjRegisterCount;
UClass* UObject::GObjAutoRegister;
UPackage* UObject::GObjTransientPkg;
TArray<ULinkerLoad*> UObject::GObjLoaders;
TArray<UObject*> UObject::GObjConstructedDuringAsyncLoading;
BYTE* UObject::PermanentObjectPool;
INT UObject::PermanentObjectPoolSize;
BYTE* UObject::PermanentObjectPoolTail;
INT UObject::GObjFirstGCIndex;
INT UObject::GObjLastNonGCIndex = -1;

FTransactionBase* GUndo;
FNetObjectNotify* GNetObjectNotify;
USystem* GSys;
DWORD GUglyHackFlags;
UBOOL GIsReplacingObject;
UBOOL GIsCriticalError;
UBOOL GIsAffectingClassDefaultObject;
UBOOL GIsAsyncLoading;
UBOOL GIsPlayInEditor;
FOutputDevice* GError;
FFeedbackContext* GWarn;
UBOOL GUseSeekFreePackageMap;
UBOOL GIsClient;
UBOOL GIsServer;

IMPLEMENT_CLASS(UObject)

static const TCHAR* const Uninitialized = TEXT("<uninitialized>");
// the state that survives when an object is made again in its old place
constexpr QWORD RF_KeptOnReplace = 0x0c00018000086000;
constexpr QWORD RF_NotOnDefaultObject = RF_NeedPostLoad | 1ull << 43;

static DWORD ObjectHash(const FName& name) { return (name.Index ^ name.Number) & (UObject::ObjectHashBins - 1); }

static DWORD ObjectOuterHash(const FName& name, const UObject* outer)
{
    return (name.Index ^ name.Number ^ static_cast<DWORD>(reinterpret_cast<uintptr_t>(outer))) & (UObject::ObjectHashBins - 1);
}

// 822a7c88, 822a8e90
UObject::~UObject()
{
    if (Index != -1 && GObjInitialized && !GIsCriticalError) {
        ConditionalDestroy();
        GObjObjects(Index) = nullptr;
        GObjAvailable.AddItem(Index);
    }
    delete StateFrame;
}

FName UObject::GetFName() const { return Index == -1 ? FName(Uninitialized) : Name; }

FString UObject::GetName() const { return Index == -1 ? FString(Uninitialized) : Name.ToString(); }

// 822a8698
FString UObject::GetPathName(const UObject* stopOuter) const
{
    FString result;
    if (this == stopOuter)
        return FString(TEXT("None"));
    if (Outer && Outer != stopOuter)
        result += *(Outer->GetPathName(stopOuter) + TEXT("."));
    result += *GetName();
    return result;
}

// 822a87a8
FString UObject::GetFullName(const UObject* object)
{
    if (!object)
        return FString(TEXT("None"));
    const FString path = object->GetPathName();
    const FString className = object->Class ? object->Class->GetName() : FString(TEXT("None"));
    return className + TEXT(" ") + *path;
}

// 822a88a8
UObject* UObject::GetOutermost()
{
    UObject* top = this;
    while (top->Outer)
        top = top->Outer;
    return top;
}

UBOOL UObject::IsA(const UClass* c) const
{
    for (const UField* s = Class; s; s = s->SuperField)
        if (s == c)
            return 1;
    return !c;
}

// 822b6e30
void UObject::MarkPackageDirty()
{
    if (UPackage* package = Cast<UPackage>(GetOutermost()))
        package->SetDirtyFlag(1);
}

// 822a8f48
void UObject::Modify(UBOOL alwaysMarkDirty)
{
    if (GUndo && ObjectFlags & RF_Transactional
        && !(static_cast<UPackage*>(GetOutermost())->PackageFlags & UPackage::PKG_PlayInEditor)) {
        MarkPackageDirty();
        GUndo->SaveObject(this);
        return;
    }
    if (alwaysMarkDirty)
        MarkPackageDirty();
}

// 822a8028
void UObject::PostLoad()
{
    const QWORD flags = ObjectFlags;
    ObjectFlags |= RF_DebugPostLoad;
    if (Class->HasAnyClassFlags(CLASS_PerObjectConfig) || flags & RF_PerObjectLocalized) {
        LoadConfig();
        LoadLocalized();
    }
}

// 822a8618
void UObject::SetNetIndex(INT index)
{
    if (index == NetIndex)
        return;
    UPackage* package = static_cast<UPackage*>(GetOutermost());
    if (package->PackageFlags & UPackage::PKG_ServerSideOnly)
        return;
    if (NetIndex != -1)
        package->RemoveNetObject(this);
    NetIndex = index;
    if (index != -1)
        package->AddNetObject(this);
}

// 822a8598
INT UObject::GetLinkerVersion() const
{
    if (Linker)
        return Linker->ArVer;
    // a package has no linker of its own
    if (!Outer)
        for (INT i = 0; i < GObjLoaders.Num(); i++)
            if (GObjLoaders(i)->LinkerRoot == this)
                return GObjLoaders(i)->ArVer;
    return GPackageFileVersion;
}

// 822a84e8
void UObject::BeginDestroy()
{
    UnhashObject();
    if (Linker)
        Linker->ExportMap(LinkerIndex).Object = nullptr;
    Linker = nullptr;
    LinkerIndex = -1;
    SetNetIndex(-1);
    ObjectFlags |= RF_DebugBeginDestroyed;
}

// 822a88d0
UBOOL UObject::ConditionalBeginDestroy()
{
    if (Index == -1 || ObjectFlags & RF_BeginDestroyed)
        return 0;
    ObjectFlags = (ObjectFlags & ~RF_DebugBeginDestroyed) | RF_BeginDestroyed;
    BeginDestroy();
    return 1;
}

// 822a8948
UBOOL UObject::ConditionalFinishDestroy()
{
    if (Index == -1 || ObjectFlags & RF_FinishDestroyed)
        return 0;
    ObjectFlags = (ObjectFlags & ~RF_DebugFinishDestroyed) | RF_FinishDestroyed;
    FinishDestroy();
    return 1;
}

// 822a89b8: destroys at once and waits for whatever still uses the object
void UObject::ConditionalDestroy()
{
    if (ObjectFlags & RF_FinishDestroyed)
        return;
    ConditionalBeginDestroy();
    while (!IsReadyForFinishDestroy())
        appSleep(0);
    ConditionalFinishDestroy();
}

// 824e73a0
void UObject::FinishDestroy()
{
    ObjectFlags |= RF_DebugFinishDestroyed;
    ExitProperties(reinterpret_cast<BYTE*>(this), Class);
}

// 822a8a40
void UObject::ConditionalPostLoad()
{
    if (!(ObjectFlags & RF_NeedPostLoad))
        return;
    ObjectFlags &= ~(RF_NeedPostLoad | RF_DebugPostLoad);
    if (ObjectArchetype)
        ObjectArchetype->ConditionalPostLoad();
    ConditionalPostLoadSubobjects();
    PostLoad();
}

// 822ae638
void UObject::LanguageChange() { LoadLocalized(); }

// 822ae1a8
void UObject::ExitProperties(BYTE* data, UClass* c)
{
    for (UProperty* p = c->ConstructorLink; p; p = p->ConstructorLinkNext)
        if (!(p->ObjectFlags & RF_NeedLoad))
            p->DestroyValue(p->ValuePtr(data));
}

// 822ae228
void UObject::InitClassDefaultObject(UClass* c)
{
    UClass* super = c->GetSuperClass();
    if (ObjectFlags & RF_InitializedProps)
        ExitProperties(reinterpret_cast<BYTE*>(this), Class);
    ObjectFlags |= RF_InitializedProps;
    InitProperties(reinterpret_cast<BYTE*>(this), super, nullptr, 0, nullptr, nullptr, nullptr);
}

// 822adf28: subobjectRoot may be ANY_PACKAGE for the object itself
void UObject::InitProperties(BYTE* data, UClass* c, BYTE* defaults, INT defaultsCount, UObject* destObject,
    UObject* subobjectRoot, FObjectInstancingGraph* graph)
{
    if (!defaults && c && c->ClassDefaultObject && c->GetPropertiesSize()) {
        defaults = reinterpret_cast<BYTE*>(c->GetDefaultObject());
        defaultsCount = c->ClassDefaultObject ? c->GetPropertiesSize() : 0;
    }
    // everything after the members of UObject
    const INT header = static_cast<INT>(reinterpret_cast<BYTE*>(&reinterpret_cast<UObject*>(data)->ObjectArchetype + 1) - data);
    if (defaults && defaultsCount > header)
        memcpy(data + header, defaults + header, defaultsCount - header);

    if (subobjectRoot == ANY_PACKAGE)
        subobjectRoot = destObject;
    if (!c)
        return;

    constexpr QWORD notCopied = CPF_Transient | CPF_DuplicateTransient;
    if (subobjectRoot) {
        BYTE* classDefaults = reinterpret_cast<BYTE*>(c->GetDefaultObject());
        for (FPropertyIterator p(destObject->Class); p; ++p) {
            if (!(p->PropertyFlags & notCopied))
                continue;
            BYTE* dest = p->ValuePtr(data);
            const BYTE* source = p->ValuePtr(classDefaults);
            if (p->Class->HasAnyClassFlags(CLASS_IsAUBoolProperty)) {
                p->CopyCompleteValue(dest, source);
            } else if (p->PropertyFlags & CPF_NeedCtorLink) {
                memset(dest, 0, p->GetSize());
                p->CopyCompleteValue(dest, source, subobjectRoot, destObject, graph);
            } else {
                memcpy(dest, source, p->GetSize());
            }
        }
    }
    if (!defaults)
        return;
    // the plain copy above shares the memory of these with the defaults
    for (UProperty* p = c->ConstructorLink; p; p = p->ConstructorLinkNext) {
        if (p->Offset >= defaultsCount || (subobjectRoot && p->PropertyFlags & notCopied))
            continue;
        BYTE* dest = p->ValuePtr(data);
        memset(dest, 0, p->GetSize());
        p->CopyCompleteValue(dest, p->ValuePtr(defaults), subobjectRoot ? subobjectRoot : destObject, destObject, graph);
    }
}

// 822b4f80
void UObject::UnhashObject()
{
    for (UObject** link = &GObjHash[ObjectHash(Name)]; *link; link = &(*link)->HashNext) {
        if (*link == this) {
            *link = HashNext;
            break;
        }
    }
    for (UObject** link = &GObjHashOuter[ObjectOuterHash(Name, Outer)]; *link; link = &(*link)->HashOuterNext) {
        if (*link == this) {
            *link = HashOuterNext;
            break;
        }
    }
}

void UObject::HashObject()
{
    UObject*& head = GObjHash[ObjectHash(Name)];
    HashNext = head;
    head = this;
    UObject*& outerHead = GObjHashOuter[ObjectOuterHash(Name, Outer)];
    HashOuterNext = outerHead;
    outerHead = this;
}

// 822b5048
void UObject::AddObject(INT index)
{
    if (index == -1) {
        // the first part of the table is for objects that are never collected
        if (ObjectFlags & RF_DisregardForGC && ++GObjLastNonGCIndex < GObjFirstGCIndex)
            index = GObjLastNonGCIndex;
        else if (GObjAvailable.Num()) {
            index = GObjAvailable(GObjAvailable.Num() - 1);
            GObjAvailable.Remove(GObjAvailable.Num() - 1);
        } else
            index = GObjObjects.AddZeroed();
    }
    if (index >= GObjFirstGCIndex)
        ObjectFlags &= ~RF_DisregardForGC;
    GObjObjects(index) = this;
    Index = index;
    HashObject();
}

// 822ae510: only classes made by native code get here
void UObject::Register()
{
    UStruct* native = static_cast<UStruct*>(this);
    Outer = CreatePackage(nullptr, native->NativePackageName);
    Name = FName(native->NativeName);
    LinkerIndex = -1;
    NetIndex = -1;
    AddObject(-1);
}

static UBOOL Matches(const UObject* object, const UClass* c, const FName& name, UBOOL exactClass, QWORD exclusiveFlags)
{
    if (object->GetFName() != name || object->HasAnyFlags(exclusiveFlags))
        return 0;
    if (!c)
        return 1;
    return exactClass ? object->Class == c : object->IsA(c);
}

// 822ada90
UObject* UObject::StaticFindObjectFast(UClass* c, UObject* outer, FName name, UBOOL exactClass, UBOOL anyPackage,
    QWORD exclusiveFlags)
{
    if (outer) {
        for (UObject* o = GObjHashOuter[ObjectOuterHash(name, outer)]; o; o = o->HashOuterNext)
            if (o->Outer == outer && Matches(o, c, name, exactClass, exclusiveFlags))
                return o;
        return nullptr;
    }
    for (UObject* o = GObjHash[ObjectHash(name)]; o; o = o->HashNext)
        if ((anyPackage || !o->Outer) && Matches(o, c, name, exactClass, exclusiveFlags))
            return o;
    return nullptr;
}

// 822adcf0
UObject* UObject::StaticFindObject(UClass* c, UObject* outer, const TCHAR* name, UBOOL exactClass)
{
    const UBOOL anyPackage = outer == ANY_PACKAGE;
    UObject* package = anyPackage ? nullptr : outer;
    FString text(name);
    if (!ResolveName(package, text, 0, 0))
        return nullptr;
    // objects still loading in the background are not to be found
    return StaticFindObjectFast(c, package, FName(*text), exactClass, anyPackage, GIsAsyncLoading ? 0 : RF_AsyncLoading);
}

// 822b4ed0
FName UObject::MakeUniqueObjectName(UObject* outer, UClass* c)
{
    FName name = c->GetFName();
    do
        name.Number = ++c->ClassUnique;
    while (StaticFindObjectFast(nullptr, outer, name, 0, outer == ANY_PACKAGE));
    return name;
}

// 822b3d30: takes the packages off the front of name and gives the innermost one.
// a name like engine-ini:Section.Key is first read from that settings file.
UBOOL UObject::ResolveName(UObject*& package, FString& name, UBOOL create, UBOOL throws)
{
    static const struct {
        const TCHAR* Prefix;
        const TCHAR* File;
    } configs[] = { { TEXT("engine-ini:"), GEngineIni }, { TEXT("game-ini:"), GGameIni },
        { TEXT("input-ini:"), GInputIni }, { TEXT("editor-ini:"), GEditorIni } };
    for (const auto& config : configs) {
        if (appStrnicmp(*name, config.Prefix, appStrlen(config.Prefix)))
            continue;
        if (name.InStr(TEXT(".")) == -1)
            break;
        FString section = name.Mid(name.InStr(TEXT(":")) + 1);
        FString key;
        const INT dot = section.InStr(TEXT("."), 1);
        if (dot != -1) {
            key = section.Mid(dot + 1);
            section = section.Left(dot);
        }
        FString value;
        if (!GConfig->GetString(*section, *key, value, config.File)) {
            if (throws == 1) {
                const FString message = Printf(*LocalizeError(TEXT("ConfigNotFound")), *name, *section, *key);
                appErrorf(*Printf(TEXT(" %s %s "), *message, config.File));
            }
            return 0;
        }
        name = value;
        break;
    }

    // Class'Package.Name' becomes Package.Name
    const INT quote = name.InStr(TEXT("'"));
    if (quote != -1) {
        const INT end = name.InStr(TEXT("'"), 1);
        if (quote < end)
            name = name.Mid(quote + 1, end - quote - 1);
    }

    for (INT dot; (dot = name.InStr(TEXT("."))) != -1; name = name.Mid(dot + 1)) {
        const FString part = name.Left(dot);
        if (create) {
            package = CreatePackage(package, *part);
            continue;
        }
        UObject* found = StaticFindObject(UPackage::StaticClass(), package, *part);
        if (!found)
            found = StaticFindObject(UObject::StaticClass(), package ? package : ANY_PACKAGE, *part);
        if (!found)
            return 0;
        package = found;
    }
    return 1;
}

// 822b3b98: finds the package or makes it. without a name it gets a new one.
UPackage* UObject::CreatePackage(UObject* outer, const TCHAR* name)
{
    FString text = name ? FString(name) : MakeUniqueObjectName(outer, UPackage::StaticClass()).ToString();
    ResolveName(outer, text, 1, 0);
    if (!appStricmp(*text, TEXT("None")))
        return nullptr;
    UObject* package = StaticFindObject(UPackage::StaticClass(), outer, *text);
    if (!package) {
        package = StaticAllocateObject(UPackage::StaticClass(), outer, FName(*text), RF_Public, nullptr, GError, nullptr,
            nullptr, nullptr);
        if (package)
            UPackage::InternalConstructor(package);
    }
    return static_cast<UPackage*>(package);
}

// 822b5170: makes an object or makes one of the same name again in its old memory. the class constructor still has to run.
UObject* UObject::StaticAllocateObject(UClass* c, UObject* outer, FName name, QWORD flags, UObject* archetype,
    FOutputDevice* error, void* memory, UObject* subobjectRoot, FObjectInstancingGraph* graph)
{
    const UBOOL isDefaultObject = (flags & RF_ClassDefaultObject) != 0;
    if (!c) {
        error->Logf(TEXT("Empty class for object %s"), *name.ToString());
        return nullptr;
    }
    if (c->Index == -1 && !GObjRegisterCount) {
        error->Logf(TEXT("Unregistered class for %s"), *name.ToString());
        return nullptr;
    }
    if (c->HasAnyClassFlags(CLASS_Abstract) && !isDefaultObject) {
        error->Logf(*LocalizeError(TEXT("Abstract")), *name.ToString(), *c->GetName());
        return nullptr;
    }
    if (!outer) {
        if (c != UPackage::StaticClass()) {
            error->Logf(*LocalizeError(TEXT("NotPackaged")), *c->GetName(), *name.ToString());
            return nullptr;
        }
        if (name == NAME_None) {
            error->Logf(*LocalizeError(TEXT("PackageNamedNone")));
            return nullptr;
        }
    } else if (!outer->IsA(c->ClassWithin) && !isDefaultObject) {
        error->Logf(*LocalizeError(TEXT("NotWithin")), *c->GetName(), *name.ToString(), *outer->Class->GetName(),
            c->ClassWithin ? *c->ClassWithin->GetName() : TEXT("None"));
        return nullptr;
    }

    if (isDefaultObject) {
        name = FName(*(FString(TEXT("Default__")) + (c->Index == -1 ? c->NativeName : *c->Name.ToString())));
    } else {
        // the script of a native class no longer matches the c++ class
        for (UField* s = c; s; s = s->SuperField)
            if (s->ObjectFlags & RF_MisalignedObject)
                appErrorf(*LocalizeError(TEXT("NativeRebuildRequired")), *c->GetName());
    }

    UObject* object = nullptr;
    if (name == NAME_None)
        name = MakeUniqueObjectName(outer, c);
    else
        object = StaticFindObjectFast(c, outer, name);
    UClass* replacedClass = object && object->Class == UClass::StaticClass() ? static_cast<UClass*>(object) : nullptr;

    ULinkerLoad* linker = nullptr;
    INT linkerIndex = -1;
    INT index = -1;
    INT netIndex = -1;
    // what a class keeps when it is made again
    UClass* classWithin = nullptr;
    DWORD classFlags = 0;
    BYTE classPlatformFlags = 0;
    void (*classConstructor)(void*) = nullptr;
    void (UObject::*classStaticConstructor)() = nullptr;
    void (UObject::*classInitializeValues)() = nullptr;
    UObject* classDefaultObject = nullptr;

    if (!object) {
        const INT size = c->GetPropertiesSize();
        const size_t alignment = c->MinAlignment < 9 ? 8 : c->MinAlignment;
        const auto align = [alignment](size_t value) { return (value + alignment - 1) & ~(alignment - 1); };
        object = static_cast<UObject*>(memory);
        if (!object) {
            BYTE* tail = reinterpret_cast<BYTE*>(align(reinterpret_cast<uintptr_t>(PermanentObjectPoolTail)));
            if (flags & RF_DisregardForGC && tail + size <= PermanentObjectPool + PermanentObjectPoolSize) {
                object = reinterpret_cast<UObject*>(tail);
                PermanentObjectPoolTail = tail + size;
            } else {
                CENSUS_OWNER("objects themselves");
                object = static_cast<UObject*>(appMalloc(static_cast<DWORD>(align(size))));
            }
        }
        if (c->Index != -1 && !archetype && c != UObject::StaticClass())
            archetype = c->GetDefaultObject();
    } else {
        linker = object->Linker;
        linkerIndex = object->LinkerIndex;
        index = object->Index;
        netIndex = object->NetIndex;
        flags |= object->ObjectFlags & RF_KeptOnReplace;
        if (object->ObjectFlags & RF_ClassDefaultObject) {
            object->ObjectFlags = (object->ObjectFlags | flags) & ~RF_NotOnDefaultObject;
            return object;
        }
        if (!archetype)
            archetype = object->ObjectArchetype ? object->ObjectArchetype : object->Class->GetDefaultObject();
        if (replacedClass) {
            classWithin = replacedClass->ClassWithin;
            classFlags = replacedClass->ClassFlags & CLASS_Abstract;
            classPlatformFlags = replacedClass->ClassPlatformFlags;
            classConstructor = replacedClass->ClassConstructor;
            classStaticConstructor = replacedClass->ClassStaticConstructor;
            classInitializeValues = replacedClass->ClassInitializeValues;
            if (replacedClass->ClassDefaultObject && replacedClass->GetPropertiesSize())
                classDefaultObject = replacedClass->GetDefaultObject();
        }
        GIsReplacingObject = 1;
        object->~UObject();
        GIsReplacingObject = 0;
        // the destructor has just made the index available. it is used again below.
        GObjAvailable.Remove(GObjAvailable.Num() - 1);
    }

    if (isDefaultObject)
        flags &= ~RF_NotOnDefaultObject;
    else if (c->HasAnyClassFlags(CLASS_Transient))
        flags |= RF_Transient;
    if (c->HasAnyClassFlags(CLASS_PerObjectConfig))
        flags |= RF_PerObjectLocalized;

    BYTE* data = reinterpret_cast<BYTE*>(object);
    memset(static_cast<void*>(object), 0, c->GetPropertiesSize());
    object->Index = -1;
    object->HashNext = nullptr;
    object->StateFrame = nullptr;
    object->Linker = linker;
    object->LinkerIndex = linkerIndex;
    object->Outer = outer;
    object->ObjectFlags = flags;
    object->Name = name;
    object->Class = c;
    object->ObjectArchetype = archetype;
    if (linker)
        linker->ExportMap(linkerIndex).Object = object;

    // a default object starts as a copy of the one of the super
    UClass* baseClass = flags & RF_ClassDefaultObject ? c->GetSuperClass() : c;
    if (!baseClass)
        baseClass = c;
    const INT defaultsCount = (archetype ? archetype->Class : baseClass)->GetPropertiesSize();
    if (graph) {
        if (!graph->DestinationRoot)
            graph->SetDestinationRoot(object, nullptr);
        else
            graph->SourceToDestinationMap.Set(archetype ? archetype : object->ObjectArchetype, object);
    }
    // 822adea8
    if (object->ObjectFlags & RF_InitializedProps)
        ExitProperties(data, object->Class);
    object->ObjectFlags |= RF_InitializedProps;
    InitProperties(data, baseClass, reinterpret_cast<BYTE*>(archetype), defaultsCount,
        object->ObjectFlags & RF_NeedLoad ? nullptr : object, subobjectRoot, graph);

    object->NetIndex = -1;
    object->SetNetIndex(netIndex);
    object->AddObject(index);

    if (replacedClass) {
        replacedClass->ClassWithin = classWithin;
        replacedClass->ClassConstructor = classConstructor;
        replacedClass->ClassStaticConstructor = classStaticConstructor;
        replacedClass->ClassInitializeValues = classInitializeValues;
        replacedClass->ClassDefaultObject = classDefaultObject;
        replacedClass->ClassFlags |= classFlags;
        replacedClass->ClassPlatformFlags |= classPlatformFlags;
    }
    if (GIsAsyncLoading) {
        object->ObjectFlags |= RF_AsyncLoading;
        GObjConstructedDuringAsyncLoading.AddItem(object);
    }
    return object;
}

// 822b5e38
UObject* UObject::StaticConstructObject(UClass* c, UObject* outer, FName name, QWORD flags, UObject* archetype,
    FOutputDevice* error, UObject* subobjectRoot, FObjectInstancingGraph* graph)
{
    FObjectInstancingGraph* ownGraph = nullptr;
    if (!graph && c->HasAnyClassFlags(CLASS_HasComponents))
        graph = ownGraph = new (appMalloc(sizeof(FObjectInstancingGraph))) FObjectInstancingGraph;

    UObject* object = StaticAllocateObject(c, outer, name, flags, archetype, error, nullptr, subobjectRoot, graph);
    if (object) {
        const UBOOL wasAffecting = GIsAffectingClassDefaultObject;
        GIsAffectingClassDefaultObject = (flags & RF_ClassDefaultObject) != 0;
        void (*constructor)(void*) = c->ClassConstructor;
        for (UField* s = c; s; s = s->SuperField) {
            if (s->ObjectFlags & RF_MisalignedObject) {
                constructor = UObject::StaticClass()->ClassConstructor;
                break;
            }
        }
        constructor(object);
        GIsAffectingClassDefaultObject = wasAffecting;

        // objects that are about to be loaded get the rest from the loader
        if (!(flags & RF_NeedLoad)) {
            if (c->HasAnyClassFlags(CLASS_PerObjectConfig) && !(flags & (RF_ClassDefaultObject | RF_ArchetypeObject))) {
                object->LoadConfig();
                object->LoadLocalized();
            }
            if (c->HasAnyClassFlags(CLASS_HasComponents) && !(object->ObjectFlags & RF_ClassDefaultObject)
                && graph->InstanceComponents)
                c->InstanceComponentTemplates(reinterpret_cast<BYTE*>(object),
                    reinterpret_cast<const BYTE*>(object->ObjectArchetype), object, graph);
        }
    }
    if (ownGraph) {
        ownGraph->~FObjectInstancingGraph();
        appFree(ownGraph);
    }
    return object;
}

// 82411580
void FObjectInstancingGraph::SetDestinationRoot(UObject* destination, UObject* source)
{
    DestinationRoot = destination;
    SourceRoot = source ? source : destination->ObjectArchetype;
    SourceToDestinationMap.Set(SourceRoot, DestinationRoot);
    CreatingArchetype = (destination->ObjectFlags & RF_ArchetypeObject) != 0;
    UpdatingArchetype = CreatingArchetype && GUglyHackFlags & 4;
}

// 821bd890
void FObjectIterator::Advance()
{
    const QWORD skip = GIsAsyncLoading ? RF_Unreachable : RF_Unreachable | RF_AsyncLoading;
    while (++Index < UObject::GObjObjects.Num()) {
        const UObject* object = UObject::GObjObjects(Index);
        if (object && !object->HasAnyFlags(skip) && object->IsA(Class))
            return;
    }
}

// 822b9e88
FStateFrame::FStateFrame(UObject* object)
{
    Node = object ? object->Class : nullptr;
    Object = object;
    Code = nullptr;
    Locals = nullptr;
    StateNode = object->Class;
    ProbeMask = ~0ull;
}

// 822aa458
void UObject::InitExecution()
{
    delete StateFrame;
    StateFrame = new FStateFrame(this);
    ObjectFlags |= RF_HasStack;
}

// 822aaa60
UState* UObject::FindState(FName name) const
{
    for (FStateIterator state(Class); state; ++state)
        if (state->GetFName() == name)
            return *state;
    return nullptr;
}

// 822adde8
void UObject::InitializeProperties(UObject* source, FObjectInstancingGraph* graph)
{
    StaticConstructObject(Class, Outer, GetFName(), ObjectFlags, source ? source : ObjectArchetype, GError, this, graph);
}

// 822ade80
void UObject::SetArchetype(UObject* archetype, UBOOL reinitialize, FObjectInstancingGraph* graph)
{
    ObjectArchetype = archetype;
    if (reinitialize)
        InitializeProperties(nullptr, graph);
}

UBOOL UObject::IsNotSuperClass(const UClass* super) const { return Class->GetSuperClass() != super; }

// 822ae2a8: the part of the object that has the functions of a native interface, or the object itself
void* UObject::GetInterfaceAddress(const UClass* interface)
{
    if (!interface || !interface->HasAnyClassFlags(CLASS_Interface) || interface == UInterface::StaticClass())
        return nullptr;
    if (!interface->HasAnyClassFlags(CLASS_Native))
        return this;
    for (const UClass* c = Class; c; c = c->GetSuperClass())
        for (INT i = 0; i < c->Interfaces.Num(); i++) {
            const auto& pair = c->Interfaces.Pairs(i);
            if (pair.Key && pair.Key->IsChildOf(interface))
                return pair.Value ? reinterpret_cast<BYTE*>(this) + pair.Value->Offset : reinterpret_cast<BYTE*>(this);
        }
    return nullptr;
}

FReloadObjectArc* GReloadObjectArc;
FCallbackEvent* GCallbackEvent;

template <class... Args>
void FCallbackEvent::SendToAll(DWORD type, Args... args)
{
    // a device can take itself off the list
    for (INT i = 0; i < Devices[type].Num(); i++)
        Devices[type](i)->Send(type, args...);
}
void FCallbackEvent::Send(DWORD type, const TCHAR* text, UObject* object) { SendToAll(type, text, object); }
void FCallbackEvent::Send(DWORD type, FViewport* viewport, DWORD message) { SendToAll(type, viewport, message); }
void FCallbackEvent::Send(DWORD type, UObject* object) { SendToAll(type, object); }
void FCallbackEvent::Send(DWORD type, FEdMode* mode) { SendToAll(type, mode); }
void FCallbackEvent::Send(DWORD type, const FVector& position) { SendToAll<const FVector&>(type, position); }
void FCallbackEvent::Send(DWORD type, DWORD flag) { SendToAll(type, flag); }
void FCallbackEvent::Send(DWORD type) { SendToAll(type); }

void FCallbackEvent::Unregister(DWORD type, FCallbackEventDevice* device)
{
    for (INT i = Devices[type].Num() - 1; i >= 0; i--)
        if (Devices[type](i) == device)
            Devices[type].Remove(i);
}

void FCallbackEvent::UnregisterAll(FCallbackEventDevice* device)
{
    for (DWORD type = 0; type < EventCount; type++)
        Unregister(type, device);
}


// stores or restores the own values of the objects that take theirs from object
void UObject::ReloadDependentObjects()
{
    TArray<UObject*> dependent;
    for (FObjectIterator it; it; ++it) {
        it->ObjectFlags &= ~(RF_TagImp | RF_TagExp);
        if (*it != this && it->IsA(Class) && (!HasAnyFlags(RF_ArchetypeObject) || it->ObjectArchetype == this))
            dependent.AddItem(*it);
    }
    for (INT i = 0; i < dependent.Num(); i++) {
        UObject* object = dependent(i);
        object->ObjectFlags |= RF_Transactional;
        object->PreEditChange(nullptr);
        GReloadObjectArc->SerializeObject(object);
        object->PostEditChange(nullptr);
    }
}

void UObject::PreEditChange(UProperty* property)
{
    if (HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject)) {
        ObjectFlags |= RF_Transactional;
        if (GReloadObjectArc && property)
            ReloadDependentObjects();
    }
    Modify();
}

void UObject::PostEditChange(UProperty* property)
{
    GCallbackEvent->Send(0x20, static_cast<UObject*>(this));
    if (HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject) && GReloadObjectArc && property)
        ReloadDependentObjects();
}

// 822a84b8
void UObject::PreEditChangeChain(FEditPropertyChain& chain) { PreEditChange(chain.ActivePropertyNode->Property); }
// 822a84d0
void UObject::PostEditChangeChain(FEditPropertyChain& chain) { PostEditChange(chain.ActivePropertyNode->Property); }

// 822b68d0
UObject* UObject::CreateArchetype(const TCHAR* name, UObject* outer, UObject* alternateArchetype, FObjectInstancingGraph* graph)
{
    QWORD flags = RF_Public | RF_ArchetypeObject;
    // one that is not part of an other archetype stays without references
    if (outer->IsA(UPackage::StaticClass()))
        flags |= RF_Standalone;
    UObject* const archetype = StaticConstructObject(Class, outer, FName(name), flags, this, GError, INVALID_OBJECT, graph);
    UObject* const parent = alternateArchetype ? alternateArchetype : ObjectArchetype;
    if (parent != archetype)
        archetype->SetArchetype(parent);
    return archetype;
}

// 822b69d0: the archetype is made again in its place, with the object as the template
void UObject::UpdateArchetype()
{
    const DWORD oldFlags = GUglyHackFlags;
    GUglyHackFlags |= 4;
    FObjectInstancingGraph graph;
    graph.SetDestinationRoot(ObjectArchetype, this);
    TArray<UObject*> references;
    FArchiveObjectReferenceCollector collector(references);
    Serialize(collector);

    UObject* const archetype = CreateArchetype(*ObjectArchetype->GetName(), ObjectArchetype->Outer, ObjectArchetype->ObjectArchetype, &graph);
    archetype->Class->InstanceComponentTemplates(reinterpret_cast<BYTE*>(archetype), reinterpret_cast<BYTE*>(this), archetype, &graph);
    TArray<UObject*> instances;
    graph.RetrieveObjectInstances(archetype, instances);
    for (INT i = 0; i < instances.Num(); i++) {
        UObject* const instance = instances(i);
        UObject* source = nullptr;
        for (INT k = 0; k < graph.SourceToDestinationMap.Num() && !source; k++)
            if (graph.SourceToDestinationMap.Pairs(k).Value == instance)
                source = graph.SourceToDestinationMap.Pairs(k).Key;
        instance->Class->InstanceComponentTemplates(reinterpret_cast<BYTE*>(instance), reinterpret_cast<BYTE*>(source), instance, &graph);
    }
    GUglyHackFlags = oldFlags;
}

static UBOOL IsInside(const UObject* object, const UObject* outer)
{
    for (const UObject* o = object->Outer; o; o = o->Outer)
        if (o == outer)
            return 1;
    return 0;
}

// 82411b18
void FObjectInstancingGraph::RetrieveObjectInstances(UObject* searchOuter, TArray<UObject*>& instances) const
{
    if (!DestinationRoot || !searchOuter || (searchOuter != DestinationRoot && !IsInside(searchOuter, DestinationRoot)))
        return;
    for (INT i = 0; i < SourceToDestinationMap.Num(); i++)
        if (IsInside(SourceToDestinationMap.Pairs(i).Value, searchOuter))
            instances.AddUniqueItem(SourceToDestinationMap.Pairs(i).Value);
}
