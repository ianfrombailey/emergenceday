// FaceFX's archive: objects read from or written to a store, with the class versions kept.
#pragma once

#include "FxObject.h"

namespace OC3Ent {
namespace Face {

// where an archive's bytes go (vtable 82055d38, 0x04 bytes)
class FxArchiveStore {
public:
    // 0x00: whether the store can be used
    virtual bool IsValid() = 0;
    // 0x04, 0x08 and 0x0c
    virtual bool OpenRead() = 0;
    virtual bool OpenWrite() = 0;
    virtual bool Close() = 0;
    // 0x10 and 0x14
    virtual bool Read(void* data, u32 size) = 0;
    virtual bool Write(const void* data, u32 size) = 0;
    // 0x18 and 0x1c
    virtual u32 Tell() = 0;
    virtual void Seek(u32 position) = 0;
    // 0x20: the bytes it holds
    virtual s32 GetSize() = 0;
    // 0x24 828f8680 (deleting)
    virtual ~FxArchiveStore() {}
    // 0x28 828f8770: destroyed without being freed
    virtual void Destroy() { this->~FxArchiveStore(); }
    // 0x2c
    virtual u32 GetClassSize() = 0;

    static void* operator new(size_t size) { return FxAlloc(size); }
    static void* operator new(size_t, void* memory) { return memory; }
    static void operator delete(void* memory, size_t size) { FxFree(memory, size); }
};

// a store that only counts what is written to it (vtable 82055d68, 0x08 bytes)
class FxArchiveStoreNull : public FxArchiveStore {
public:
    // 828f8710
    static FxArchiveStoreNull* Create();

    bool IsValid() override { return true; }
    bool OpenRead() override { return true; }
    bool OpenWrite() override { return true; }
    bool Close() override { return true; }
    bool Read(void*, u32) override { return true; }
    // 828f8758
    bool Write(const void*, u32 size) override
    {
        Size += size;
        return true;
    }
    u32 Tell() override { return 0; }
    void Seek(u32) override {}
    s32 GetSize() override { return 0; }
    // 828f86c8 (deleting)
    ~FxArchiveStoreNull() override {}
    u32 GetClassSize() override { return sizeof(FxArchiveStoreNull); }

    u32 Size = 0; // 0x04
};

// a store reading another's bytes in place (vtable 82055d98, 0x14 bytes)
class FxArchiveStoreMemoryNoCopy : public FxArchiveStore {
public:
    // 828f87b8: no bytes kept when either is missing
    static FxArchiveStoreMemoryNoCopy* Create(const u8* memory, u32 size);

    // 828f8890 and 828f88b8
    bool IsValid() override { return Memory && Capacity; }
    bool OpenRead() override { return Memory && Capacity; }
    bool OpenWrite() override { return false; }
    bool Close() override { return true; }
    // 828f8990
    bool Read(void* data, u32 size) override;
    bool Write(const void*, u32) override { return false; }
    u32 Tell() override { return Position; }
    void Seek(u32 position) override { Position = position; }
    s32 GetSize() override { return static_cast<s32>(Capacity); }
    // 828f8848 (deleting)
    ~FxArchiveStoreMemoryNoCopy() override {}
    u32 GetClassSize() override { return sizeof(FxArchiveStoreMemoryNoCopy); }

    u32 Capacity = 0;      // 0x04
    u32 Size = 0;          // 0x08
    u8* Memory = nullptr;  // 0x0c
    u32 Position = 0;      // 0x10
};

// a store with bytes of its own, growing as it is written (vtable 82055dc8, 0x14 bytes)
class FxArchiveStoreMemory : public FxArchiveStore {
public:
    // 828f8bc0
    static FxArchiveStoreMemory* Create(const u8* memory, u32 size);
    // 828f8ae8: a copy of the bytes given
    FxArchiveStoreMemory(const u8* memory, u32 size);

