// arrays that older packages read when they were first used. only loading old packages needs them.
#pragma once

#include "UnArchive.h"
#include "UnFile.h"
#include "UnNames.h"
#include "UnTemplate.h"

constexpr DWORD LLF_PayloadInSeparateFile = 1;
constexpr DWORD LLF_CompressedZlib = 2;

// the vtable of the base is 820faef8
class FLazyLoader {
public:
    virtual ~FLazyLoader() = default;
    virtual void Load() = 0;   // 0x04
    virtual void Unload() = 0; // 0x08

protected:
    FArchive* SavedAr = nullptr; // 0x04
    INT PayloadSize = -1;        // 0x08
    DWORD Flags = 0;             // 0x0c
    INT SavedPos = -1;           // 0x10
    FName PayloadFilename;       // 0x14
};

// 820faeec for animation tracks
template <class T>
class TLazyArray : public FLazyLoader {
public:
    TArray<T> Array; // 0x1c

    // 823e43b0, 823e6b28
    ~TLazyArray() override { Array.Empty(); }

    // 823e6610
    void Load() override
    {
        if (!SavedAr || bIsLoaded)
            return;
        const INT position = SavedAr->Tell();
        SavedAr->Seek(SavedPos);
        SerializePayload(*SavedAr);
        SavedAr->Seek(position);
        bIsLoaded = 1;
    }

    // 823e66b8
    void Unload() override
    {
        if (SavedAr && bIsLoaded) {
            Array.Empty();
            bIsLoaded = 0;
        }
    }

    // 823e6dd8: compressed elements are stored as they lie in the console's memory
    void SerializePayload(FArchive& ar)
    {
        if (!(Flags & LLF_CompressedZlib)) {
            ar << Array;
            return;
        }
        INT num = Array.Num();
        ar << num;
        TArray<BYTE> bytes;
        if (ar.ArIsLoading) {
            bytes.AddZeroed(PayloadSize - 4);
            Array.Empty(num);
            Array.AddZeroed(num);
            ar.Serialize(bytes.GetData(), bytes.Num());
            FMemoryReader reader(bytes.GetData(), bytes.Num());
            reader.ArForceByteSwapping = ar.ArForceByteSwapping;
            reader.SerializeCompressed(Array.GetData(), num * static_cast<INT>(sizeof(T)), 1);
        } else if (ar.ArIsSaving) {
            FMemoryWriter writer(bytes);
            writer.ArForceByteSwapping = ar.ArForceByteSwapping;
            writer.SerializeCompressed(Array.GetData(), num * static_cast<INT>(sizeof(T)), 1);
            ar.Serialize(bytes.GetData(), bytes.Num());
        }
    }

    // 823e6710
    friend FArchive& operator<<(FArchive& ar, TLazyArray& lazy)
    {
        if (ar.ArIsSaving && !(lazy.Flags & LLF_PayloadInSeparateFile))
            lazy.Load();
        if (ar.ArIsLoading) {
            INT endPosition = 0;
            ar << endPosition;
            if (ar.ArVer >= 0xfe)
                ar << lazy.PayloadSize;
            else
                lazy.PayloadSize = -1;
            if (ar.ArVer >= 0xfb)
                ar << lazy.Flags;
            else
                lazy.Flags = 0;
            if (ar.ArVer >= 0x104)
                ar << lazy.PayloadFilename;
            else
                lazy.PayloadFilename = NAME_None;
            if (lazy.Flags & LLF_PayloadInSeparateFile) {
                ar << lazy.SavedPos << lazy.SavedNum;
                lazy.bIsLoaded = 0;
            } else {
                lazy.SavedPos = ar.Tell();
                lazy.SerializePayload(ar);
                lazy.SavedNum = lazy.Array.Num();
                lazy.bIsLoaded = 1;
            }
            ar.Seek(endPosition);
        } else if (ar.ArIsSaving) {
            // the end and the size are filled in afterwards
            const INT headerPosition = ar.Tell();
            INT placeholder = headerPosition, size = -1;
            ar << placeholder << size << lazy.Flags << lazy.PayloadFilename;
            if (lazy.Flags & LLF_PayloadInSeparateFile) {
                INT num = lazy.SeparateNum;
                ar << lazy.SeparatePos << num;
                size = lazy.SeparateSize;
            } else {
                const INT position = ar.Tell();
                lazy.SerializePayload(ar);
                size = ar.Tell() - position;
                if (position != -1) {
                    lazy.SeparatePos = position;
                    lazy.SeparateSize = size;
                    lazy.SeparateNum = lazy.Array.Num();
                }
            }
            INT endPosition = ar.Tell();
            ar.Seek(headerPosition);
            ar << endPosition << size;
            ar.Seek(endPosition);
        } else {
            ar << lazy.Array;
        }
        return ar;
    }

private:
    INT SavedNum = -1;      // 0x28
    UBOOL bIsLoaded = 0;    // 0x2c
    INT SeparatePos = -1;   // 0x30, where the data went when it was saved last
    INT SeparateSize = -1;  // 0x34
    INT SeparateNum = -1;   // 0x38
};
