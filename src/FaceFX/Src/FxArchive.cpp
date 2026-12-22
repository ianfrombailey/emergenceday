#include "FxArchive.h"

#include <cstring>
#include <new>

namespace OC3Ent {
namespace Face {

FxArchiveStoreNull* FxArchiveStoreNull::Create() { return new (FxAlloc(sizeof(FxArchiveStoreNull))) FxArchiveStoreNull; }

FxArchiveStoreMemoryNoCopy* FxArchiveStoreMemoryNoCopy::Create(const u8* memory, u32 size)
{
    FxArchiveStoreMemoryNoCopy* store = new (FxAlloc(sizeof(FxArchiveStoreMemoryNoCopy))) FxArchiveStoreMemoryNoCopy;
    store->Capacity = size;
    store->Size = size;
    if (!memory || !size) {
        store->Capacity = 0;
        store->Size = 0;
    } else {
        store->Memory = const_cast<u8*>(memory);
    }
    return store;
}

// 828f8990: shared by both memory stores, which lay their fields out alike
static bool ReadMemory(u8* memory, u32 capacity, u32& position, void* data, u32 size)
{
    if (!memory || size > capacity - position)
        return false;
    memcpy(data, memory + position, size);
    position += size;
    return true;
}

bool FxArchiveStoreMemoryNoCopy::Read(void* data, u32 size) { return ReadMemory(Memory, Capacity, Position, data, size); }

FxArchiveStoreMemory* FxArchiveStoreMemory::Create(const u8* memory, u32 size)
{
    return new (FxAlloc(sizeof(FxArchiveStoreMemory))) FxArchiveStoreMemory(memory, size);
}

FxArchiveStoreMemory::FxArchiveStoreMemory(const u8* memory, u32 size) : Capacity(size), Size(size)
{
    if (!memory || !size) {
        Capacity = 0;
        Size = 0;
    } else {
        Memory = static_cast<u8*>(FxAlloc(size));
        memcpy(Memory, memory, Capacity);
    }
}

bool FxArchiveStoreMemory::OpenWrite()
{
    if (Memory || Capacity)
        return false;
    Capacity = 0x400;
    Memory = static_cast<u8*>(FxAlloc(0x400));
    return true;
}

bool FxArchiveStoreMemory::Close()
{
    if (Memory) {
        FxFree(Memory, Capacity);
        Memory = nullptr;
    }
    return true;
}

bool FxArchiveStoreMemory::Read(void* data, u32 size) { return ReadMemory(Memory, Capacity, Position, data, size); }

bool FxArchiveStoreMemory::Write(const void* data, u32 size)
{
    if (!Memory)
        return false;
    u32 old = Capacity;
    if (Capacity - Position < size) {
        do {
            Capacity *= 2;
        } while (Capacity - Position < size);
        u8* grown = static_cast<u8*>(FxAlloc(Capacity));
        memcpy(grown, Memory, old);
        FxFree(Memory, old);
        Memory = grown;
    }
    memcpy(Memory + Position, data, size);
    Position += size;
    Size += size;
    return true;
}

FxArchive::FxArchive(FxArchiveStore* store, s32 mode, s32 byteOrder)
    : Store(store), Mode(mode), ByteOrder(byteOrder), IsValid(0), Version(0), LicenseeName(nullptr), LicenseeNameSize(0),
      ProjectName(nullptr), ProjectNameSize(0), LicenseeVersion(0), Directory(nullptr), ProgressCallback(nullptr),
      ProgressInterval(0.f), BytesProcessed(0), TotalSize(0.f), Progress(0.f), LastProgress(0.f)
{
}

FxArchive::~FxArchive()
{
    if (LicenseeName) {
        FxFree(LicenseeName, LicenseeNameSize);
        LicenseeName = nullptr;
        LicenseeNameSize = 0;
    }
    if (ProjectName) {
        FxFree(ProjectName, ProjectNameSize);
        ProjectName = nullptr;
        ProjectNameSize = 0;
    }
    // the binary takes the directory for granted; an archive never opened has none
    if (Directory)
        ClearOwned(false);
    FxDeleteContainer(Directory); // 828f49c8
    if (Store) {
        u32 size = Store->GetClassSize();
        Store->Close();
        Store->Destroy();
        FxFree(Store, size);
        Store = nullptr;
    }
    IsValid = 0;
}

// 82bd2664: the mounted archives
static FxArray<FxArchive*>* GFxMountedArchives;

void FxArchive::Startup()
{
    if (!GFxMountedArchives)
        GFxMountedArchives = FxNew<FxArray<FxArchive*>>();
}

void FxArchive::Shutdown()
{
    UnmountAllArchives(false);
    FxDeleteContainer(GFxMountedArchives);
}

void FxArchive::UnmountArchive(u32 index, bool release)
{
    if (!GFxMountedArchives)
        return;
    FxArchive* archive = GFxMountedArchives->Data[index];
    if (!archive)
        return;
    archive->ClearOwned(release);
    FxDeleteContainer(archive); // 828f4ae8
    GFxMountedArchives->Data[index] = nullptr;
}

void FxArchive::UnmountAllArchives(bool release)
{
    if (!GFxMountedArchives)
        return;
    u32 count = GFxMountedArchives->Size;
    for (u32 i = 0; i < count; i++)
        UnmountArchive(i, release);
    GFxMountedArchives->Clear();
}

// inlined: a header string handed to the archive
static void TakeBuffer(FxCharBuffer& buffer, char*& data, u32& size)
{
    data = buffer.Data;
    size = buffer.Size;
    buffer.Data = nullptr;
}

void FxArchive::Open()
{
    Directory = FxNew<FxArchiveDirectory>();
    if (!Store)
        return;
    if (IsSaving()) {
        Version = FxSDKGetVersion();
        FxCharBuffer licensee(FxSDKGetLicenseeName());
        TakeBuffer(licensee, LicenseeName, LicenseeNameSize);
        FxCharBuffer project(FxSDKGetLicenseeProjectName());
        TakeBuffer(project, ProjectName, ProjectNameSize);
        LicenseeVersion = FxSDKGetLicenseeVersion();
        Store->OpenWrite();
        if (!Store->IsValid())
            return;
        IsValid = 1;
        ByteOrder = ByteOrder == 0 ? 0 : 1;
        u8 magic[4] = {'F', 'A', 'C', static_cast<u8>(ByteOrder == 0 ? 'E' : 'B')};
        for (u8& c : magic)
            *this << c;
        *this << Version;
        FxString licenseeString(LicenseeName);
        FxString projectString(ProjectName);
        *this << licenseeString << projectString << LicenseeVersion;
        TotalSize = 0.f;
        IsValid = Store->IsValid();
        return;
    }
    Store->OpenRead();
    if (Store->IsValid())
        IsValid = 1;
    TotalSize = static_cast<float>(Store->GetSize());
    bool opened = false;
    if (4.f < TotalSize) { // 8201db20
        u8 magic[4] = {};
        for (u8& c : magic)
            *this << c;
        if (magic[0] == 'F' && magic[1] == 'A' && magic[2] == 'C' && (magic[3] == 'E' || magic[3] == 'B')) {
            ByteOrder = magic[3] == 'E' ? 0 : 1;
            *this << Version;
            if (Version <= FxSDKGetVersion()) {
                FxString licenseeString(0u);
                FxString projectString(0u);
                *this << licenseeString << projectString;
                FxCharBuffer licensee(licenseeString);
                TakeBuffer(licensee, LicenseeName, LicenseeNameSize);
                FxCharBuffer project(projectString);
                TakeBuffer(project, ProjectName, ProjectNameSize);
                *this << LicenseeVersion;
                if (Version >= 1600) {
                    *this << Directory->NameTable;
                    Directory->Objects.Reserve(Directory->NameTable.ObjectCount);
                }
                opened = true;
            }
        }
    }
    if (!opened) {
        Store->Close();
        TotalSize = 0.f;
    }
    IsValid = Store->IsValid();
}

void FxArchive::ClearOwned(bool release)
{
    FxArray<FxArchiveOwnedObject*>& owned = Directory->Owned;
    for (u32 i = 0; i < owned.Size; i++) {
        FxArchiveOwnedObject* object = owned.Data[i];
        if (release)
            object->Release();
        object->Unknown04 = nullptr;
        object->Unknown08 = nullptr;
    }
    owned.Clear();
}

FxCharBuffer::FxCharBuffer(const char* str)
{
    u32 length = static_cast<u32>(std::strlen(str));
    Size = length + 1;
    Data = static_cast<char*>(FxAlloc(Size));
    std::memcpy(Data, str, length);
    Data[length] = 0;
}

FxCharBuffer::~FxCharBuffer()
{
    if (Data) {
        FxFree(Data, Size);
        Data = nullptr;
        Size = 0;
    }
}

void FxArchive::SetProgressCallback(float interval, void (*callback)(float progress))
{
    if (!IsLoading())
        return;
    ProgressInterval = interval;
    ProgressCallback = callback;
}

void FxArchive::SerializeBytes(void* data, u32 size)
{
    if (!IsValid)
        return;
    if (IsSaving())
        Store->Write(data, size);
    else
        Store->Read(data, size);
}

void FxArchive::SerializeRaw(void* value, u32 size)
{
    if (!IsValid)
        return;
    // endian: the store holds little endian values in byte order 0 and big endian ones in 1
    u8 bytes[4];
    u8* data = static_cast<u8*>(value);
    const u16 probe = 1;
    bool hostIsLittle = *reinterpret_cast<const u8*>(&probe) == 1;
    bool swap = hostIsLittle == (ByteOrder != 0);
    if (IsSaving()) {
        for (u32 i = 0; i < size; i++)
            bytes[i] = data[swap ? size - 1 - i : i];
        Store->Write(bytes, size);
        return;
    }
    if (Store->Read(bytes, size)) {
        for (u32 i = 0; i < size; i++)
            data[i] = bytes[swap ? size - 1 - i : i];
    }
}

void FxArchive::Advance(u32 bytes)
{
    if (!ProgressCallback)
        return;
    BytesProcessed += bytes;
    Progress = static_cast<float>(static_cast<s32>(BytesProcessed)) / TotalSize;
    if (ProgressInterval <= Progress - LastProgress) {
        ProgressCallback(Progress);
        LastProgress = Progress;
    }
}

FxArchive& FxArchive::operator<<(u8& value)
{
    SerializeRaw(&value, 1);
    Advance(1);
    return *this;
}

FxArchive& FxArchive::operator<<(u16& value)
{
    SerializeRaw(&value, 2);
    Advance(2);
    return *this;
}

FxArchive& FxArchive::operator<<(u32& value)
{
    SerializeRaw(&value, 4);
    Advance(4);
    return *this;
}

FxArchive& FxArchive::operator<<(float& value)
{
    SerializeRaw(&value, 4);
    Advance(4);
    return *this;
}

FxArchive& FxString::Serialize(FxArchive& archive)
{
    u16 version = 1;
    archive << version;
    u32 length = Length;
    archive << length;
    if (archive.IsSaving()) {
        archive.SerializeBytes(Data, length);
        return archive;
    }
    FxString buffer(length + 1);
    archive.SerializeBytes(buffer.Data, length);
    buffer.Length = length;
    Swap(buffer);
    return archive;
}

FxArchive& operator<<(FxArchive& archive, FxName& name)
{
    u16 version = 1;
    archive << version;
    if (archive.IsSaving()) {
        FxString string(0u);
        if (name.Name)
            string = (*name.Name)->Value;
        u32 index = archive.AddName(&string);
        return archive << index;
    }
    name.Release();
    if (version) {
        u32 index = 0xffffffff;
        archive << index;
        name.Name = archive.GetName(index).Name;
        if (name.Name)
            (*name.Name)->References++;
        return archive;
    }
    FxString string(0u);
    string.Serialize(archive);
    name.SetName(string.GetData());
    return archive;
}

u32 FxArchive::AddObject(FxObject* object, u32 index)
{
    if (!object)
        return 0xffffffff;
    FxArray<FxObject*>& objects = Directory->Objects;
    if (index == 0xffffffff) {
        index = objects.Find(object);
        if (index == 0xffffffff) {
            index = objects.Size;
            objects.PushBack(object);
        }
        return index;
    }
    if (objects.Size <= index) {
        u32 count = index ? index - objects.Size + 1 : 1;
        for (FxObject* none = nullptr; count; count--)
            objects.PushBack(none);
    }
    objects.Data[index] = object;
    return index;
}

FxObject* FxArchive::GetObject(u32 index) const
{
    if (index != 0xffffffff && index < Directory->Objects.Size)
        return Directory->Objects.Data[index];
    return nullptr;
}

u32 FxArchive::FindObject(const FxObject* object) const
{
    FxArray<FxObject*>& objects = Directory->Objects;
    for (u32 i = 0; i < objects.Size; i++) {
        if (objects.Data[i] == object)
            return i;
    }
    return 0xffffffff;
}

u32 FxArchive::AddName(const FxString* name)
{
    if (!name)
        return 0xffffffff;
    FxArray<FxArchiveNameEntry>& names = Directory->NameTable.Names;
    u32 index = names.Find(*name);
    if (index == 0xffffffff) {
        FxArchiveNameEntry entry;
        entry.String = *name;
        names.PushBack(entry);
        index = names.Size - 1;
    }
    return index;
}

void FxArchive::SerializeNameTable(const FxArchiveDirectory& from)
{
    Directory->NameTable.Names = from.NameTable.Names;
    Directory->NameTable.ObjectCount = from.Objects.Size;
    *this << Directory->NameTable;
}

// 828f3e20: a version word (0) and the string
FxArchive& operator<<(FxArchive& archive, FxArchiveNameEntry& entry)
{
    u16 version = 0;
    archive << version;
    return archive << entry.String;
}

FxArchive& operator<<(FxArchive& archive, FxArchiveNameTable& table)
{
    u16 version = 0;
    archive << version << table.Names << table.ObjectCount;
    if (archive.IsLoading())
        table.MakeNames();
    return archive;
}

void FxArchiveNameTable::MakeNames()
{
    for (u32 i = 0; i < Names.Size; i++)
        Names[i].Name = FxName(Names[i].String.GetData());
}

void FxSerializeWords(FxArchive& archive, void* data, u32 count)
{
    u32* values = static_cast<u32*>(data);
    void (*progress)(float) = archive.ProgressCallback;
    archive.ProgressCallback = nullptr;
    for (u32 i = 0; i < count; i++)
        archive << values[i];
    archive.ProgressCallback = progress;
}

template <class T>
static FxArchive& SerializeWordArray(FxArchive& archive, FxArray<T>& values)
{
    u16 version = 0;
    archive << version;
    u32 count = values.Size;
    archive << count;
    if (archive.IsSaving()) {
        FxSerializeWords(archive, values.Data, count);
        return archive;
    }
    FxArray<T> loaded(count);
    FxSerializeWords(archive, loaded.Data, count);
    loaded.Size = count;
    values.SwapIn(loaded);
    return archive;
}

FxArchive& operator<<(FxArchive& archive, FxArray<float>& values) { return SerializeWordArray(archive, values); }
FxArchive& operator<<(FxArchive& archive, FxArray<u32>& values) { return SerializeWordArray(archive, values); }

FxArchive& SerializeObjectPointer(FxArchive& archive, FxObject*& object)
{
    if (archive.IsLoading()) {
        u32 index = 0xffffffff;
        archive << index;
        if (index == 0xffffffff) {
            object = nullptr;
            return archive;
        }
        if (FxObject* known = archive.GetObject(index)) {
            object = known;
            return archive;
        }
        const FxClass* desc;
        if (archive.GetSerializedVersion() >= 1600) {
            FxName name;
            archive << name;
            desc = FxClass::FindClassDesc(name);
        } else {
            FxString name(0u);
            archive << name;
            desc = FxClass::FindClassDesc(FxName(name.GetData()));
        }
        u32 size;
        archive << size; // the console's, not needed
        // an unknown class leaves the pointer as it was
        FxObject* made = desc ? desc->ConstructObject() : nullptr;
        if (made) {
            made->Serialize(archive);
            object = made;
            archive.AddObject(made, index);
        }
        return archive;
    }
    if (!object) {
        u32 none = 0xffffffff;
        return archive << none;
    }
    const bool isNew = archive.FindObject(object) == 0xffffffff;
    u32 index = archive.AddObject(object);
    archive << index;
    if (isNew) {
        FxName name = object->GetClassDesc()->GetName();
        u32 size = object->GetClassDesc()->GetSize();
        archive << name << size;
        object->Serialize(archive);
    }
    return archive;
}

} // namespace Face
} // namespace OC3Ent