    bool IsValid() override { return Memory && Capacity; }
    bool OpenRead() override { return Memory && Capacity; }
    // 828f88e0: a 1 KB buffer when there is none
    bool OpenWrite() override;
    // 828f8948
    bool Close() override;
    // 828f8990 (shared)
    bool Read(void* data, u32 size) override;
    // 828f8a08: the buffer doubled until the bytes fit
    bool Write(const void* data, u32 size) override;
    u32 Tell() override { return Position; }
    void Seek(u32 position) override { Position = position; }
    s32 GetSize() override { return static_cast<s32>(Capacity); }
    // 828f8b78 and 828f8c18 (deleting)
    ~FxArchiveStoreMemory() override { Close(); }
    u32 GetClassSize() override { return sizeof(FxArchiveStoreMemory); }

    // 828f8ad8 and 828f8ae0 (shared): the bytes, and how many were written
    const u8* GetMemory() const { return Memory; }
    u32 GetUsedSize() const { return Size; }

    u32 Capacity;          // 0x04
    u32 Size;              // 0x08
    u8* Memory = nullptr;  // 0x0c
    u32 Position = 0;      // 0x10
};

// a copy of a string's characters (0x08 bytes)
struct FxCharBuffer {
    // 8257d1b0
    explicit FxCharBuffer(const char* str);
    // 8257d160
    explicit FxCharBuffer(const FxString& str) : FxCharBuffer(str.GetData()) {}
    // 8257d118
    ~FxCharBuffer();

    char* Data;  // 0x00
    u32 Size;    // 0x04: the length and the nul
};

// a name an archive keeps by index: the string, and the name made from it after reading (0x10 bytes)
struct FxArchiveNameEntry {
    // 828f3c20 is the destructor, 828f3dd0 the copy
    FxArchiveNameEntry() : String(0u) {}
    bool operator==(const FxString& other) const { return String == other; }

    FxString String; // 0x00
    FxName Name;     // 0x0c
};

// the names an archive keeps
struct FxArchiveNameTable {
    // 828f3c70: each name made from its string
    void MakeNames();

    FxArray<FxArchiveNameEntry> Names;  // 0x00
    u32 ObjectCount = 0;                // 0x0c: how many objects the writer's directory held
};

// an object an archive's directory holds for its owner (nothing in this build adds one; the class is unknown)
struct FxArchiveOwnedObject {
    virtual void Unknown00() = 0;
    // 0x04: told before the archive lets go of it
    virtual void Release() = 0;

    void* Unknown04;  // 0x04
    void* Unknown08;  // 0x08
};

// the tables an archive keeps (0x28 bytes; 828f43f0 is the destructor)
struct FxArchiveDirectory {
    FxArray<FxObject*> Objects;           // 0x00
    FxArray<FxArchiveOwnedObject*> Owned; // 0x0c
    FxArchiveNameTable NameTable;         // 0x18
};

// 0x44 bytes
class FxArchive {
public:
    // 828f3148: nothing opened yet
    FxArchive(FxArchiveStore* store, s32 mode, s32 byteOrder);
    // 828f4a18 (and the jump to it at 828f4ae0): the header strings freed, the directory deleted, the store closed
    // and freed
    ~FxArchive();

    // 828f44b0: the tables made, then the store opened and the header ("FACE" or "FACB", the version, licensee and
    // project) written, or read and checked (the name table follows from version 1600)
    void Open();

    // modes 2, 3 and 4 write; 0 and 1 read
    bool IsSaving() const { return Mode == 4 || Mode == 2 || Mode == 3; }
    bool IsLoading() const { return Mode == 0 || Mode == 1; }
    // 828f87a0 (shared with the class size getter)
    u32 GetSerializedVersion() const { return Version; }
    // 828f3198: while reading, the callback hears of each step of the progress
    void SetProgressCallback(float interval, void (*callback)(float progress));
    // 828f31c8
    const FxArchiveDirectory* GetDirectory() const { return Directory; }

    // 828f37d0, 828f3860, 828f38f0 and 828f3980: a value through the store, the progress counted
    FxArchive& operator<<(u8& value);
    FxArchive& operator<<(u16& value);
    FxArchive& operator<<(u32& value);
    FxArchive& operator<<(float& value);
    // inlined: whole numbers and flags as the words of their size
    FxArchive& operator<<(s32& value) { return *this << reinterpret_cast<u32&>(value); }
    FxArchive& operator<<(FxString& value) { return value.Serialize(*this); }
    // 828e6e68: bytes as they are
    void SerializeBytes(void* data, u32 size);

