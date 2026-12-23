// the numbers under which both ends of a connection know objects and the members of classes.
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnProp.h"

constexpr DWORD CLASS_NativeReplication = 0x800;

FFieldNetCache* FClassNetCache::GetFromField(UObject* field)
{
    for (FClassNetCache* cache = this; cache; cache = cache->Super)
        if (FFieldNetCache** const found = cache->FieldMap.Find(field))
            return *found;
    return nullptr;
}

FFieldNetCache* FClassNetCache::GetFromIndex(INT index)
{
    for (FClassNetCache* cache = this; cache; cache = cache->Super)
        if (index >= cache->FieldsBase && index < cache->GetMaxIndex())
            return &cache->Fields(index - cache->FieldsBase);
    return nullptr;
}

FPackageInfo::FPackageInfo(UPackage* package)
    : Parent(package)
{
    if (!package)
        return;
    PackageName = package->GetFName();
    Guid = package->Guid;
    FileSize = package->FileSize;
    LocalGeneration = package->GenerationNetObjectCount.Num();
    PackageFlags = package->PackageFlags;
}

void UPackageMap::StaticConstructor()
{
    const INT list = Class->EmitStructArrayBegin(OffsetIn(this, &List), sizeof(FPackageInfo));
    Class->EmitObjectReference(offsetof(FPackageInfo, Parent));
    Class->EmitStructArrayEnd(list);
}

void UPackageMap::FinishDestroy()
{
    for (INT i = 0; i < ClassFieldIndices.Num(); i++)
        delete ClassFieldIndices.Pairs(i).Value;
    Super::FinishDestroy();
}

UBOOL UPackageMap::SupportsPackage(UObject* package)
{
    for (INT i = 0; i < List.Num(); i++)
        if (List(i).Parent == package)
            return 1;
    return 0;
}

// the text is sent, the number of the name stays apart from it
UBOOL UPackageMap::SerializeName(FArchive& ar, FName& name)
{
    if (ar.ArIsLoading) {
        FString text;
        INT number = 0;
        ar << text;
        ar << number;
        name = FName(*text, number, FNAME_Add, 1);
    } else if (ar.ArIsSaving) {
        FString text = FName::SafeString(name.Index);
        INT number = name.Number;
        ar << text;
        ar << number;
    }
    return 1;
}

void UPackageMap::RemoveClassNetCache(UObject* c)
{
    delete ClassFieldIndices.FindRef(c);
    ClassFieldIndices.Remove(c);
}

FClassNetCache* UPackageMap::GetClassNetCache(UClass* c)
{
    if (FClassNetCache* const known = ClassFieldIndices.FindRef(c))
        return known;
    if (!SupportsObject(c))
        return nullptr;

    FClassNetCache* const cache = ClassFieldIndices.Set(c, new FClassNetCache);
    cache->Class = c;
    if (UClass* const parent = c->GetSuperClass()) {
        cache->Super = GetClassNetCache(parent);
        cache->RepProperties = cache->Super->RepProperties;
        cache->RepConditionCount = cache->Super->RepConditionCount;
        cache->FieldsBase = cache->Super->GetMaxIndex();
    }

    // the places of the fields are kept by address, so the array may not grow later
    cache->Fields.Empty(c->NetFields.Num());
    for (INT i = 0; i < c->NetFields.Num(); i++) {
        UField* const field = c->NetFields(i);
        if (!SupportsObject(field))
            continue;
        // a property without an owner of its condition that is sent gets a condition of its own
        INT condition = -1;
        const UProperty* const property = Cast<UProperty>(field);
        if (property && (property->RepOwner == property || !SupportsObject(property->RepOwner)))
            condition = cache->RepConditionCount++;
        const INT index = cache->Fields.Num() + cache->FieldsBase;
        cache->Fields.AddItem({ field, index, condition });
    }
    for (INT i = 0; i < cache->Fields.Num(); i++)
        cache->FieldMap.Set(cache->Fields(i).Field, &cache->Fields(i));
    for (INT i = 0; i < cache->Fields.Num(); i++) {
        FFieldNetCache& entry = cache->Fields(i);
        UProperty* const property = Cast<UProperty>(entry.Field);
        if (!property)
            continue;
        if (entry.ConditionIndex == -1)
            entry.ConditionIndex = cache->GetFromField(property->RepOwner)->ConditionIndex;
        // native code decides about the properties of a class with native replication
        if (!(property->GetOwnerClass()->ClassFlags & CLASS_NativeReplication))
            cache->RepProperties.AddItem(&entry);
    }
    return cache;
}

// gives the objects of all packages their numbers. an older version on one side limits what can be named.
void UPackageMap::Compute()
{
    PackageListMap.Empty();
    INT next = 0;
    for (INT i = 0; i < List.Num(); i++) {
        FPackageInfo& info = List(i);
        info.ObjectBase = next;
        if (info.RemoteGeneration > 0) {
            if (const UPackage* const package = static_cast<UPackage*>(info.Parent)) {
                const TArray<INT>& counts = package->GenerationNetObjectCount;
                const auto countOf = [&](INT generation) { return generation - 1 < counts.Num() ? counts(generation - 1) : 0; };
                info.ObjectCount = countOf(info.LocalGeneration);
                if (info.RemoteGeneration < info.LocalGeneration)
                    info.ObjectCount = std::min(info.ObjectCount, countOf(info.RemoteGeneration));
                PackageListMap.Set(package->GetFName(), i);
            }
        }
        next += info.ObjectCount;
    }
}

