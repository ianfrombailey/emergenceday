// FaceFX's objects: the class descriptions, the object bases, the reference counted strings and the names.
#pragma once

#include "FxContainers.h"

namespace OC3Ent {
namespace Face {

class FxArchive;
class FxObject;
class FxRefString;

// a name kept once in the name table, counted by its users (0x04 bytes: the list node holding the string)
class FxName {
public:
    // 828e6d80: the null name
    FxName();
    // 828e6db8
    FxName(const FxName& other);
    // 828e7850
    FxName(const char* name);
    // 828e7ae0: let go (while the table is up)
    ~FxName();
    // 828e79a8 and 828e7888
    FxName& operator=(const FxName& other);
    FxName& operator=(const char* name);
    // 828e6de0: the string (the null name's when unset)
    const FxString& GetAsString() const;
    // 828e7620: the characters
    const char* GetAsCstr() const;
    // the same string: names compare by their shared string's address
    bool operator==(const FxName& other) const;
    bool operator!=(const FxName& other) const { return !(*this == other); }

    // 828e7bf8: the name list and the static names; 828e7eb0: everything let go
    static void Startup();
    static void Shutdown();

    // 82bd2558, 82bd2658 and 82bd2574: "", "Default" and "NewActor"
    static FxName NullName;
    static FxName Default;
    static FxName NewActor;

private:
    // 828e7678: the name ('|' and ' ' become '_', '"' becomes '\'') found or added, then held
    void SetName(const char* name);
    // inlined: the last user takes the name out of the table and list, and the string goes with its last reference
    void Release();
    // inlined: an unset name becomes the null name
    FxRefString* GetRef() const;

    // constant initialized: the static names start unset
    explicit constexpr FxName(std::nullptr_t) : Name(nullptr) {}

    mutable FxRefString** Name; // 0x00

    friend FxArchive& operator<<(FxArchive& archive, FxName& name);
};

// 828e7c90: a version word (1), then the name's index in the archive's table (its string for version 0)
FxArchive& operator<<(FxArchive& archive, FxName& name);

// what makes, names and versions a class (0x18 bytes)
class FxClass {
public:
    using CreateFn = FxObject* (*)();

    // 828e8188: counted as a child of its base and listed
    FxClass(const char* name, u16 version, const FxClass* base, u32 size, CreateFn create);
    // 828e7fb0
    u16 GetCurrentVersion() const { return Version; }
    // 828f87a0
    u32 GetSize() const { return Size; }
    // 828e7fb8: a new object, null without a create function
    FxObject* ConstructObject() const { return Create ? Create() : nullptr; }
    // 828e7fd8: this class or one above it
    bool IsKindOf(const FxClass* other) const;
    // 828e8120: this very class
    bool IsExactKindOf(const FxClass* other) const { return other == this; }
    const FxName& GetName() const { return Name; }

    // 828e8070: a class by name
    static const FxClass* FindClassDesc(const FxName& name);
    // 828e8220: the class list made (room for 0x40); 828e8288: every class freed, then the list
    static void Startup();
    static void Shutdown();

