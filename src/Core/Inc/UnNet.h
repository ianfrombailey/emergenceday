// names objects and names for the other end of a connection.
#pragma once

#include "UnClass.h"
#include "UnMap.h"

// something of a class that goes over the network: a property or a function
struct FFieldNetCache {
    UField* Field = nullptr;
    INT FieldNetIndex = 0;
    INT ConditionIndex = -1; // properties with the same condition share it
};

// all of a class that goes over the network, the numbers of the parent come first (0x3c bytes)
struct FClassNetCache {
    TArray<FFieldNetCache*> RepProperties; // 0x00, with those of the parents
    INT FieldsBase = 0;                    // 0x0c
    FClassNetCache* Super = nullptr;       // 0x10
    INT RepConditionCount = 0;             // 0x14
    UClass* Class = nullptr;               // 0x18
    TArray<FFieldNetCache> Fields;         // 0x1c
    TMap<UObject*, FFieldNetCache*> FieldMap; // 0x28

    INT GetMaxIndex() const { return FieldsBase + Fields.Num(); }
    FFieldNetCache* GetFromField(UObject* field); // 82372e30
    FFieldNetCache* GetFromIndex(INT index);      // 824fe9b0
};

// a package both ends know (0x3c bytes)
struct FPackageInfo {
    FName PackageName;                 // 0x00
    UObject* Parent = nullptr;         // 0x08
    FGuid Guid;                        // 0x0c
    INT FileSize = 0;                  // 0x1c
    INT ObjectBase = -1;               // 0x20, the index of its first object
    INT ObjectCount = 0;               // 0x24
    INT LocalGeneration = 0;           // 0x28
    INT RemoteGeneration = 0;          // 0x2c
    DWORD PackageFlags = 0;            // 0x30
    FName ForcedExportBasePackageName; // 0x34

    FPackageInfo() = default;
    explicit FPackageInfo(UPackage* package); // 825670a8
};

class UPackageMap : public UObject {
    DECLARE_CLASS(UPackageMap, UObject, UObject, 0x10000008, "Core", "Engine")

    TArray<FPackageInfo> List;                         // 0x3c
    TMap<FName, INT> PackageListMap;                   // 0x48
    TMap<UObject*, FClassNetCache*> ClassFieldIndices; // 0x5c

    void StaticConstructor();              // 82567208
    void Serialize(FArchive& ar) override; // 82568608
    void FinishDestroy() override;         // 82568650

    virtual UBOOL CanSerializeObject(UObject* object) { return 1; }                         // 0xc8
    virtual UBOOL SupportsPackage(UObject* package);                                        // 0xcc, 825684a8
    virtual UBOOL SupportsObject(UObject* object) { return ObjectToIndex(object) != -1; }   // 0xd0, 82568468
    virtual UBOOL SerializeObject(FArchive& ar, UClass* c, UObject*& object) { return 1; }  // 0xd4
    virtual UBOOL SerializeName(FArchive& ar, FName& name);                                 // 0xd8, 82567320
    virtual void Compute();                                                                 // 0xdc, 82567970
    virtual void AddNetPackages();                                                          // 0xe0, 82567ae8
    virtual INT AddPackage(UPackage* package);                                              // 0xe4, 82567c90
    virtual void AddPackageInfo(const FPackageInfo& info);                                  // 0xe8, 82568220
    virtual void Copy(UPackageMap* other);                                                  // 0xec, 825672b8
    virtual INT ObjectToIndex(UObject* object);                                             // 0xf0, 82568380
    virtual UObject* IndexToObject(INT index, UBOOL bLoad);                                 // 0xf4, 825684f0

    // nullptr when the other end does not know the class
    FClassNetCache* GetClassNetCache(UClass* c); // 82567440
    void RemoveClassNetCache(UObject* c);
    // forgets a package, its place in the list stays when bAllowEntryRemoval is off
    void RemovePackage(UPackage* package, UBOOL bAllowEntryRemoval); // 82567e68
    void RemovePackageByGuid(const FGuid& guid);                    // 82567fc0
    // false when the other end has not said yet which version it has
    UBOOL RemovePackageOnlyIfSynced(UPackage* package); // 825680c8

private:
    INT FindPackage(UPackage* package) const;
    void ForgetPackage(INT index);
};
