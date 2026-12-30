#include "UnAsyncIO.h"
#include "PortThread.h"

#include <algorithm>

#include "UnCompression.h"
#include "UnFileManager.h"
#include "UnMisc.h"
#include "UnSecureHash.h"

FIOManager* GIOManager;

FIOManager::~FIOManager()
{
    for (INT i = 0; i < CachedIOSystems.Num(); i++)
        delete CachedIOSystems(i);
}
FAsyncIOSystem* FIOManager::GetIOSystem(DWORD tag)
{
    for (INT i = 0; i < CachedIOSystems.Num(); i++)
        if (CachedIOSystems(i)->GetTag() == tag)
            return CachedIOSystems(i);
    return nullptr;
}

void ShowDirtyDisc();

FAsyncIOSystem::FAsyncIOSystem() : Thread([this] { Run(); }) {}

FAsyncIOSystem::~FAsyncIOSystem()
{
    {
        std::lock_guard<std::mutex> lock(Mutex);
        Stopping = true;
    }
    Wake.notify_all();
    Thread.join();
    CloseFiles();
}

QWORD FAsyncIOSystem::QueueRequest(const FString& file, INT offset, INT size, INT uncompressedSize, void* data, DWORD flags,
    std::atomic<INT>* counter, INT priority)
{
    QWORD number;
    {
        std::lock_guard<std::mutex> lock(Mutex);
        number = NextNumber++;
        Requests.AddItem({ number, GFileManager->GetFileStartSector(*file), file, offset, size, uncompressedSize, data, flags, counter, priority, nullptr });
    }
    Wake.notify_all();
    return number;
}

QWORD FAsyncIOSystem::LoadCompressedPieces(const FString& file, INT offset, INT size, INT uncompressedSize, BYTE* const* pieces, DWORD flags,
    std::atomic<INT>* counter, INT priority)
{
    QWORD number;
    {
        std::lock_guard<std::mutex> lock(Mutex);
        number = NextNumber++;
        Requests.AddItem({ number, GFileManager->GetFileStartSector(*file), file, offset, size, uncompressedSize, nullptr, flags, counter, priority, pieces });
    }
    Wake.notify_all();
    return number;
}

QWORD FAsyncIOSystem::LoadData(const FString& file, INT offset, INT size, void* data, std::atomic<INT>* counter, INT priority)
{
    return QueueRequest(file, offset, size, 0, data, 0, counter, priority);
}

QWORD FAsyncIOSystem::LoadCompressedData(const FString& file, INT offset, INT size, INT uncompressedSize, void* data, DWORD flags,
    std::atomic<INT>* counter, INT priority)
{
    return QueueRequest(file, offset, size, uncompressedSize, data, flags, counter, priority);
}

UBOOL FAsyncIOSystem::CancelRequests(const QWORD* requests, INT count)
{
    std::lock_guard<std::mutex> lock(Mutex);
    TArray<INT> found;
    for (INT i = 0; i < Requests.Num() && found.Num() < count; i++)
        if (std::find(requests, requests + count, Requests(i).Number) != requests + count)
            found.AddItem(i);
    if (found.Num() != count)
        return 0;
    for (INT i = found.Num() - 1; i >= 0; i--)
        Requests.Remove(found(i));
    return 1;
}

void FAsyncIOSystem::BlockTillAllRequestsFinished()
{
    for (;;) {
        {
            std::lock_guard<std::mutex> lock(Mutex);
            if (!Requests.Num() && !BusyCount)
                break;
        }
        appSleep(10);
    }
    CloseFiles();
}

void FAsyncIOSystem::SetMinPriority(INT priority)
{
    std::lock_guard<std::mutex> lock(Mutex);
    if (priority < MinPriority)
        Wake.notify_all();
    MinPriority = priority;
}

