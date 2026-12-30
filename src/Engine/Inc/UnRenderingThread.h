// what the game thread hands to the render thread.
#pragma once

#include <atomic>
#include <new>
#include "UnRenderResource.h"

// something for the render thread to do. it lies in the ring buffer, Execute gives the bytes it takes.
class FRenderCommand {
public:
    virtual ~FRenderCommand() = default;           // 0x00
    virtual DWORD Execute() = 0;                   // 0x04
    virtual const TCHAR* DescribeCommand() const = 0; // 0x08
};

// one thread writes, one reads
class FRingBuffer {
public:
    explicit FRingBuffer(INT size);
    ~FRingBuffer();

    // room for a command. waits until the reader has made it.
    class AllocationContext {
    public:
        AllocationContext(FRingBuffer& buffer, INT size); // 8221cba8
        ~AllocationContext() { Commit(); }
        void* GetAllocation() const { return Allocation; }
        void Commit();

    private:
        FRingBuffer* Buffer; // 0x00, null once it was handed over
        BYTE* Allocation;    // 0x04
        INT Size;            // 0x08
    };

    // the next command, null when there is none. its room is free again after FinishRead.
    FRenderCommand* BeginRead();
    void FinishRead(INT size) { ReadPointer = ReadPointer + RoomOf(size); }

private:
    // some commands hold matrices, which lie on 16 bytes
    static constexpr INT CommandAlignment = 16;
    static constexpr INT RoomOf(INT size) { return (size + CommandAlignment - 1) & ~(CommandAlignment - 1); }

    BYTE* Data;                      // 0x00
    BYTE* DataEnd;                   // 0x04
    std::atomic<BYTE*> WritePointer; // 0x08
    std::atomic<BYTE*> EndPointer;   // 0x0c, where the data ended when the writer went back to the start
    UBOOL bIsWriting;                // 0x10
    std::atomic<BYTE*> ReadPointer;  // 0x14
};

void StartRenderingThread(); // 82445050
void StopRenderingThread();  // 82445138
UBOOL IsInRenderingThread();
void FlushRenderingCommands();
// only one thread at a time may draw. the render thread gives the device away while drawing is suspended.
void AcquireThreadOwnership(); // 8254ffd0
void ReleaseThreadOwnership(); // 8254ff18

extern FRingBuffer GRenderCommandBuffer; // 82c0cb24

template <class T, class... A>
void EnqueueRenderCommand(A... arguments)
{
    FRingBuffer::AllocationContext context(GRenderCommandBuffer, sizeof(T));
    new (context.GetAllocation()) T(arguments...);
}