void UPackageMap::AddNetPackages()
{
    List.Empty();
    PackageListMap.Empty();
    const TArray<UPackage*> packages = UPackage::NetPackages;
    for (INT i = 0; i < packages.Num(); i++)
        List.AddItem(FPackageInfo(packages(i)));
    Compute();
}

INT UPackageMap::AddPackage(UPackage* package)
{
    for (INT i = 0; i < List.Num(); i++) {
        FPackageInfo& info = List(i);
        if (info.Parent == package)
            return i;
        if (info.PackageName == package->GetFName() && info.Guid == package->Guid) {
            info.Parent = package;
            return i;
        }
    }
    List.AddItem(FPackageInfo(package));
    Compute();
    return List.Num() - 1;
}

void UPackageMap::AddPackageInfo(const FPackageInfo& info)
{
    INT index = 0;
    while (index < List.Num() && !(List(index).PackageName == info.PackageName && List(index).Guid == info.Guid))
        index++;
    if (index < List.Num()) {
        List(index).Parent = info.Parent;
        List(index).RemoteGeneration = info.RemoteGeneration;
        List(index).LocalGeneration = info.LocalGeneration;
    } else {
        List.AddItem(info);
    }
    Compute();
}

void UPackageMap::Copy(UPackageMap* other)
{
    List = other->List;
    PackageListMap = other->PackageListMap;
}

INT UPackageMap::ObjectToIndex(UObject* object)
{
    if (!object || object->NetIndex == -1)
        return -1;
    const INT* const index = PackageListMap.Find(object->GetOutermost()->GetFName());
    if (index && object->NetIndex < List(*index).ObjectCount)
        return List(*index).ObjectBase + object->NetIndex;
    return -1;
}

UObject* UPackageMap::IndexToObject(INT index, UBOOL bLoad)
{
    if (index < 0)
        return nullptr;
    for (INT i = 0; i < List.Num(); i++) {
        const FPackageInfo& info = List(i);
        if (index >= info.ObjectCount) {
            index -= info.ObjectCount;
            continue;
        }
        UPackage* const package = static_cast<UPackage*>(info.Parent);
        if (!package)
            return nullptr;
        const auto find = [&]() -> UObject* {
            UObject* const object = index < package->NetObjects.Num() ? package->NetObjects(index) : nullptr;
            return object && !(object->ObjectFlags & RF_AsyncLoading) ? object : nullptr;
        };
        UObject* const object = find();
        if (object || !bLoad)
            return object;
        // it may be on its way from the disk
        UObject::FlushAsyncLoading();
        return find();
    }
    return nullptr;
}

INT UPackageMap::FindPackage(UPackage* package) const
{
    if (const INT* const index = PackageListMap.Find(package->GetFName()))
        return *index;
    for (INT i = 0; i < List.Num(); i++)
        if (List(i).Parent == package)
            return i;
    return -1;
}

void UPackageMap::ForgetPackage(INT index)
{
    List(index).Parent = nullptr;
    List(index).RemoteGeneration = 0;
}

void UPackageMap::RemovePackage(UPackage* package, UBOOL bAllowEntryRemoval)
{
    const INT index = FindPackage(package);
    PackageListMap.Remove(package->GetFName());
    if (index == -1)
        return;
    if (bAllowEntryRemoval)
        List.Remove(index);
    else
        ForgetPackage(index);
}

void UPackageMap::RemovePackageByGuid(const FGuid& guid)
{
    for (INT i = 0; i < List.Num(); i++) {
        UObject* const package = List(i).Parent;
        if (!(List(i).Guid == guid) || !package)
            continue;
        ForgetPackage(i);
        PackageListMap.Remove(package->GetFName());
        return;
    }
}

UBOOL UPackageMap::RemovePackageOnlyIfSynced(UPackage* package)
{
    const INT index = FindPackage(package);
    if (index == -1)
        return 1;
    if (!List(index).RemoteGeneration)
        return 0;
    ForgetPackage(index);
    PackageListMap.Remove(package->GetFName());
    return 1;
}

static UBOOL IsInWorld(const UObject* object)
{
    for (const UObject* outer = object->Outer; outer; outer = outer->Outer)
        if (outer == GWorld)
            return 1;
    return 0;
}

// a client that has another world or has not loaded the level yet cannot know the object
static UBOOL ClientKnowsLevelOf(UNetConnection* connection, UObject* object)
{
    if (GWorld->NetDriver && GWorld->NetDriver->ServerConnection)
        return 1;
    if (!connection->ClientHasInitializedLevelFor(object))
        return 0;
    return connection->ClientWorldPackageName == GWorld->GetOutermost()->GetFName() || !IsInWorld(object);
}