INT FAsyncIOSystem::GetNextRequestIndex()
{
    constexpr INT Far = 0x7fffffff;
    INT next = -1, first = -1, nextDistance = Far, firstSector = Far, highest = 0;
    for (INT i = 0; i < Requests.Num(); i++) {
        const FRequest& request = Requests(i);
        if (request.Priority < MinPriority)
            continue;
        if (request.Priority > highest) {
            highest = request.Priority;
            next = first = -1;
            nextDistance = firstSector = Far;
        } else if (request.Priority < highest) {
            continue;
        }
        const INT sector = request.FileSortKey + request.Offset / 2048;
        // the head only moves back when nothing is in front of it
        const INT distance = sector >= LastSector ? sector - LastSector : Far;
        if (distance < nextDistance) {
            next = i;
            nextDistance = distance;
        }
        if (sector <= firstSector) {
            first = i;
            firstSector = sector;
        }
    }
    const INT chosen = next != -1 ? next : first;
    if (chosen != -1)
        LastSector = Requests(chosen).FileSortKey + (Requests(chosen).Offset + Requests(chosen).Size) / 2048;
    return chosen;
}

void FAsyncIOSystem::Run()
{
#if defined(__vita__)
    port::SetThread("files", port::FilePriority);
#endif
    std::unique_lock<std::mutex> lock(Mutex);
    while (!Stopping) {
        const INT index = GetNextRequestIndex();
        if (index == -1) {
            Wake.wait(lock);
            continue;
        }
        const FRequest request = Requests(index);
        Requests.Remove(index);
        BusyCount++;
        void* file = FindFile(request.FileName);
        lock.unlock();
        if (file && request.UncompressedSize)
            ReadCompressed(file, request);
        else if (file)
            Read(file, request.Offset, request.Size, request.Dest);
        (*request.Counter)--;
        BusyCount--;
        lock.lock();
    }
}

// packages are on the disc as .xxx whatever name they are asked by
void* FAsyncIOSystem::FindFile(const FString& name)
{
    for (INT i = 0; i < OpenFiles.Num(); i++)
        if (OpenFiles(i).Name == name)
            return OpenFiles(i).File;
    const INT dot = name.InStr(TEXT("."), 1);
    const INT slash = name.InStr(TEXT("\\"), 1);
    const FString package = (dot > slash ? name.Left(dot) : name) + TEXT(".xxx");
    void* file = SystemFiles::OpenRead(*FFileManagerXenon::ConvertToXenonPath(*package));
    if (!file)
        file = SystemFiles::OpenRead(*FFileManagerXenon::ConvertToXenonPath(*name));
    if (file)
        OpenFiles.AddItem({ name, file });
    else
        ShowDirtyDisc();
    return file;
}

// the original reads through a buffer of 128 kb, on sectors
void FAsyncIOSystem::Read(void* file, INT offset, INT size, void* data)
{
    while (SuspendCount > 0)
        appSleep(DWORD(0));
    if (!SystemFiles::Seek(file, offset) || SystemFiles::Read(file, data, size) != static_cast<DWORD>(size))
        ShowDirtyDisc();
}

static DWORD Swapped(DWORD value) { return value << 24 | (value & 0xff00) << 8 | (value >> 8 & 0xff00) | value >> 24; }

// unpacks one block on the thread pool. the reader waits for it and deletes it (0x20 bytes, 8212ff14)
class FAsyncUncompress final : public FQueuedWork {
public:
    FAsyncUncompress(DWORD flags, void* data, INT size, const void* packed, INT packedSize)
        : Data(data), Size(size), Packed(packed), PackedSize(packedSize), Flags(flags)
    {
    }
    void DoWork() override { appUncompressMemory(Flags, Data, Size, Packed, PackedSize); } // 82588320
    void Dispose() override { bIsDone = true; }
    bool IsDone() const { return bIsDone; }

private:
    std::atomic<bool> bIsDone{false}; // 0x04
    void* Data;                       // 0x0c
    INT Size;                         // 0x10
    const void* Packed;               // 0x14
    INT PackedSize;                   // 0x18
    DWORD Flags;                      // 0x1c
};

