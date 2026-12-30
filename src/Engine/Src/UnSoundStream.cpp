// long waves that stay on the disc: a few pieces of 32 KB are in memory for each one that plays, read ahead by a thread.
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "PortCondition.h"
#include "UnAsyncIO.h"
#include "UnAudio.h"
#include "UnCompression.h"
#include "UnFileManager.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnSoundPieces.h"

namespace {

constexpr INT PacketBytes = 2048;

struct FStreamStats {
    std::atomic<unsigned> Waves{0}, WaveKB{0}, Read{0}, Late{0}, Failed{0};
} GStats;

DWORD SwappedWord(DWORD v) { return v >> 24 | (v >> 8 & 0xff00) | (v << 8 & 0xff0000) | v << 24; }

// reads parts of package files, for the thread alone
class FPackageReader {
public:
    // bytes of the package as they are when it is unpacked
    bool Read(const FString& name, const TArray<FCompressedChunk>& chunks, DWORD flags, INT at, INT size, BYTE* to)
    {
        while (size > 0) {
            INT chunk = 0;
            while (chunk < chunks.Num() && !(at >= chunks(chunk).UncompressedOffset && at < chunks(chunk).UncompressedOffset + chunks(chunk).UncompressedSize))
                chunk++;
            if (chunk == chunks.Num())
                return ReadRaw(name, at, size, to);
            const FBlock* const block = FindBlock(name, chunks(chunk), flags, at);
            if (!block)
                return false;
            const INT from = at - block->Start, count = std::min(size, block->Size - from);
            std::memcpy(to, &block->Data[from], count);
            at += count;
            to += count;
            size -= count;
        }
        return true;
    }

private:
    struct FBlock {
        FString Name;
        INT Start = 0, Size = 0; // in the unpacked file
        std::vector<BYTE> Data;
        unsigned Used = 0;
    };
    // where the blocks of a chunk lie
    struct FTable {
        FString Name;
        INT Chunk = -1;
        std::vector<DWORD> Words;
        unsigned Used = 0;
    };
    struct FFile {
        FString Name;
        void* File = nullptr;
        unsigned Used = 0;
    };

    void* Open(const FString& name)
    {
        FFile* oldest = &Files[0];
        for (FFile& file : Files) {
            if (file.File && file.Name == name) {
                file.Used = ++Clock;
                return file.File;
            }
            if (file.Used < oldest->Used)
                oldest = &file;
        }
        // packages are on the disc as .xxx whatever name they are asked by
        const INT dot = name.InStr(TEXT("."), 1), slash = name.InStr(TEXT("\\"), 1);
        const FString package = (dot > slash ? name.Left(dot) : name) + TEXT(".xxx");
        void* file = SystemFiles::OpenRead(*FFileManagerXenon::ConvertToXenonPath(*package));
        if (!file)
            file = SystemFiles::OpenRead(*FFileManagerXenon::ConvertToXenonPath(*name));
        if (!file)
            return nullptr;
        if (oldest->File)
            SystemFiles::Close(oldest->File);
        oldest->Name = name;
        oldest->File = file;
        oldest->Used = ++Clock;
        return file;
    }
    bool ReadRaw(const FString& name, INT at, INT size, void* to)
    {
        void* const file = Open(name);
        return file && SystemFiles::Seek(file, at) && SystemFiles::Read(file, to, size) == static_cast<DWORD>(size);
    }
    const FTable* FindTable(const FString& name, const FCompressedChunk& chunk)
    {
        FTable* oldest = &Tables[0];
        for (FTable& table : Tables) {
            if (table.Chunk == chunk.CompressedOffset && table.Name == name) {
                table.Used = ++Clock;
                return &table;
            }
            if (table.Used < oldest->Used)
                oldest = &table;
        }
        // the tag twice, the sizes of all, then the packed and the full size of each block
        const INT count = (chunk.UncompressedSize + COMPRESS_BlockSize - 1) / COMPRESS_BlockSize;
        oldest->Chunk = -1;
        oldest->Words.assign(2 * count + 4, 0);
        if (!ReadRaw(name, chunk.CompressedOffset, static_cast<INT>(oldest->Words.size() * sizeof(DWORD)), oldest->Words.data()))
            return nullptr;
        if (oldest->Words[0] == PACKAGE_FILE_TAG_SWAPPED)
            for (DWORD& word : oldest->Words)
                word = SwappedWord(word);
        if (oldest->Words[0] != PACKAGE_FILE_TAG)
            return nullptr;
        oldest->Name = name;
        oldest->Chunk = chunk.CompressedOffset;
        oldest->Used = ++Clock;
        return oldest;
    }
    const FBlock* FindBlock(const FString& name, const FCompressedChunk& chunk, DWORD flags, INT at)
    {
        const INT index = (at - chunk.UncompressedOffset) / COMPRESS_BlockSize, start = chunk.UncompressedOffset + index * COMPRESS_BlockSize;
        FBlock* oldest = &Blocks[0];
        for (FBlock& block : Blocks) {
            if (block.Size && block.Start == start && block.Name == name) {
                block.Used = ++Clock;
                return &block;
            }
            if (block.Used < oldest->Used)
                oldest = &block;
        }
        const FTable* const table = FindTable(name, chunk);
        if (!table)
            return nullptr;
        INT offset = chunk.CompressedOffset + static_cast<INT>(table->Words.size() * sizeof(DWORD));
        for (INT i = 0; i < index; i++)
            offset += static_cast<INT>(table->Words[4 + 2 * i]);
        const INT packedSize = static_cast<INT>(table->Words[4 + 2 * index]), size = static_cast<INT>(table->Words[5 + 2 * index]);
        if (packedSize <= 0 || packedSize > 2 * COMPRESS_BlockSize || size <= 0 || size > COMPRESS_BlockSize)
            return nullptr;
        oldest->Size = 0;
        Packed.resize(packedSize);
        oldest->Data.resize(COMPRESS_BlockSize);
        if (!ReadRaw(name, offset, packedSize, Packed.data()) || !appUncompressMemory(flags, oldest->Data.data(), size, Packed.data(), packedSize))
            return nullptr;
        oldest->Name = name;
        oldest->Start = start;
        oldest->Size = size;
        oldest->Used = ++Clock;
        return oldest;
    }

