// files, and the archives that read and write them.
#pragma once

#include "UnArchive.h"

class FOutputDevice;

enum EFileWrite {
    FILEWRITE_NoFail = 0x01,
    FILEWRITE_NoReplaceExisting = 0x02,
    FILEWRITE_EvenIfReadOnly = 0x04,
    FILEWRITE_Unbuffered = 0x08,
    FILEWRITE_Append = 0x10,
    FILEWRITE_AllowRead = 0x20,
};

// the offsets are those in the vtable, 820bc3c0
class FFileManager {
public:
    virtual ~FFileManager() = default;
    // reads the list of the files on the disc
    virtual void Init(UBOOL startup) {}                                                                          // 0x00
    virtual FArchive* CreateFileReader(const TCHAR* name, DWORD flags = 0, FOutputDevice* error = nullptr) = 0;  // 0x04
    virtual FArchive* CreateFileWriter(const TCHAR* name, DWORD flags = 0, FOutputDevice* error = nullptr) = 0;  // 0x08
    // -1 when there is no such file
    virtual INT FileSize(const TCHAR* name) = 0;                                                                 // 0x0c
    virtual UBOOL Delete(const TCHAR* name, UBOOL requireExists = 0, UBOOL evenReadOnly = 0) = 0;                // 0x1c
    virtual DWORD Copy(const TCHAR* to, const TCHAR* from, UBOOL replace = 1, UBOOL evenIfReadOnly = 0,
        UBOOL attributes = 0, void* progress = nullptr) = 0;                                                     // 0x20
    // -1 when that is not known
    virtual INT UncompressedFileSize(const TCHAR* name) { return -1; }                                           // 0x10
    virtual INT GetFileStartSector(const TCHAR* name) { return -1; }                                             // 0x14
    virtual UBOOL IsReadOnly(const TCHAR* name) { return 0; }                                                    // 0x18
    virtual UBOOL Move(const TCHAR* to, const TCHAR* from, UBOOL replace = 1, UBOOL evenIfReadOnly = 0,
        UBOOL attributes = 0) { return 0; }                                                                      // 0x24
    virtual UBOOL FindAvailableFilename(const TCHAR* base, const TCHAR* extension, FString& name, INT start) { return 0; } // 0x28
    virtual UBOOL MakeDirectory(const TCHAR* path, UBOOL tree = 0) { return 0; }                                 // 0x2c
    virtual UBOOL DeleteDirectory(const TCHAR* path, UBOOL requireExists = 0, UBOOL tree = 0) { return 0; }      // 0x30
    // adds the names, without their folders
    virtual void FindFiles(TArray<FString>& found, const TCHAR* wildcard, UBOOL files, UBOOL directories) {}     // 0x34
    virtual DOUBLE GetFileAgeSeconds(const TCHAR* name) { return -1; }                                           // 0x38, 82485cb8
    virtual UBOOL SetDefaultDirectory() { return 0; }                                                            // 0x40
    virtual FString GetCurrentDirectory() { return TEXT(""); }                                                   // 0x44
    virtual UBOOL IsDrive(const TCHAR* path) { return 0; }                                                       // 0x4c
};
extern FFileManager* GFileManager; // 82bb81bc

// reads from memory that belongs to the caller (0x88 bytes, 82110988)
class FMemoryReader : public FArchive {
public:
    FMemoryReader(const BYTE* data, INT size, const TCHAR* name = TEXT(""));
    using FArchive::operator<<;
    void Serialize(void* data, INT length) override;
    INT Tell() override { return Offset; }
    INT TotalSize() override { return Size; }
    void Seek(INT position) override { Offset = position; }
    FName GetArchiveName() const override { return *Name; }

private:
    const BYTE* Data;
    INT Offset;
    INT Size;
    FString Name;
};

// writes to an array, which grows (8209f398)
class FMemoryWriter : public FArchive {
public:
    explicit FMemoryWriter(TArray<BYTE>& bytes) : Bytes(bytes), Offset(0)
    {
        ArIsSaving = 1;
        ArIsPersistent = 1;
    }
    using FArchive::operator<<;
    void Serialize(void* data, INT length) override;
    INT Tell() override { return Offset; }
    INT TotalSize() override { return Bytes.Num(); }
    void Seek(INT position) override { Offset = position; }

private:
    TArray<BYTE>& Bytes;
    INT Offset;
};

// a memory reader that can own its data (0x7c bytes, 82110928)
class FBufferReader : public FMemoryReader {
public:
    FBufferReader(void* data, INT size, UBOOL freeData)
        : FMemoryReader(static_cast<const BYTE*>(data), size, TEXT("FArchive")), Data(data), FreeData(freeData)
    {
    }
    ~FBufferReader() override { FBufferReader::Close(); } // 824911f8
    UBOOL Close() override; // 824912a8

private:
    void* Data;
    UBOOL FreeData;
};

// takes 8 bit text and both byte orders of 16 bit text. closes the reader.
UBOOL appLoadFileToString(FString& text, FArchive* reader);
UBOOL appLoadFileToArray(TArray<BYTE>& bytes, FArchive* reader); // 8232f010
// writes 8 bit text when all characters fit
UBOOL appSaveStringToFile(const FString& text, const TCHAR* name, FFileManager* files);

// "..\WarGame\" and the folder with its settings
FString appGameDir();
FString appGameConfigDir(); // 82331a50
// the file name without its folders
FString appCleanFilename(const FString& path); // 8232b898
