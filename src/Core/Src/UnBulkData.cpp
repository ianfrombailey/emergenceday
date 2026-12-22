#include "UnBulkData.h"

#include "UnCompression.h"
#include "UnFile.h"

FUntypedBulkData::~FUntypedBulkData()
{
    appFree(BulkData);
    BulkData = nullptr;
    if (AttachedAr)
        AttachedAr->DetachBulkData(this, 0);
}

void FUntypedBulkData::GetCopy(void** dest)
{
    if (!BulkData) {
        if (!*dest)
            *dest = appMalloc(GetBulkDataSize());
        LoadDataIntoMemory(*dest);
    } else if (*dest) {
        memcpy(*dest, BulkData, GetBulkDataSize());
        if (!IsKept()) {
            appFree(BulkData);
            BulkData = nullptr;
        }
    } else if (!IsKept()) {
        *dest = BulkData;
        BulkData = nullptr;
    } else {
        *dest = appMalloc(GetBulkDataSize());
        memcpy(*dest, BulkData, GetBulkDataSize());
    }
}

void* FUntypedBulkData::Realloc(INT elementCount)
{
    ElementCount = elementCount;
    BulkData = appRealloc(BulkData, GetBulkDataSize());
    return BulkData;
}

void FUntypedBulkData::Unlock()
{
    LockStatus = 0;
    if (!IsKept()) {
        appFree(BulkData);
        BulkData = nullptr;
    }
}

void FUntypedBulkData::RemoveBulkData()
{
    if (AttachedAr)
        AttachedAr->DetachBulkData(this, 0);
    ElementCount = 0;
    appFree(BulkData);
    BulkData = nullptr;
}

void FUntypedBulkData::SerializeLazyArray(FArchive& ar, UObject* owner)
{
    INT end = -1;
    ElementCount = -1;
    BulkDataSizeOnDisk = -1;
    BulkDataOffsetInFile = -1;
    BulkDataFlags = BULKDATA_ForceSingleElementSerialization;
    ar << end;
    if (ar.ArVer >= 0xfe)
        ar << BulkDataSizeOnDisk;
    if (ar.ArVer >= 0xfb) {
        DWORD flags;
        ar << flags;
        if (flags & 2)
            BulkDataFlags |= BULKDATA_SerializeCompressedZLIB;
    }
    if (ar.ArVer >= 0x104) {
        FName group;
        ar << group;
    }
    ar << ElementCount;
    if (BulkDataSizeOnDisk == -1)
        BulkDataSizeOnDisk = GetBulkDataSize();
    BulkDataOffsetInFile = ar.Tell();
    if (ar.ArAllowLazyLoading) {
        ar.AttachBulkData(owner, this);
        AttachedAr = &ar;
        ar.Seek(end);
    } else {
        BulkData = appRealloc(BulkData, GetBulkDataSize());
        SerializeBulkData(ar, BulkData);
    }
}

