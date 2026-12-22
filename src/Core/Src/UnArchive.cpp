#include "UnArchive.h"

INT GPackageFileLicenseeVersion;

// 821b5b78
FArchive::FArchive()
    : ArVer(GPackageFileVersion), ArNetVer(GEngineNetVersion), ArLicenseeVer(GPackageFileLicenseeVersion), ArIsLoading(0),
      ArIsSaving(0), ArIsTransacting(0), ArIsPersistent(0), ArForEdit(1), ArForClient(1), ArForServer(1), ArIsError(0), Field30(0), Field34(0),
      Field38(0), ArForceByteSwapping(0), ArSerializingDefaults(0), ArIgnoreArchetypeRef(0), ArIgnoreOuterRef(0), ArIgnoreClassRef(0),
      ArAllowEliminatingReferences(1), ArAllowLazyLoading(0), ArIsObjectReferenceCollector(0), ArIsCountingMemory(0), Field60(-1), ArPortFlags(0), Field68(0)
{
}

FName FArchive::GetArchiveName() const { return TEXT("FArchive"); }

UBOOL FArchive::AtEnd()
{
    const INT position = Tell();
    return position != -1 && position >= TotalSize();
}

// 821b5a70: whole bytes, and the last one without the bits that are not part of the value
void FArchive::SerializeBits(void* data, INT bits)
{
    Serialize(data, (bits + 7) / 8);
    // the original also clears the byte after the value when it ends on a whole byte
    if (ArIsLoading && bits & 7)
        static_cast<BYTE*>(data)[bits / 8] &= (1 << (bits & 7)) - 1;
}

// 8232b548: 8 bit text, or with a negative length 16 bit text
FArchive& operator<<(FArchive& ar, FString& text)
{
    INT length = text.ArrayNum;
    if (ar.ArIsSaving)
        for (const TCHAR* s = *text; *s; s++)
            if (*s > 0xff) {
                length = -length;
                break;
            }
    ar << length;
    if (ar.ArIsLoading) {
        const bool wide = length < 0;
        length = wide ? -length : length;
        text.Empty(length);
        text.AddZeroed(length);
        for (INT i = 0; i < length; i++) {
            if (wide) {
                // always little endian in a file, the console turns the characters after it
                BYTE bytes[2];
                ar.Serialize(bytes, 1);
                ar.Serialize(bytes + 1, 1);
                text(i) = static_cast<TCHAR>(bytes[0] | bytes[1] << 8);
            } else {
                BYTE c;
                ar << c;
                text(i) = c;
            }
        }
        if (text.ArrayNum == 1)
            text.Empty();
        return ar;
    }
    ar.CountBytes(text.ArrayNum * sizeof(TCHAR), text.ArrayMax * sizeof(TCHAR));
    for (INT i = 0; i < text.ArrayNum; i++) {
        if (length < 0) {
            ar.Serialize(&text(i), sizeof(TCHAR));
        } else {
            BYTE c = text(i) > 0xff ? 0x7f : static_cast<BYTE>(text(i));
            ar << c;
        }
    }
    return ar;
}