    FFile Files[4];
    FTable Tables[8];
    FBlock Blocks[3];
    std::vector<BYTE> Packed;
    unsigned Clock = 0;
};

} // namespace

struct FStreamedWave final : port::WaveStream {
    struct FPiece {
        BYTE* Data = nullptr;
        unsigned Used = 0;
        bool Asked = false;
        bool Kept = false; // never leaves memory: the start, and where a loop begins and ends
    };

    ~FStreamedWave() override;
    bool CopyPacket(uint32_t packet, uint8_t* to) override;
    void Want(uint32_t packet) override;

    INT BytesOf(INT piece) const { return std::min(DataBytes - piece * FSoundPieces::PieceBytes, FSoundPieces::PieceBytes); }
    void Ask(INT piece);

    FString File;
    std::string Name;
    TArray<FCompressedChunk> Chunks;
    DWORD Flags = 0;
    INT Start = 0, DataBytes = 0;
    std::vector<FPiece> Pieces;
    std::vector<BYTE> SkipBytes;
    std::vector<uint32_t> SeekTable;
};

namespace {

// the pieces of all streamed waves: a thread reads what is asked for, the longest unused one leaves for it
struct FStreamer {
    std::mutex Lock;
    port::Condition Changed;
    std::deque<std::pair<FStreamedWave*, INT>> Asked;
    std::vector<std::pair<FStreamedWave*, INT>> Loaded; // those that may leave
    FStreamedWave* Reading = nullptr;
    unsigned Clock = 0;
    bool Started = false;