    // 828f3b20: an object kept at an index (found or added at the end for -1; the table grows with nulls to reach
    // one); -1 for no object
    u32 AddObject(FxObject* object, u32 index = 0xffffffff);
    // 828f3748 and 828f3778: the object at an index (null out of range), the index of an object (-1 for none)
    FxObject* GetObject(u32 index) const;
    u32 FindObject(const FxObject* object) const;
    // 828f4268: the index of a name's string, added when new; -1 for none
    u32 AddName(const FxString* name);
    // 828f37b8: the name at an index
    const FxName& GetName(u32 index) const { return Directory->NameTable.Names.Data[index].Name; }
    // 828f4450: the names taken from another directory, then written
    void SerializeNameTable(const FxArchiveDirectory& from);
    // 828f3d38: the owned objects let go of (told first when release is set), the list freed
    void ClearOwned(bool release);

    // 828f3ce0: the list of mounted archives made; 828f4c20: all of them unmounted, the list freed
    static void Startup();
    static void Shutdown();
    // 828f4b38: a mounted archive's owned objects let go of (see ClearOwned), the archive deleted
    static void UnmountArchive(u32 index, bool release);
    // 828f4ba8: every archive unmounted, the list emptied
    static void UnmountAllArchives(bool release);

    FxArchiveStore* Store;          // 0x00
    s32 Mode;                       // 0x04
    s32 ByteOrder;                  // 0x08: 0 little endian (swapped on the 360)
    u8 IsValid;                     // 0x0c
    u32 Version;                    // 0x10
    char* LicenseeName;             // 0x14
    u32 LicenseeNameSize;           // 0x18: with the nul
    char* ProjectName;              // 0x1c
    u32 ProjectNameSize;            // 0x20
    u32 LicenseeVersion;            // 0x24
    FxArchiveDirectory* Directory;  // 0x28
    void (*ProgressCallback)(float progress); // 0x2c
    float ProgressInterval;         // 0x30
    u32 BytesProcessed;             // 0x34
    float TotalSize;                // 0x38
    float Progress;                 // 0x3c
    float LastProgress;             // 0x40

private:
    // 828f31d0, 828f3260, 828f33e0 and 828f3560: size bytes through the store, in the archive's byte order
    void SerializeRaw(void* value, u32 size);
    void Advance(u32 bytes);
};

// 828f4368: the version word, the names and the object count
FxArchive& operator<<(FxArchive& archive, FxArchiveNameTable& table);
FxArchive& operator<<(FxArchive& archive, FxArchiveNameEntry& entry);

// a version word (0), the count, then each element; reading fills new default made elements and swaps them in
template <class T>
FxArchive& operator<<(FxArchive& archive, FxArray<T>& elements)
{
    u16 version = 0;
    archive << version;
    u32 count = elements.Size;
    archive << count;
    if (archive.IsSaving()) {
        for (u32 i = 0; i < count; i++)
            archive << elements.Data[i];
        return archive;
    }
    FxArray<T> loaded(count);
    for (u32 i = 0; i < count; i++) {
        new (&loaded.Data[i]) T();
        loaded.Size++;
        archive << loaded.Data[i];
    }
    elements.SwapIn(loaded);
    return archive;
}

// 828f18c0: the same for plain words, in one block that the progress does not count
FxArchive& operator<<(FxArchive& archive, FxArray<float>& values);
FxArchive& operator<<(FxArchive& archive, FxArray<u32>& values);
// 828f1568 (byte order 828f11e0): count four byte values as one block
void FxSerializeWords(FxArchive& archive, void* data, u32 count);

// 828ed970: an object by its index in the directory (-1 for none). the first time its class name, its size and the
// object itself follow; reading makes it by its class.
FxArchive& SerializeObjectPointer(FxArchive& archive, FxObject*& object);

} // namespace Face
} // namespace OC3Ent
