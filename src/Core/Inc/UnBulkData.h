// large data of an object, like pixels and samples, that stays in its file until it is needed.
#pragma once

#include "UnArchive.h"

enum EBulkDataFlags {
    BULKDATA_StoreInSeparateFile = 0x01,
    BULKDATA_SerializeCompressedZLIB = 0x02,
    BULKDATA_ForceSingleElementSerialization = 0x04,
    BULKDATA_SingleUse = 0x08, // not kept after it was used once
    BULKDATA_SerializeCompressedLZO = 0x10,
    BULKDATA_Unused = 0x20,
};

// 0x30 bytes, 8212ee60
class FUntypedBulkData {
public:
    FUntypedBulkData() = default;
    explicit FUntypedBulkData(ENoInit) {}
    FUntypedBulkData(const FUntypedBulkData&) = delete;
    FUntypedBulkData& operator=(const FUntypedBulkData&) = delete;
    virtual ~FUntypedBulkData(); // 8254b0a8

    virtual INT GetElementSize() const = 0;                                    // 0x04
    virtual void SerializeElement(FArchive& ar, void* data, INT element) = 0;  // 0x08
    virtual UBOOL RequiresSingleElementSerialization(FArchive& ar) { return 0; } // 0x0c

    INT GetBulkDataSize() const { return ElementCount * GetElementSize(); }
    // copies the data to dest, or to new memory when that is null. single use data moves there.
    void GetCopy(void** dest);                       // 8254b110
    void* Realloc(INT elementCount);                 // 8254b270, for data that is locked
    void Lock()                                      // to write, in its callers
    {
        MakeSureBulkDataIsLoaded();
        LockStatus = 2;
        if (AttachedAr)
            AttachedAr->DetachBulkData(this, 0);
    }
    void Unlock();                                   // 8254b2e8
    void RemoveBulkData();                           // 8254b348
    void Serialize(FArchive& ar, UObject* owner);    // 8254b588
    void SerializeLazyArray(FArchive& ar, UObject* owner); // 8254b3b0, as older files have it
    void MakeSureBulkDataIsLoaded();                 // 8254bca0

    DWORD BulkDataFlags = 0;             // 0x04
    INT ElementCount = 0;                // 0x08
    INT BulkDataOffsetInFile = -1;       // 0x0c
    INT BulkDataSizeOnDisk = -1;         // 0x10
    DWORD SavedBulkDataFlags = 0;        // 0x14
    INT SavedElementCount = 0;           // 0x18
    INT SavedBulkDataOffsetInFile = -1;  // 0x1c
    INT SavedBulkDataSizeOnDisk = -1;    // 0x20
    void* BulkData = nullptr;            // 0x24
    INT LockStatus = 0;                  // 0x28
    FArchive* AttachedAr = nullptr;      // 0x2c, the file it will come from

private:
    void SerializeBulkData(FArchive& ar, void* data); // 8254b948
    void LoadDataIntoMemory(void* dest);              // 8254bd30
    UBOOL IsKept() const { return !AttachedAr && !(BulkDataFlags & BULKDATA_SingleUse); }
};

struct FByteBulkData : FUntypedBulkData {
    FByteBulkData() = default;
    explicit FByteBulkData(ENoInit) : FUntypedBulkData(NoInit) {}
    INT GetElementSize() const override { return sizeof(BYTE); }
    void SerializeElement(FArchive& ar, void* data, INT element) override { ar << static_cast<BYTE*>(data)[element]; } // 8254bda8
};