// 8242b258: blocks like FArchive::SerializeCompressed writes them. one is unpacked while the next is read.
void FAsyncIOSystem::ReadCompressed(void* file, const FRequest& request)
{
    const INT count = (request.UncompressedSize + COMPRESS_BlockSize - 1) / COMPRESS_BlockSize;
    // the tag twice, the sizes of all, then the packed and the full size of each block
    TArray<DWORD> header;
    for (INT i = 0; i < 2 * count + 4; i++)
        header.AddItem(0);
    const INT headerSize = header.Num() * sizeof(DWORD);
    Read(file, request.Offset, headerSize, &header(0));
    if (header(0) == PACKAGE_FILE_TAG_SWAPPED)
        for (INT i = 0; i < header.Num(); i++)
            header(i) = Swapped(header(i));
    if (header(0) != PACKAGE_FILE_TAG)
        return;
    INT largest = 0;
    for (INT i = 0; i < count; i++)
        largest = std::max(largest, static_cast<INT>(header(4 + 2 * i)));
    void* const packed[2] = {appMalloc(largest), appMalloc(largest)};
    INT offset = request.Offset + headerSize;
    BYTE* const whole = static_cast<BYTE*>(request.Dest);
    INT done = 0;
    const auto readBlock = [&](INT block) {
        const INT packedSize = header(4 + 2 * block);
        Read(file, offset, packedSize, packed[block % 2]);
        offset += packedSize;
    };
    if (count > 0)
        readBlock(0);
    for (INT i = 0; i < count; i++) {
        const INT size = header(5 + 2 * i);
        // (a block that would lie across two pieces is unpacked beside them and copied)
        const INT inPiece = done % PartPieceBytes;
        const bool crosses = !whole && inPiece + size > PartPieceBytes;
        BYTE* const beside = crosses ? static_cast<BYTE*>(appMalloc(size)) : nullptr;
        BYTE* const to = whole ? whole + done : crosses ? beside : request.Pieces[done / PartPieceBytes] + inPiece;
        FAsyncUncompress work(request.CompressionFlags, to, size, packed[i % 2], header(4 + 2 * i));
        // the tools have no pool
        if (GThreadPool)
            GThreadPool->AddQueuedWork(&work);
        else {
            work.DoWork();
            work.Dispose();
        }
        if (i + 1 < count)
            readBlock(i + 1);
        while (!work.IsDone())
            appSleep(DWORD(0));
        if (crosses) {
            const INT first = PartPieceBytes - inPiece;
            std::memcpy(request.Pieces[done / PartPieceBytes] + inPiece, beside, first);
            std::memcpy(request.Pieces[done / PartPieceBytes + 1], beside + first, size - first);
            appFree(beside);
        }
        done += size;
    }
    appFree(packed[0]);
    appFree(packed[1]);
}

void FAsyncIOSystem::CloseFiles()
{
    std::lock_guard<std::mutex> lock(Mutex);
    for (INT i = 0; i < OpenFiles.Num(); i++)
        SystemFiles::Close(OpenFiles(i).File);
    OpenFiles.Empty();
}

// ---- archive

FArchive* appCreateAsyncReader(const TCHAR* filename) { return new FArchiveAsync(filename); }

FArchiveAsync::FArchiveAsync(const TCHAR* filename)
    : FileName(filename), FileSize(GFileManager->FileSize(filename)), CurrentPos(0), CompressedChunks(nullptr), CurrentChunkIndex(0),
      CompressionFlags(0)
{
    ArIsLoading = 1;
    ArIsPersistent = 1;
    ArIsError = FileSize < 0;
}

FArchiveAsync::~FArchiveAsync() { FlushCache(); }

UBOOL FArchiveAsync::Close()
{
    FlushCache();
    return !ArIsError;
}

void FArchiveAsync::FlushCache()
{
    while (Parts[0].Pending || Parts[1].Pending)
        appSleep(DWORD(0));
    WindowStart = WindowEnd = 0;
    for (FPart& part : Parts) {
        FreePart(part);
        part.Start = part.End = 0;
    }
}

void FArchiveAsync::FreePart(FPart& part)
{
    appFree(part.Data);
    part.Data = nullptr;
    for (INT i = 0; i < part.Pieces.Num(); i++)
        appFree(part.Pieces(i));
    part.Pieces.Empty();
}

UBOOL FArchiveAsync::SetCompressionMap(TArray<FCompressedChunk>* chunks, DWORD flags)
{
    CompressedChunks = chunks;
    CompressionFlags = flags;
    CurrentChunkIndex = 0;
    FlushCache();
    return 1;
}

