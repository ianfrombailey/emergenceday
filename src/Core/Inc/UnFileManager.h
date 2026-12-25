// the file manager of the game: files on the disc by its table of contents, and downloaded content.
#pragma once

#include "PortLock.h"
#include <mutex>

#include "UnFile.h"
#include "UnMap.h"

// what the system does with files. each platform writes its own in its port layer.
namespace SystemFiles {
struct FFound {
    FString Name;
    DWORD Size;
    UBOOL IsDirectory;
};
enum ECreate { CREATE_New = 1, CREATE_Always = 2, CREATE_Append = 4 };

void* OpenRead(const TCHAR* path); // null when it cannot be opened
void* OpenWrite(const TCHAR* path, ECreate how, UBOOL allowRead);
DWORD Read(void* file, void* data, DWORD bytes);
UBOOL Write(void* file, const void* data, DWORD bytes);
UBOOL Seek(void* file, INT position);
INT SeekEnd(void* file);
INT Size(void* file);
UBOOL Close(void* file);
UBOOL IsReadOnly(const TCHAR* path);
void ClearReadOnly(const TCHAR* path);
UBOOL Delete(const TCHAR* path, UBOOL& notFound);
UBOOL Copy(const TCHAR* from, const TCHAR* to, UBOOL replace);
UBOOL Move(const TCHAR* from, const TCHAR* to);
UBOOL MakeDirectory(const TCHAR* path); // also true when it is there already
UBOOL DeleteDirectory(const TCHAR* path, UBOOL& notFound);
void Find(const TCHAR* wildcard, TArray<FFound>& found);
}

// shows progress and can stop a copy
class FCopyProgress {
public:
    virtual UBOOL Poll(FLOAT fraction) = 0;
};

enum ECopyResult { COPY_OK, COPY_MiscFail, COPY_ReadFail, COPY_WriteFail, COPY_Canceled = 6 };


// 0x48c bytes, 8210e338
class FArchiveFileReader : public FArchive {
public:
    FArchiveFileReader(void* file, FOutputDevice* error, INT size);
    ~FArchiveFileReader() override;
    using FArchive::operator<<;
    void Serialize(void* data, INT length) override;
    INT Tell() override { return Pos; }        // 824841a8
    INT TotalSize() override { return Size; }  // 824841b0
    void Seek(INT position) override;
    UBOOL Close() override;

private:
    void FillBuffer();
    void Failed(const TCHAR* format, INT count, INT wanted);

    void* File;           // 0x6c
    FOutputDevice* Error; // 0x70
    INT Size;             // 0x74
    INT Pos;              // 0x78
    INT BufferBase;       // 0x80
    INT BufferCount;      // 0x84
    BYTE Buffer[1024];    // 0x88
};

// 0x107c bytes, 8210e398
class FArchiveFileWriter : public FArchive {
public:
    FArchiveFileWriter(void* file, FOutputDevice* error, INT pos);
    ~FArchiveFileWriter() override;
    using FArchive::operator<<;
    void Serialize(void* data, INT length) override;
    INT Tell() override { return Pos; }
    INT TotalSize() override { return Pos; }
    void Seek(INT position) override;
    UBOOL Close() override;
    void Flush() override;

private:
    void* File;           // 0x6c
    FOutputDevice* Error; // 0x70
    INT Pos;              // 0x74
    INT BufferCount;      // 0x78
    BYTE Buffer[4096];    // 0x7c
};

// what does not depend on the system
class FFileManagerGeneric : public FFileManager {
public:
    DWORD Copy(const TCHAR* to, const TCHAR* from, UBOOL replace, UBOOL evenIfReadOnly, UBOOL attributes, void* progress) override;
    UBOOL MakeDirectory(const TCHAR* path, UBOOL tree) override;
    UBOOL DeleteDirectory(const TCHAR* path, UBOOL requireExists, UBOOL tree) override;
    UBOOL FindAvailableFilename(const TCHAR* base, const TCHAR* extension, FString& name, INT start) override;
    UBOOL IsDrive(const TCHAR* path) override;
};

// 820bc3c0
void ShowDirtyDisc(); // 8245d088, does not come back

class FFileManagerXenon : public FFileManagerGeneric {
public:
    void Init(UBOOL startup) override;
    FArchive* CreateFileReader(const TCHAR* name, DWORD flags, FOutputDevice* error) override;
    FArchive* CreateFileWriter(const TCHAR* name, DWORD flags, FOutputDevice* error) override;
    INT FileSize(const TCHAR* name) override;
    INT UncompressedFileSize(const TCHAR* name) override;
    INT GetFileStartSector(const TCHAR* name) override;
    UBOOL IsReadOnly(const TCHAR* name) override;
    UBOOL Delete(const TCHAR* name, UBOOL requireExists, UBOOL evenReadOnly) override;
    DWORD Copy(const TCHAR* to, const TCHAR* from, UBOOL replace, UBOOL evenIfReadOnly, UBOOL attributes, void* progress) override;
    UBOOL Move(const TCHAR* to, const TCHAR* from, UBOOL replace, UBOOL evenIfReadOnly, UBOOL attributes) override;
    UBOOL MakeDirectory(const TCHAR* path, UBOOL tree) override;
    UBOOL DeleteDirectory(const TCHAR* path, UBOOL requireExists, UBOOL tree) override;
    void FindFiles(TArray<FString>& found, const TCHAR* wildcard, UBOOL files, UBOOL directories) override;
    UBOOL SetDefaultDirectory() override { return 1; }
    FString GetCurrentDirectory() override { return TEXT("D:\\"); } // 82485cc8

    // the name the system knows a file by
    static FString ConvertToXenonPath(const TCHAR* name); // 82483eb8

private:
    struct FTocEntry {
        INT Size;
        INT UncompressedSize; // 0 when it is not compressed
        INT StartSector;      // 0 when it is not known
    };
    INT Look(const TCHAR* name, INT FTocEntry::*member, UBOOL zeroIsMissing);

    TMap<FString, FTocEntry> Toc; // 0x04
    port::RecursiveLock Mutex;   // 0x18
};