// actors that were made in play are named by the number of their channel
static AActor* GetPlayActor(UObject* object)
{
    AActor* const actor = Cast<AActor>(object);
    return actor && !(actor->ObjectFlags & (RF_ClassDefaultObject | RF_ArchetypeObject)) ? actor : nullptr;
}

UBOOL UPackageMapLevel::CanSerializeObject(UObject* object)
{
    if (AActor* const actor = GetPlayActor(object)) {
        if (!actor->bStatic && !actor->bNoDelete)
            return Connection->ActorChannels.Find(actor) != nullptr;
        return (GWorld->NetDriver && GWorld->NetDriver->ServerConnection) || Connection->ClientHasInitializedLevelFor(actor);
    }
    return !object || ClientKnowsLevelOf(Connection, object);
}

static AActor* GetChannelActor(UNetConnection* connection, DWORD index)
{
    const UChannel* const channel = index < DWORD(UNetConnection::MAX_CHANNELS) ? connection->Channels[index] : nullptr;
    if (!channel || channel->ChType != CHTYPE_Actor || channel->Closing)
        return nullptr;
    return static_cast<const UActorChannel*>(channel)->Actor;
}

// objects of a level that is not in the world yet may not be used
static UBOOL IsInVisibleLevel(UObject* object)
{
    if (!GWorld)
        return 1;
    ULevel* level = nullptr;
    for (UObject* outer = object; outer && !level; outer = outer->Outer)
        level = Cast<ULevel>(outer);
    if (!level || level == GWorld->PersistentLevel)
        return 1;
    const TArray<ULevelStreaming*>& levels = GWorld->GetWorldInfo()->StreamingLevels;
    for (INT i = 0; i < levels.Num(); i++)
        if (levels(i)->LoadedLevel == level)
            return levels(i)->bIsVisible;
    return 0;
}

// one bit says whether the number of a channel or that of an object in a package follows.
// returns 0 when the other end cannot find the object yet, so that it has to be sent again.
UBOOL UPackageMapLevel::SerializeObject(FArchive& ar, UClass* c, UObject*& object)
{
    constexpr DWORD maxObject = 0x80000000;
    constexpr DWORD maxChannel = UNetConnection::MAX_CHANNELS;
    BYTE bChannel = 0;
    DWORD index = 0;
    if (ar.ArIsLoading) {
        object = nullptr;
        ar.SerializeBits(&bChannel, 1);
        if (bChannel) {
            ar.SerializeInt(index, maxChannel);
            if (index && !ar.ArIsError)
                object = GetChannelActor(Connection, index);
        } else {
            ar.SerializeInt(index, maxObject);
            if (!ar.ArIsError)
                object = IndexToObject(index, 1);
            if (object && !IsInVisibleLevel(object))
                object = nullptr;
        }
        if (object && !object->IsA(c))
            object = nullptr;
        return 1;
    }

    UBOOL bMapped = 1;
    AActor* const actor = GetPlayActor(object);
    if (actor && !actor->bStatic && !actor->bNoDelete) {
        bChannel = 1;
        const UActorChannel* const channel = Connection->ActorChannels.FindRef(actor);
        if (channel)
            index = channel->ChIndex;
        bMapped = channel && channel->OpenAcked;
    } else if (object && !ClientKnowsLevelOf(Connection, object)) {
        bChannel = 1;
        bMapped = 0;
    } else {
        const INT found = object ? ObjectToIndex(object) : -1;
        bChannel = found == -1;
        index = bChannel ? 0 : found;
    }
    ar.SerializeBits(&bChannel, 1);
    ar.SerializeInt(index, bChannel ? maxChannel : maxObject);
    return bMapped;
}

// packages of the seek free loading have no numbers for their objects, so the path is sent
UBOOL UPackageMapSeekFree::SerializeObject(FArchive& ar, UClass* c, UObject*& object)
{
    constexpr DWORD pathFollows = 0xffffffff;
    DWORD index = 0;
    if (ar.ArIsLoading) {
        ar << index;
        if (!ar.ArIsError && index == pathFollows) {
            FString path;
            ar << path;
            object = ar.ArIsError ? nullptr : UObject::StaticFindObject(c, nullptr, *path, 0);
        } else if (!ar.ArIsError && index) {
            // an unknown channel leaves the object as it was
            if (AActor* const actor = GetChannelActor(Connection, index))
                object = actor;
        } else {
            object = nullptr;
        }
        return 1;
    }
    if (!ar.ArIsSaving)
        return 1;

    AActor* const actor = GetPlayActor(object);
    if (actor && !actor->bStatic && !actor->bNoDelete) {
        const UActorChannel* const channel = Connection->ActorChannels.FindRef(actor);
        if (channel)
            index = channel->ChIndex;
        ar << index;
        return channel && channel->OpenAcked;
    }
    if (!object) {
        ar << index;
        return 1;
    }
    index = pathFollows;
    ar << index;
    FString path = object->GetPathName();
    ar << path;
    return 1;
}