void FArchiveAsync::PrecacheCompressedChunk(INT chunk, INT i)
{
    const FCompressedChunk& from = (*CompressedChunks)(chunk);
    FPart& part = Parts[i];
    part.Start = from.UncompressedOffset;
    part.End = from.UncompressedOffset + from.UncompressedSize;
    FreePart(part);
    for (INT left = from.UncompressedSize; left > 0; left -= PartPieceBytes)
        part.Pieces.AddItem(static_cast<BYTE*>(appMalloc(std::min(left, PartPieceBytes))));
    part.Pending++;
    GetAsyncIOSystem()->LoadCompressedPieces(FileName, from.CompressedOffset, from.CompressedSize, from.UncompressedSize, part.Pieces.GetData(),
        CompressionFlags, &part.Pending, AIOP_Low + 1);
}

// 1 when the data is there. otherwise it has to be called again.
UBOOL FArchiveAsync::Precache(INT offset, INT size)
{
    const auto holds = [offset, size](const FPart& part) { return offset >= part.Start && offset + size <= part.End; };
    if (holds(Parts[0]))
        return !Parts[0].Pending;
    if (Parts[0].Pending || Parts[1].Pending)
        return 0;

    // (the first part goes)
    WindowStart = WindowEnd = 0;
    if (!CompressedChunks) {
        constexpr INT Least = 0x20000;
        FPart& part = Parts[0];
        part.Start = offset;
        part.End = std::min(offset + std::max(size, Least), FileSize);
        FreePart(part);
        part.Data = static_cast<BYTE*>(appMalloc(part.End - part.Start));
        part.Pending++;
        GetAsyncIOSystem()->LoadData(FileName, part.Start, part.End - part.Start, part.Data, &part.Pending, AIOP_Low + 1);
        return 0;
    }

    // the part that was read ahead is the next one to use
    FreePart(Parts[0]);
    Parts[0].Data = Parts[1].Data;
    Parts[0].Pieces = std::move(Parts[1].Pieces);
    Parts[0].Start = Parts[1].Start;
    Parts[0].End = Parts[1].End;
    Parts[1].Data = nullptr;
    Parts[1].Pieces.Empty();
    Parts[1].Start = Parts[1].End = 0;
    const TArray<FCompressedChunk>& chunks = *CompressedChunks;
    INT chunk = 0;
    while (chunk < chunks.Num()
        && !(offset >= chunks(chunk).UncompressedOffset && offset < chunks(chunk).UncompressedOffset + chunks(chunk).UncompressedSize))
        chunk++;
    CurrentChunkIndex = chunk;
    if (!holds(Parts[0]))
        PrecacheCompressedChunk(chunk, 0);
    if (chunk + 1 < chunks.Num())
        PrecacheCompressedChunk(chunk + 1, 1);
    return 0;
}

void FArchiveAsync::Serialize(void* data, INT length)
{
    if (CurrentPos >= WindowStart && length <= WindowEnd - CurrentPos) {
        memcpy(data, Window + (CurrentPos - WindowStart), length);
        CurrentPos += length;
        return;
    }
    while (!Precache(CurrentPos, length))
        appSleep(DWORD(0));
    const FPart& part = Parts[0];
    INT at = CurrentPos - part.Start;
    if (part.Data)
        memcpy(data, part.Data + at, length);
    else
        for (INT left = length; left > 0;) {
            const INT inPiece = at % PartPieceBytes, count = std::min(left, PartPieceBytes - inPiece);
            memcpy(static_cast<BYTE*>(data) + (length - left), part.Pieces(at / PartPieceBytes) + inPiece, count);
            at += count;
            left -= count;
        }
    CurrentPos += length;
    if (part.Data) {
        Window = part.Data;
        WindowStart = part.Start;
        WindowEnd = part.End;
    } else if (const INT piece = (CurrentPos - part.Start) / PartPieceBytes; piece < part.Pieces.Num()) {
        Window = part.Pieces(piece);
        WindowStart = part.Start + piece * PartPieceBytes;
        WindowEnd = std::min(WindowStart + PartPieceBytes, part.End);
    }
}