    static size_t MostPieces()
    {
        // EDAY_SOUND_STREAM_KB=n: how much of the streamed waves is in memory at most (2048)
        static const size_t most = std::max(8, (std::getenv("EDAY_SOUND_STREAM_KB") ? std::atoi(std::getenv("EDAY_SOUND_STREAM_KB")) : 2048) * 1024 / FSoundPieces::PieceBytes);
        return most;
    }
    // (with the lock. what leaves is freed by the caller without it: the heap may be waited for, and the mixer waits for this lock)
    void MakeRoom(std::vector<BYTE*>& gone)
    {
        constexpr unsigned recent = 64; // what was touched in the last calls is about to be played
        while (Loaded.size() >= MostPieces()) {
            size_t oldest = 0;
            for (size_t i = 1; i < Loaded.size(); i++)
                if (Loaded[i].first->Pieces[Loaded[i].second].Used < Loaded[oldest].first->Pieces[Loaded[oldest].second].Used)
                    oldest = i;
            FStreamedWave::FPiece& piece = Loaded[oldest].first->Pieces[Loaded[oldest].second];
            if (Clock - piece.Used < recent && Loaded.size() < MostPieces() * 2)
                return;
            gone.push_back(piece.Data);
            piece.Data = nullptr;
            Loaded.erase(Loaded.begin() + static_cast<std::ptrdiff_t>(oldest));
        }
    }
    void Run()
    {
        static FPackageReader reader;
        std::vector<BYTE*> gone;
        std::unique_lock<std::mutex> lock(Lock);
        for (;;) {
            Changed.wait(lock, [this] { return !Asked.empty(); });
            const auto [wave, index] = Asked.front();
            Asked.pop_front();
            Reading = wave;
            MakeRoom(gone);
            lock.unlock();
            for (BYTE* const piece : gone)
                FreeSoundPiece(piece);
            gone.clear();
            const INT bytes = wave->BytesOf(index);
            BYTE* data = AllocateSoundPiece(FSoundPieces::PieceBytes);
            const bool good = data && reader.Read(wave->File, wave->Chunks, wave->Flags, wave->Start + index * FSoundPieces::PieceBytes, bytes, data);
            if (!good && GStats.Failed.fetch_add(1) < 8)
                std::fprintf(stderr, "sound stream: piece %d of %s could not be read\n", static_cast<int>(index), wave->Name.c_str());
            if (!good && data)
                std::memset(data, 0, FSoundPieces::PieceBytes);
            lock.lock();
            FStreamedWave::FPiece& piece = wave->Pieces[index];
            piece.Asked = false;
            if (data && !piece.Data) {
                piece.Data = data;
                piece.Used = ++Clock;
                Loaded.push_back({wave, index});
            }
            Reading = nullptr;
            Changed.notify_all();
            if (GStats.Read.fetch_add(1) % 64 == 63)
                std::fprintf(stderr, "sound stream: %u waves of %u KB stayed on the disc, %u pieces read, %u asked for too late, %u failed, %u in memory\n", GStats.Waves.load(),
                             GStats.WaveKB.load(), GStats.Read.load(), GStats.Late.load(), GStats.Failed.load(), static_cast<unsigned>(Loaded.size()));
        }
    }
};
FStreamer& Streamer()
{
    static auto& streamer = *new FStreamer;
    return streamer;
}

} // namespace

// (with the lock)
void FStreamedWave::Ask(INT piece)
{
    FStreamer& streamer = Streamer();
    if (Pieces[piece].Data || Pieces[piece].Asked)
        return;
    Pieces[piece].Asked = true;
    if (!streamer.Started) {
        streamer.Started = true;
        std::thread([&streamer] { streamer.Run(); }).detach();
    }
    streamer.Asked.push_back({this, piece});
    streamer.Changed.notify_all();
}

bool FStreamedWave::CopyPacket(uint32_t packet, uint8_t* to)
{
    constexpr INT perPiece = FSoundPieces::PieceBytes / PacketBytes;
    const INT index = static_cast<INT>(packet) / perPiece;
    FStreamer& streamer = Streamer();
    std::lock_guard<std::mutex> lock(streamer.Lock);
    if (index >= static_cast<INT>(Pieces.size()))
        return false;
    FPiece& piece = Pieces[index];
    piece.Used = ++streamer.Clock;
    // the next two are read while this one plays
    for (INT i = 0; i <= 2 && index + i < static_cast<INT>(Pieces.size()); i++) {
        if (FPiece& next = Pieces[index + i]; next.Data)
            next.Used = streamer.Clock;
        else
            Ask(index + i);
    }
    if (!piece.Data) {
        if (GStats.Late.fetch_add(1) % 256 == 0)
            std::fprintf(stderr, "sound stream: piece %d of %s is asked for before it is read\n", static_cast<int>(index), Name.c_str());
        return false;
    }
    std::memcpy(to, piece.Data + (packet % perPiece) * PacketBytes, PacketBytes);
    return true;
}
void FStreamedWave::Want(uint32_t packet)
{
    const INT index = static_cast<INT>(packet) / (FSoundPieces::PieceBytes / PacketBytes);
    std::lock_guard<std::mutex> lock(Streamer().Lock);
    if (index < static_cast<INT>(Pieces.size())) {
        Pieces[index].Used = ++Streamer().Clock;
        Ask(index);
    }
}

FStreamedWave::~FStreamedWave()
{
    FStreamer& streamer = Streamer();
    std::unique_lock<std::mutex> lock(streamer.Lock);
    const auto isMine = [this](const std::pair<FStreamedWave*, INT>& entry) { return entry.first == this; };
    streamer.Asked.erase(std::remove_if(streamer.Asked.begin(), streamer.Asked.end(), isMine), streamer.Asked.end());
    streamer.Changed.wait(lock, [&] { return streamer.Reading != this; });
    streamer.Loaded.erase(std::remove_if(streamer.Loaded.begin(), streamer.Loaded.end(), isMine), streamer.Loaded.end());
    lock.unlock();
    for (FPiece& piece : Pieces)
        if (piece.Data)
            FreeSoundPiece(piece.Data);
}