void FUntypedBulkData::Serialize(FArchive& ar, UObject* owner)
{
    if (!ar.ArIsPersistent || ar.ArIsObjectReferenceCollector || ar.Field68)
        return;
    const INT start = ar.Tell();
    ar << BulkDataFlags << ElementCount;
    if (ar.ArIsLoading) {
        // the console keeps nothing twice
        BulkDataFlags |= BULKDATA_SingleUse;
        ar << BulkDataSizeOnDisk << BulkDataOffsetInFile;
        if (BulkDataFlags & BULKDATA_StoreInSeparateFile)
            return;
        if (ar.ArAllowLazyLoading) {
            ar.AttachBulkData(owner, this);
            AttachedAr = &ar;
            ar.Seek(ar.Tell() + BulkDataSizeOnDisk);
        } else {
            BulkData = appRealloc(BulkData, GetBulkDataSize());
            SerializeBulkData(ar, BulkData);
        }
    } else if (ar.ArIsSaving) {
        BulkDataFlags &= ~BULKDATA_ForceSingleElementSerialization;
        if (BulkDataFlags & BULKDATA_StoreInSeparateFile) {
            // the place in the other file was set when that was written
            ar.Seek(start);
            ar << SavedBulkDataFlags << SavedElementCount << SavedBulkDataSizeOnDisk << SavedBulkDataOffsetInFile;
            return;
        }
        MakeSureBulkDataIsLoaded();
        SavedBulkDataFlags = BulkDataFlags;
        SavedElementCount = ElementCount;
        // size and place are written again when they are known
        const INT sizeAt = ar.Tell();
        SavedBulkDataSizeOnDisk = -1;
        ar << SavedBulkDataSizeOnDisk;
        const INT offsetAt = ar.Tell();
        SavedBulkDataOffsetInFile = -1;
        ar << SavedBulkDataOffsetInFile;
        const INT dataAt = ar.Tell();
        SerializeBulkData(ar, BulkData);
        const INT end = ar.Tell();
        SavedBulkDataOffsetInFile = dataAt;
        SavedBulkDataSizeOnDisk = end - dataAt;
        ar.Seek(sizeAt);
        ar << SavedBulkDataSizeOnDisk;
        ar.Seek(offsetAt);
        ar << SavedBulkDataOffsetInFile;
        ar.Seek(end);
    }
}

void FUntypedBulkData::SerializeBulkData(FArchive& ar, void* data)
{
    if (BulkDataFlags & BULKDATA_Unused)
        return;
    const UBOOL compressed = (BulkDataFlags & (BULKDATA_SerializeCompressedZLIB | BULKDATA_SerializeCompressedLZO)) != 0;
    const DWORD compression = BulkDataFlags & BULKDATA_SerializeCompressedZLIB ? COMPRESS_ZLIB : COMPRESS_LZO;
    // elements of the other byte order are turned one by one. the console loads only its own order.
    const UBOOL single = RequiresSingleElementSerialization(ar) || BulkDataFlags & BULKDATA_ForceSingleElementSerialization
        || ((ar.ArIsSaving || ar.ArForceByteSwapping) && GetElementSize() > 1);
    if (!single) {
        if (compressed)
            ar.SerializeCompressed(data, GetBulkDataSize(), compression);
        else
            ar.Serialize(data, GetBulkDataSize());
        return;
    }
    if (!compressed) {
        for (INT i = 0; i < ElementCount; i++)
            SerializeElement(ar, data, i);
        return;
    }
    TArray<BYTE> bytes;
    if (ar.ArIsLoading) {
        bytes.AddZeroed(GetBulkDataSize());
        ar.SerializeCompressed(bytes.GetData(), bytes.Num(), compression);
        FMemoryReader reader(bytes.GetData(), bytes.Num(), TEXT("BulkData"));
        reader.ArForceByteSwapping = ar.ArForceByteSwapping;
        for (INT i = 0; i < ElementCount; i++)
            SerializeElement(reader, data, i);
    } else if (ar.ArIsSaving) {
        FMemoryWriter writer(bytes);
        writer.ArForceByteSwapping = ar.ArForceByteSwapping;
        for (INT i = 0; i < ElementCount; i++)
            SerializeElement(writer, data, i);
        ar.SerializeCompressed(bytes.GetData(), bytes.Num(), compression);
    }
}

void FUntypedBulkData::MakeSureBulkDataIsLoaded()
{
    if (BulkData)
        return;
    BulkData = appMalloc(GetBulkDataSize());
    if (GetBulkDataSize() > 0)
        LoadDataIntoMemory(BulkData);
}

void FUntypedBulkData::LoadDataIntoMemory(void* dest)
{
    const INT position = AttachedAr->Tell();
    AttachedAr->Seek(BulkDataOffsetInFile);
    SerializeBulkData(*AttachedAr, dest);
    AttachedAr->Seek(position);
}
