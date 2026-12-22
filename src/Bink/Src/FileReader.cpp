// the reader for plain files: a ring buffer the background thread fills in blocks of 128 kb.
#include <algorithm>
#include <cstddef>
#include <cstring>

#include "BinkDecode.h"
#include "BinkXdk.h"

namespace
{
constexpr u32 kReadBlock = 0x20000;
constexpr u32 kBufferAlignment = 0x1000;
constexpr u32 kNoSeek = 0xffffffff;

// the reader's state in BINKIO::iodata
struct FileState
{
    volatile u32 Paused;     // 0x0
    void* File;              // 0x4
    u32 FilePosition;        // 0x8: where the next read of the file starts
    u32 BufferPosition;      // 0xc: where the next frame starts
    u8* ReadPointer;         // 0x10
    volatile u32 FreeBytes;  // 0x14
    u8* Buffer;              // 0x1c
    u8* BufferEnd;           // 0x20
    u8* WritePointer;        // 0x24
    u32 KeepOpen;            // 0x28: the caller owns the file
    u32 StartOffset;         // 0x2c
    u32 FileSize;            // 0x30
    u32 Simulate;            // 0x34: bytes a second of a slower drive, 0 for none
    s32 SimulateDelay;       // 0x38: milliseconds still to wait
};
static_assert(sizeof(FileState) <= sizeof(BINKIO::iodata));

FileState& State(BINKIO* io)
{
    return *reinterpret_cast<FileState*>(io->iodata);
}

void Suspend(BINKIO* io)
{
    if (io->suspend_callback)
        io->suspend_callback(io);
}

void Resume(BINKIO* io)
{
    if (io->resume_callback)
        io->resume_callback(io);
}

void AtomicAdd(volatile u32& value, u32 amount)
{
    __atomic_fetch_add(&value, amount, __ATOMIC_SEQ_CST);
}

// the file holds little endian words
void SwapWords(void* data, u32 bytes)
{
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    u8* word = static_cast<u8*>(data);
    for (u32 count = (bytes + 3) >> 2; count; --count, word += 4)
    {
        std::swap(word[0], word[3]);
        std::swap(word[1], word[2]);
    }
#endif
}

void Seek(FileState& state, u32 position)
{
    Xdk::SetFilePointer(state.File, static_cast<s32>(state.StartOffset + position), nullptr, 0);
    state.FilePosition = position;
}

// 82af0730
u32 ReadHeader(BINKIO* io, s32 offset, void* dest, u32 size)
{
    FileState& state = State(io);
    Suspend(io);
    const u32 position = static_cast<u32>(offset);
    if (position != kNoSeek && state.FilePosition != position)
        Seek(state, position);
    u32 read = 0;
    Xdk::ReadFile(state.File, dest, size, &read, nullptr);
    if (read != size)
        io->ReadError = 1;
    state.FilePosition += read;
    state.BufferPosition = state.FilePosition;
    io->CurBufSize = std::min<u32>(state.FileSize - state.BufferPosition, u32(io->BufSize));
    Resume(io);
    SwapWords(dest, read);
    return read;
}

// 82af0850: waits as long as a drive of the simulated speed would have taken
void SimulateRead(BINKIO* io, u32 bytes, u32 startTime)
{
    FileState& state = State(io);
    u32 last = BinkTimerRead();
    state.SimulateDelay += static_cast<s32>(static_cast<u32>(static_cast<u64>(bytes) * 1000 / state.Simulate) - last + startTime);
    while (state.SimulateDelay > 0)
    {
        u32 now;
        do
            now = BinkTimerRead();
        while (now - last < static_cast<u32>(state.SimulateDelay));
        state.SimulateDelay += static_cast<s32>(last - now);
        last = now;
    }
}

// 82af08e0
u32 ReadFrame(BINKIO* io, u32 frame, s32 offset, void* destination, u32 size)
{
    FileState& state = State(io);
    if (io->ReadError)
        return 0;
    const u32 start = BinkTimerRead();
    const u32 position = static_cast<u32>(offset);
    bool suspended = false;
    if (position != kNoSeek && state.BufferPosition != position)
    {
        suspended = true;
        Suspend(io);
        if (position > state.BufferPosition && position <= state.FilePosition)
        {
            // the frame is in the buffer already
            const u32 skip = position - state.BufferPosition;
            state.BufferPosition = position;
            state.FreeBytes = state.FreeBytes + skip;
            io->CurBufUsed = io->CurBufUsed - skip;
            state.ReadPointer += skip;
            if (state.ReadPointer > state.BufferEnd)
                state.ReadPointer -= io->BufSize;
        }
        else
        {
            Seek(state, position);
            state.BufferPosition = position;
            state.FreeBytes = io->BufSize;
            io->CurBufUsed = 0;
            state.ReadPointer = state.Buffer;
            state.WritePointer = state.Buffer;
        }
    }

    u8* dest = static_cast<u8*>(destination);
    u32 total = 0;
    for (;;)
    {
        u32 amount = std::min<u32>(u32(io->CurBufUsed), size);
        if (amount)
        {
            size -= amount;
            total += amount;
            state.BufferPosition += amount;
            const u32 toEnd = static_cast<u32>(state.BufferEnd - state.ReadPointer);
            if (toEnd <= amount)
            {
                std::memcpy(dest, state.ReadPointer, toEnd);
                dest += toEnd;
                amount -= toEnd;
                state.ReadPointer = state.Buffer;
                AtomicAdd(io->CurBufUsed, 0u - toEnd);
                AtomicAdd(state.FreeBytes, toEnd);
            }
            if (amount)
            {
                std::memcpy(dest, state.ReadPointer, amount);
                dest += amount;
                state.ReadPointer += amount;
                AtomicAdd(io->CurBufUsed, 0u - amount);
                AtomicAdd(state.FreeBytes, amount);
            }
        }
        if (size == 0)
        {
            io->ForegroundTime = io->ForegroundTime + (BinkTimerRead() - start);
            break;
        }
        // look once more after the background read has ended
        if (!suspended)
        {
            suspended = true;
            Suspend(io);
            continue;
        }
        const u32 readStart = BinkTimerRead();
        u32 read = 0;
        Xdk::ReadFile(state.File, dest, size, &read, nullptr);
        if (read < size)
            io->ReadError = 1;
        total += read;
        state.FilePosition += read;
        state.BufferPosition += read;
        io->BytesRead = io->BytesRead + read;
        if (state.Simulate)
            SimulateRead(io, read, readStart);
        const u32 end = BinkTimerRead();
        io->TotalTime = io->TotalTime + (end - readStart);
        io->ForegroundTime = io->ForegroundTime + (end - start);
        break;
    }

    io->CurBufSize = std::min<u32>(state.FileSize - state.BufferPosition, u32(io->BufSize));
    if (io->CurBufUsed + kReadBlock > io->CurBufSize)
        io->CurBufSize = io->CurBufUsed;
    if (suspended)
        Resume(io);
    SwapWords(destination, total);
    return total;
}

// 82af0c98: whole blocks, two at least, and room to align them
u32 GetBufferSize(BINKIO* io, u32 size)
{
    return std::max(((size + kReadBlock - 1) & ~(kReadBlock - 1)) + kBufferAlignment, 2 * kReadBlock + kBufferAlignment);
}

// 82af0cc0
void SetInfo(BINKIO* io, void* buffer, u32 size, u32 fileSize, u32 simulate)
{
    FileState& state = State(io);
    Suspend(io);
    size &= ~(kReadBlock - 1);
    state.Buffer = reinterpret_cast<u8*>((reinterpret_cast<uintptr_t>(buffer) + kBufferAlignment - 1) & ~static_cast<uintptr_t>(kBufferAlignment - 1));
    state.ReadPointer = state.Buffer;
    state.WritePointer = state.Buffer;
    state.BufferEnd = state.Buffer + size;
    io->BufSize = size;
    state.FreeBytes = size;
    io->CurBufUsed = 0;
    state.FileSize = fileSize;
    state.Simulate = simulate;
    Resume(io);
}

// 82af0d50
void Close(BINKIO* io)
{
    Suspend(io);
    if (!State(io).KeepOpen)
        Xdk::CloseHandle(State(io).File);
    Resume(io);
}

// 82af0db8: reads one more block; -1 while another thread reads
u32 Idle(BINKIO* io)
{
    FileState& state = State(io);
    const u32 working = io->Working;
    if (io->ReadError || state.Paused)
        return 0;
    if (!io->try_suspend_callback || !io->try_suspend_callback(io))
    {
        if (io->idle_on_callback)
            io->idle_on_callback(io);
        return 0xffffffff;
    }
    u32 read = 0;
    const u32 left = state.FileSize - state.FilePosition;
    if (state.FreeBytes < kReadBlock || left == 0)
    {
        io->CurBufSize = io->CurBufUsed;
    }
    else
    {
        u32 amount = std::min(left, kReadBlock);
        const u32 start = BinkTimerRead();
        // the first read after a seek ends at a block of the file, so the later ones start at one
        u32 skip = state.FilePosition & (kReadBlock - 1);
        if (skip > amount || amount == left)
            skip = 0;
        state.ReadPointer += skip;
        amount -= skip;
        io->DoingARead = 1;
        Xdk::ReadFile(state.File, state.WritePointer + skip, amount, &read, nullptr);
        io->DoingARead = 0;
        if (read < amount)
            io->ReadError = 1;
        if (read != 0)
        {
            io->BytesRead = io->BytesRead + read;
            state.FilePosition += read;
            state.WritePointer += kReadBlock;
            if (state.WritePointer >= state.BufferEnd)
                state.WritePointer = state.Buffer;
            AtomicAdd(state.FreeBytes, 0u - read);
            AtomicAdd(io->CurBufUsed, read);
            if (io->CurBufUsed > io->BufHighUsed)
                io->BufHighUsed = io->CurBufUsed;
            if (state.Simulate)
                SimulateRead(io, read, start);
            const u32 elapsed = BinkTimerRead() - start;
            io->TotalTime = io->TotalTime + elapsed;
            if (working || io->Working)
                io->ThreadTime = io->ThreadTime + elapsed;
            else
                io->IdleTime = io->IdleTime + elapsed;
        }
    }
    Resume(io);
    return read;
}

// 82af1020: bit 0 pauses the background reads and bit 1 resumes them, the top bit waits for it
s32 BGControl(BINKIO* io, u32 control)
{
    FileState& state = State(io);
    const bool wait = (control & 0x80000000) != 0;
    if (control & 1)
    {
        if (state.Paused == 0)
            state.Paused = 1;
        if (wait)
        {
            Suspend(io);
            Resume(io);
        }
    }
    else if (control & 2)
    {
        if (state.Paused == 1)
            state.Paused = 0;
        if (wait)
            Idle(io);
    }
    return static_cast<s32>(state.Paused);
}
}  // namespace