port::WaveStream* AsWaveStream(FStreamedWave* wave) { return wave; }
void DeleteStreamedWave(FStreamedWave* wave) { delete wave; }

// the archive stands at the wave's data. 0 for a wave that has to be read whole, the archive is then where it was
FStreamedWave* OpenStreamedWave(FArchive& ar, const USoundNodeWave* wave, const BYTE* head, INT formatSize, INT seekTableSize, INT dataSize)
{
    // EDAY_SOUND_STREAM=0: every wave is read into memory with its package
    static const bool off = std::getenv("EDAY_SOUND_STREAM") && !std::atoi(std::getenv("EDAY_SOUND_STREAM"));
    constexpr INT leastPieces = 4;
    ULinkerLoad* const linker = wave->Linker;
    if (off || dataSize < leastPieces * FSoundPieces::PieceBytes || !linker || static_cast<FArchive*>(linker) != &ar || seekTableSize < 12)
        return nullptr;
    // (a file that is compressed as a whole has no map of its parts)
    if (!dynamic_cast<FArchiveAsync*>(linker->Loader))
        return nullptr;
    const INT start = ar.Tell(), streams = head[12 + 8];
    auto* const made = new FStreamedWave;
    made->File = linker->Filename;
    const FString name = wave->GetName();
    for (INT i = 0; i < name.Len(); i++)
        made->Name += static_cast<char>((*name)[i]);
    if (linker->Summary.PackageFlags & PKG_StoreCompressed)
        for (INT i = 0; i < linker->Summary.CompressedChunks.Num(); i++) {
            const FCompressedChunk& chunk = linker->Summary.CompressedChunks(i);
            if (chunk.UncompressedOffset < start + dataSize && chunk.UncompressedOffset + chunk.UncompressedSize > start)
                made->Chunks.AddItem(chunk);
        }
    made->Flags = linker->Summary.CompressionFlags;
    made->Start = start;
    made->DataBytes = dataSize;
    made->Pieces.resize((dataSize + FSoundPieces::PieceBytes - 1) / FSoundPieces::PieceBytes);
    made->SeekTable.resize(seekTableSize / 4);
    std::memcpy(made->SeekTable.data(), head + 12 + formatSize, made->SeekTable.size() * 4);
    const auto little = [head](INT at) { return static_cast<DWORD>(head[at + 3]) << 24 | head[at + 2] << 16 | head[at + 1] << 8 | head[at]; };
    made->Pieces[0].Kept = true;
    for (INT i = 0; i < streams; i++)
        if (const DWORD end = little(24 + i * 20 + 12))
            for (const DWORD bit : {little(24 + i * 20 + 8), end})
                if (const size_t piece = bit / 8 / FSoundPieces::PieceBytes; piece < made->Pieces.size())
                    made->Pieces[piece].Kept = true;
    // the seek table does not say which packet belongs to which stream: with more than one the headers are read
    BYTE* scratch = nullptr;
    if (streams > 1)
        scratch = static_cast<BYTE*>(appMalloc(FSoundPieces::PieceBytes));
    for (INT i = 0; i < static_cast<INT>(made->Pieces.size()); i++) {
        const INT bytes = made->BytesOf(i);
        BYTE* to = scratch;
        if (made->Pieces[i].Kept)
            to = made->Pieces[i].Data = AllocateSoundPiece(FSoundPieces::PieceBytes);
        if (!to)
            continue;
        ar.Seek(start + i * FSoundPieces::PieceBytes);
        ar.Serialize(to, bytes);
        for (INT at = 0; streams > 1 && at + PacketBytes <= bytes; at += PacketBytes)
            made->SkipBytes.push_back(to[at + 3]);
    }
    if (scratch)
        appFree(scratch);
    ar.Seek(start + dataSize);
    made->Seek = made->SeekTable.data();
    made->SeekWords = static_cast<uint32_t>(made->SeekTable.size());
    made->Skips = made->SkipBytes.empty() ? nullptr : made->SkipBytes.data();
    GStats.Waves.fetch_add(1);
    GStats.WaveKB.fetch_add(static_cast<unsigned>(dataSize / 1024));
    return made;
}
