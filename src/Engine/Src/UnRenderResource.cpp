#include "UnRenderingThread.h"
#include "UnMisc.h"
#include "UnVertexFactory.h"

#include <mutex>

UBOOL GIsThreadedRendering;
UBOOL GIsRHIInitialized;

static FRenderResource* GResourceList; // 82c0eca4
static std::mutex GResourceListLock;   // two threads record draws, and a shader is made at its first

void FRenderResource::Init()
{
    if (bInitialized)
        return;
    {
        const std::lock_guard<std::mutex> guard(GResourceListLock);
        if (GResourceList)
            GResourceList->PrevLink = &Next;
        Next = GResourceList;
        PrevLink = &GResourceList;
        GResourceList = this;
    }
    if (GIsRHIInitialized) {
        InitDynamicRHI();
        InitRHI();
    }
    __atomic_store_n(&bInitialized, 1, __ATOMIC_RELEASE);
}

void FRenderResource::Release()
{
    if (!bInitialized)
        return;
    if (GIsRHIInitialized) {
        ReleaseDynamicRHI();
        ReleaseRHI();
    }
    {
        const std::lock_guard<std::mutex> guard(GResourceListLock);
        if (Next)
            Next->PrevLink = PrevLink;
        if (PrevLink)
            *PrevLink = Next;
        Next = nullptr;
        PrevLink = nullptr;
    }
    bInitialized = 0;
}

FString FRenderResource::GetFriendlyName() const { return TEXT("undefined"); }

// 8257a510: for a change that needs the device's objects again
void FRenderResource::UpdateRHI()
{
    if (!bInitialized || !GIsRHIInitialized)
        return;
    ReleaseRHI();
    ReleaseDynamicRHI();
    InitDynamicRHI();
    InitRHI();
}

// a part of 824a4d48
void FRenderResource::InitAllRHI()
{
    for (FRenderResource* resource = GResourceList; resource; resource = resource->Next)
        resource->InitDynamicRHI();
    for (FRenderResource* resource = GResourceList; resource; resource = resource->Next)
        resource->InitRHI();
}

template <void (FRenderResource::*Call)()>
struct TResourceCommand : FRenderCommand {
    FRenderResource* Resource;
    const TCHAR* Name;
    TResourceCommand(FRenderResource* resource, const TCHAR* name) : Resource(resource), Name(name) {}
    DWORD Execute() override
    {
        (Resource->*Call)();
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return Name; }
};
template <void (FRenderResource::*Call)()>
static void RunOnRenderThread(FRenderResource* resource, const TCHAR* name)
{
    if (GIsThreadedRendering)
        EnqueueRenderCommand<TResourceCommand<Call>>(resource, name);
    else
        (resource->*Call)();
}
void BeginInitResource(FRenderResource* resource) { RunOnRenderThread<&FRenderResource::Init>(resource, TEXT("InitCommand")); }
void BeginUpdateResource(FRenderResource* resource) { RunOnRenderThread<&FRenderResource::UpdateRHI>(resource, TEXT("UpdateCommand")); }
void BeginReleaseResource(FRenderResource* resource) { RunOnRenderThread<&FRenderResource::Release>(resource, TEXT("ReleaseCommand")); }
void ReleaseResourceAndFlush(FRenderResource* resource)
{
    BeginReleaseResource(resource);
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
}

void FVertexBuffer::ReleaseRHI()
{
    if (VertexBufferRHI)
        SetBufferRHI(VertexBufferRHI, nullptr);
}

void FIndexBuffer::ReleaseRHI()
{
    if (IndexBufferRHI)
        SetBufferRHI(IndexBufferRHI, nullptr);
}

struct FFenceCommand : FRenderCommand {
    INT* Fence;
    explicit FFenceCommand(INT* fence) : Fence(fence) {}
    DWORD Execute() override // 82445360
    {
        __atomic_fetch_sub(Fence, 1, __ATOMIC_SEQ_CST);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("FenceCommand"); }
};
void BeginFence(INT& fence)
{
    __atomic_fetch_add(&fence, 1, __ATOMIC_SEQ_CST);
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FFenceCommand>(&fence);
    else
        __atomic_fetch_sub(&fence, 1, __ATOMIC_SEQ_CST);
}
void WaitForFence(INT& fence, DWORD pending)
{
    while (static_cast<DWORD>(__atomic_load_n(&fence, __ATOMIC_SEQ_CST)) > pending)
        appSleep(0);
}

FPendingCleanupObjects* GPendingCleanupObjects;
FPendingCleanupObjects::~FPendingCleanupObjects()
{
    for (INT i = 0; i < Num(); i++)
        (*this)(i)->FinishCleanup();
}
void BeginCleanup(FDeferredCleanupInterface* object)
{
    if (!GIsThreadedRendering) {
        object->FinishCleanup();
        return;
    }
    if (!GPendingCleanupObjects)
        GPendingCleanupObjects = new FPendingCleanupObjects;
    GPendingCleanupObjects->AddItem(object);
}

FRingBuffer GRenderCommandBuffer(256 * 1024);

FRingBuffer::FRingBuffer(INT size)
    : Data(static_cast<BYTE*>(::operator new(size, std::align_val_t(CommandAlignment)))), DataEnd(Data + size), WritePointer(Data), EndPointer(DataEnd), bIsWriting(0), ReadPointer(Data)
{
}
FRingBuffer::~FRingBuffer() { ::operator delete(Data, std::align_val_t(CommandAlignment)); }

FRenderCommand* FRingBuffer::BeginRead()
{
    BYTE* const write = WritePointer;
    BYTE* const end = EndPointer;
    // the writer went back to the start and all that lay before the end is done
    if (write <= end && ReadPointer == end) {
        if (end <= write)
            return nullptr;
        ReadPointer = Data;
    }
    return ReadPointer == write ? nullptr : reinterpret_cast<FRenderCommand*>(ReadPointer.load());
}

FRingBuffer::AllocationContext::AllocationContext(FRingBuffer& buffer, INT size) : Buffer(&buffer), Size(RoomOf(size))
{
    buffer.bIsWriting = 1;
    for (;;) {
        BYTE* read = buffer.ReadPointer;
        BYTE* write = buffer.WritePointer;
        // the writer may not catch up with the reader from behind
        if (write < read && write + Size >= read) {
            appSleep(0);
            continue;
        }
        if (write + Size <= buffer.DataEnd) {
            Allocation = write;
            return;
        }
        if (read != buffer.Data) {
            buffer.EndPointer = write;
            buffer.WritePointer = buffer.Data;
        } else {
            appSleep(0);
        }
    }
}
void FRingBuffer::AllocationContext::Commit()
{
    if (!Buffer)
        return;
    Buffer->WritePointer = Buffer->WritePointer + Size;
    Buffer->bIsWriting = 0;
    Buffer = nullptr;
}
