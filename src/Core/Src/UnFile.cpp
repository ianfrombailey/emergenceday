#include "UnFile.h"
#include "UnConfig.h"

FFileManager* GFileManager;

FMemoryReader::FMemoryReader(const BYTE* data, INT size, const TCHAR* name) : Data(data), Offset(0), Size(size), Name(name)
{
    ArIsLoading = 1;
    ArIsPersistent = 1;
}

void FMemoryWriter::Serialize(void* data, INT length)
{
    const INT missing = Offset + length - Bytes.Num();
    if (missing > 0)
        Bytes.AddZeroed(missing);
    if (length)
        memcpy(&Bytes(Offset), data, length);
    Offset += length;
}

UBOOL FBufferReader::Close()
{
    if (FreeData)
        appFree(Data);
    Data = nullptr;
    return !ArIsError;
}

// 82490fd0
void FMemoryReader::Serialize(void* data, INT length)
{
    if (ArIsError)
        return;
    if (Offset + length <= Size) {
        memcpy(data, Data + Offset, length);
        Offset += length;
    } else {
        ArIsError = 1;
    }
}

UBOOL appLoadFileToArray(TArray<BYTE>& bytes, FArchive* reader)
{
    bytes.Empty();
    bytes.AddZeroed(reader->TotalSize());
    reader->Serialize(bytes.GetData(), bytes.Num());
    const UBOOL ok = reader->Close();
    delete reader;
    return ok;
}

// 8232f0e0
UBOOL appLoadFileToString(FString& text, FArchive* reader)
{
    const INT size = reader->TotalSize();
    TArray<BYTE> bytes;
    bytes.AddZeroed(size + 2);
    reader->Serialize(bytes.GetData(), size);
    const UBOOL ok = reader->Close();
    delete reader;
    text.Empty();
    const BYTE* b = bytes.GetData();
    const UBOOL even = size >= 2 && !(size & 1);
    if (even && ((b[0] == 0xff && b[1] == 0xfe) || (b[0] == 0xfe && b[1] == 0xff))) {
        const INT low = b[0] == 0xff ? 2 : 3;
        const INT high = b[0] == 0xff ? 3 : 2;
        text.AddZeroed(size / 2);
        for (INT i = 0; i < text.ArrayNum - 1; i++)
            text(i) = static_cast<TCHAR>(b[i * 2 + low] | b[i * 2 + high] << 8);
    } else {
        text.AddZeroed(size + 1);
        for (INT i = 0; i < text.ArrayNum - 1; i++)
            text(i) = b[i];
    }
    text(text.ArrayNum - 1) = 0;
    return ok;
}

// 8232f380: nothing is written for an empty text
UBOOL appSaveStringToFile(const FString& text, const TCHAR* name, FFileManager* files)
{
    if (!text.Len())
        return 0;
    FArchive* writer = files->CreateFileWriter(name);
    if (!writer)
        return 0;
    UBOOL wide = 0;
    for (INT i = 0; i < text.Len(); i++)
        wide |= text(i) > 0xff;
    if (wide) {
        TCHAR mark = 0xfeff;
        writer->Serialize(&mark, sizeof(mark));
        writer->Serialize(const_cast<TCHAR*>(*text), text.Len() * sizeof(TCHAR));
    } else {
        TArray<BYTE> bytes;
        bytes.AddZeroed(text.Len());
        for (INT i = 0; i < text.Len(); i++)
            bytes(i) = static_cast<BYTE>(text(i));
        writer->Serialize(bytes.GetData(), text.Len());
    }
    delete writer;
    return 1;
}

FString appGameDir() { return Printf(TEXT("..\\%sGame\\"), GGameName); }

FString appGameConfigDir() { return appGameDir() + TEXT("Config\\"); }

FString appCleanFilename(const FString& path)
{
    INT last = path.InStr(TEXT("\\"), 1);
    const INT slash = path.InStr(TEXT("/"), 1);
    if (last < slash)
        last = slash;
    return last == -1 ? path : path.Mid(last + 1);
}