// 82af10e0
s32 BinkFileOpen(BINKIO* io, const char* name, u32 flags)
{
    constexpr u32 kFileHandle = 0x800000;  // the name is an open file
    constexpr u32 kGenericRead = 0x80000000;
    constexpr u32 kOpenExisting = 3;
    constexpr u32 kAttributes = 0x8000080;  // normal, sequential scan
    void* const invalid = reinterpret_cast<void*>(static_cast<intptr_t>(-1));

    std::memset(static_cast<void*>(io), 0, offsetof(BINKIO, ThreadPass));
    FileState& state = State(io);
    if (flags & kFileHandle)
    {
        state.File = const_cast<char*>(name);
        state.KeepOpen = 1;
        state.StartOffset = Xdk::SetFilePointer(state.File, 0, nullptr, 1);
    }
    else
    {
        state.File = Xdk::CreateFileA(name, kGenericRead, 1, nullptr, kOpenExisting, kAttributes, nullptr);
        if (state.File == invalid)
            return 0;
    }
    io->ReadHeader = ReadHeader;
    io->GetBufferSize = GetBufferSize;
    io->ReadFrame = ReadFrame;
    io->SetInfo = SetInfo;
    io->Idle = Idle;
    io->Close = Close;
    io->BGControl = BGControl;
    return 1;
}
