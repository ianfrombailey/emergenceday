// reading files on a thread of its own.
#pragma once

#include <atomic>
#include <mutex>
#include <thread>

#include "PortCondition.h"
#include "UnArchive.h"
#include "UnLinker.h"

enum EAsyncIOPriority { AIOP_MIN, AIOP_Low, AIOP_BelowNormal, AIOP_Normal, AIOP_High, AIOP_MAX };

enum { IOSYSTEM_GenericAsync };

// port: a compressed part of a file is unpacked into pieces of this size. after a long session the free memory lies in hundreds of
// small pieces, and a part of some megabytes in one piece ended the game with 50 MB free. it is the size of a compressed block, so each
// is unpacked right where it stays
constexpr INT PartPieceBytes = 0x20000;

// takes the requests of the highest priority first, and of those the next one on the disc. (8210dd08)
class FAsyncIOSystem {
public:
    FAsyncIOSystem();
    virtual ~FAsyncIOSystem();
    virtual DWORD GetTag() const { return IOSYSTEM_GenericAsync; } // 0x04

    // counter goes down by one when the data is there. the number is for CancelRequests.
    QWORD LoadData(const FString& file, INT offset, INT size, void* data, std::atomic<INT>* counter, INT priority);        // 8242b640
    QWORD LoadCompressedData(const FString& file, INT offset, INT size, INT uncompressedSize, void* data, DWORD flags,
        std::atomic<INT>* counter, INT priority);                                                                          // 8242b6b8
    // port: as LoadCompressedData, the data goes to pieces of PartPieceBytes each. the list stays where it is until the counter goes down
    QWORD LoadCompressedPieces(const FString& file, INT offset, INT size, INT uncompressedSize, BYTE* const* pieces, DWORD flags,
        std::atomic<INT>* counter, INT priority);
    // 1 when none of them had started. their counters stay as they are.
    UBOOL CancelRequests(const QWORD* requests, INT count);   // 8242b738
    void BlockTillAllRequestsFinished();                      // 8242bf58, also closes the files
    void Suspend() { SuspendCount++; }                        // 8242ba80
    void Resume() { SuspendCount--; }                         // 8242baa8
    // requests below it wait
    void SetMinPriority(INT priority);                        // 8242bad0

private:
    struct FRequest { // 0x38 bytes
        QWORD Number;
        INT FileSortKey; // 0x0c, where the file starts on the disc
        FString FileName;
        INT Offset;
        INT Size;
        INT UncompressedSize; // 0 when it is not compressed
        void* Dest;
        DWORD CompressionFlags;
        std::atomic<INT>* Counter;
        INT Priority;
        BYTE* const* Pieces; // port: where the data goes when Dest is null
    };
    struct FOpenFile {
        FString Name;
        void* File;
    };

    QWORD QueueRequest(const FString& file, INT offset, INT size, INT uncompressedSize, void* data, DWORD flags,
        std::atomic<INT>* counter, INT priority);             // 8242b140
    void Run();                                               // 8242bbf8
    INT GetNextRequestIndex();                                // 8247fd68
    void* FindFile(const FString& name);                      // with 8247fa20
    void Read(void* file, INT offset, INT size, void* data);  // 8247f7f8
    void ReadCompressed(void* file, const FRequest& request); // 8242b258
    void CloseFiles();                                        // 8242bfc8

    std::mutex Mutex;
    port::Condition Wake;
    TArray<FRequest> Requests;       // 0x20
    TArray<FOpenFile> OpenFiles;     // 0x0c
    std::atomic<INT> BusyCount{0};   // 0x30
    std::atomic<INT> SuspendCount{0}; // 0x40
    QWORD NextNumber = 1;            // 0x38
    INT MinPriority = AIOP_MIN;      // 0x44
    INT LastSector = 0;              // 0x58
    bool Stopping = false;
    std::thread Thread;              // last, it uses all others
};

// owns the systems that read, one for each kind (0x14 bytes, 820e4860)
class FIOManager {
public:
    virtual ~FIOManager();                          // 0x00, 823330a8
    virtual FAsyncIOSystem* GetIOSystem(DWORD tag); // 0x04, 823331e0

    TArray<FAsyncIOSystem*> CachedIOSystems; // 0x04
};
extern FIOManager* GIOManager; // 82bf7aa0
inline FAsyncIOSystem* GetAsyncIOSystem() { return GIOManager->GetIOSystem(IOSYSTEM_GenericAsync); }

// reads a file ahead. it holds the part that is read now and, for a file compressed in parts, the next one. (0xac bytes, 821047a8)
class FArchiveAsync : public FArchive {
public:
    explicit FArchiveAsync(const TCHAR* filename); // 8242c098
    ~FArchiveAsync() override;                     // 8242c250
    using FArchive::operator<<;
    void Serialize(void* data, INT length) override; // 8242c690
    const BYTE* TakeInPlace(INT length) override
    {
        if (CurrentPos < WindowStart || length > WindowEnd - CurrentPos)
            return nullptr;
        const BYTE* const at = Window + (CurrentPos - WindowStart);
        CurrentPos += length;
        return at;
    }
    INT Tell() override { return CurrentPos; }
    INT TotalSize() override { return FileSize; }
    void Seek(INT position) override { CurrentPos = position; } // 8242c790
    UBOOL Precache(INT offset, INT size) override;              // 8242c460
    UBOOL SetCompressionMap(TArray<FCompressedChunk>* chunks, DWORD flags) override; // 8242c308
    UBOOL Close() override;                                     // 8242c2d0

private:
    void FlushCache();                              // 8242c1d0
    struct FPart;
    static void FreePart(FPart& part);
    void PrecacheCompressedChunk(INT chunk, INT i); // 8242c340

    struct FPart {
        INT Start = 0;
        INT End = 0;
        BYTE* Data = nullptr;
        TArray<BYTE*> Pieces; // port: a compressed part's data, PartPieceBytes each
        std::atomic<INT> Pending{0};
    };
    FString FileName;  // 0x6c
    INT FileSize;      // 0x78
    INT CurrentPos;    // 0x7c
    FPart Parts[2];    // 0x80
    // port: the piece of the first part that the last read ended in. most reads are of a few bytes and lie in it
    const BYTE* Window = nullptr;
    INT WindowStart = 0, WindowEnd = 0;
    TArray<FCompressedChunk>* CompressedChunks; // 0xa0
    INT CurrentChunkIndex;                      // 0xa4
    DWORD CompressionFlags;                     // 0xa8
};