    FxName Name;            // 0x00
    u16 Version;            // 0x04
    const FxClass* Base;    // 0x08
    u32 NumChildren;        // 0x0c
    u32 Size;               // 0x10: the host's size, objects are freed by it
    CreateFn Create;        // 0x14
};

// what FaceFX's classes declare: the description made on first use, the create function and the virtuals
#define FX_DECLARE_CLASS(Class)                                                                                   \
public:                                                                                                          \
    static const FxClass* StaticClass();                                                                         \
    static FxClass* StaticConstructClassDesc();                                                                  \
    static FxObject* ConstructObject();                                                                          \
    const FxClass* GetClassDesc() const override { return StaticClass(); }                                       \
    u16 GetCurrentVersion() const override { return StaticClass()->GetCurrentVersion(); }                        \
                                                                                                                 \
private:                                                                                                         \
    static FxClass* ClassDesc;

#define FX_IMPLEMENT_CLASS_BASE(Class, VersionNumber, BaseDesc, CreateFunction)                                   \
    FxClass* Class::ClassDesc;                                                                                   \
    const FxClass* Class::StaticClass()                                                                          \
    {                                                                                                            \
        if (!ClassDesc)                                                                                          \
            ClassDesc = StaticConstructClassDesc();                                                              \
        return ClassDesc;                                                                                        \
    }                                                                                                            \
    FxClass* Class::StaticConstructClassDesc()                                                                   \
    {                                                                                                            \
        void* memory = FxAlloc(sizeof(FxClass));                                                                 \
        return memory ? new (memory) FxClass(#Class, VersionNumber, BaseDesc, sizeof(Class), CreateFunction)     \
                      : nullptr;                                                                                 \
    }

#define FX_IMPLEMENT_CLASS(Class, VersionNumber, BaseClass)                                                       \
    FX_IMPLEMENT_CLASS_BASE(Class, VersionNumber, BaseClass::StaticClass(), Class::ConstructObject)              \
    FxObject* Class::ConstructObject() { return FxNew<Class>(); }

// a class nobody can make through its description (828f8798)
#define FX_IMPLEMENT_ABSTRACT_CLASS(Class, VersionNumber, BaseClass)                                              \
    FX_IMPLEMENT_CLASS_BASE(Class, VersionNumber, BaseClass::StaticClass(), Class::ConstructObject)              \
    FxObject* Class::ConstructObject() { return nullptr; }

// an object in FaceFX's memory
template <class T, class... Args>
T* FxNew(const Args&... args)
{
    void* memory = FxAlloc(sizeof(T));
    return memory ? new (memory) T(args...) : nullptr;
}

// the root of FaceFX's classes (0x04 bytes)
class FxObject {
public:
    FxObject() {}
    FxObject(const FxObject&) {}
    FxObject& operator=(const FxObject&) { return *this; }
    // 0x08 828ed408 (deleting), 828f9338
    virtual ~FxObject() {}
    // 0x00 828ed388
    virtual const FxClass* GetClassDesc() const { return StaticClass(); }
    // 0x04 828ed3c8
    virtual u16 GetCurrentVersion() const { return StaticClass()->GetCurrentVersion(); }
    // 0x0c 828f9400: the class version
    virtual void Serialize(FxArchive& archive);
    // 823f6948
    bool IsKindOf(const FxClass* desc) const
    {
        const FxClass* own = GetClassDesc();
        return own ? own->IsKindOf(desc) : false;
    }
    // 828ed338
    bool IsExactKindOf(const FxClass* desc) const
    {
        const FxClass* own = GetClassDesc();
        return own ? own->IsExactKindOf(desc) : false;
    }

    static const FxClass* StaticClass();
    // 828f93a8: "FxObject" version 0, size 4, no base
    static FxClass* StaticConstructClassDesc();
    // 828f9368
    static FxObject* ConstructObject();

    static void* operator new(size_t size) { return FxAlloc(size); }
    static void* operator new(size_t, void* memory) { return memory; }
    static void operator delete(void* memory, size_t size) { FxFree(memory, size); }

private:
    // 82bd26b4
    static FxClass* ClassDesc;
};

// an object counted by its users (0x08 bytes)
class FxRefObject : public FxObject {
    // 828fabc8, 828fac08, 828faae8 (version 0 under FxObject, size 8), 828faab0. 82bd26c8
    FX_DECLARE_CLASS(FxRefObject)
public:
    // 828faa58
    FxRefObject() : References(0) {}
    // 828faaa0 (deleting 828fab68)
    ~FxRefObject() override {}
    // 0x0c 829b9ab0 (shared empty function)
    void Serialize(FxArchive&) override {}

    u32 References; // 0x04
};

// a counted string, what a name points at (0x14 bytes)
class FxRefString : public FxRefObject {
    // 828f4e78, 828f4eb8, 828f4da8 (version 0 under FxRefObject, size 0x14), 828f4d70. 82bd2668
    FX_DECLARE_CLASS(FxRefString)
public:
    // 828f4c68
    FxRefString() : Value(0u) {}
    // 828f4cb0
    explicit FxRefString(const char* value) : Value(value) {}
    // 828f4d08 (deleting 828f4e28)
    ~FxRefString() override {}

    FxString Value; // 0x08
};

// 828f2828 and 828f2ac0: the memory, the classes and names made and the class descriptions registered; all of it let go
void FxSDKStartup(const FxMemoryAllocationPolicy* policy);
void FxSDKShutdown();
// 828f2af8 (1600) and 828f2b00 (1000): the sdk's version and the licensee's
u32 FxSDKGetVersion();
u32 FxSDKGetLicenseeVersion();
// 828f2b08 and 828f2b48: "Unreal Engine 3 Licensee" and "Unreal Engine 3 Project"
FxString FxSDKGetLicenseeName();
FxString FxSDKGetLicenseeProjectName();

} // namespace Face
} // namespace OC3Ent
