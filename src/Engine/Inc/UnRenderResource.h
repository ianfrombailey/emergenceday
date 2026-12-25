// what the render thread owns: made when the device is there and made again after it was lost.
#pragma once

#include "EngineClasses.h"

extern UBOOL GIsThreadedRendering; // 82bfa380
extern UBOOL GIsRHIInitialized;    // 82bfa550

class FRenderResource {
public:
    virtual ~FRenderResource() {}

    virtual void InitDynamicRHI() {}          // 0x00
    virtual void ReleaseDynamicRHI() {}       // 0x04
    virtual void InitRHI() {}                 // 0x08
    virtual void ReleaseRHI() {}              // 0x0c
    virtual void Init();                      // 0x10, 8257a3a0
    virtual void Release();                   // 0x14, 8257a460
    virtual FString GetFriendlyName() const;  // 0x18, 823eba70
    void UpdateRHI();                         // 8257a510
    static void InitAllRHI(); // when the device is there: of all that were made before it

    FRenderResource* Next = nullptr;      // 0x08
    FRenderResource** PrevLink = nullptr; // 0x0c
    UBOOL bInitialized = 0;               // 0x10, one bit on the console
};

// these run the call on the render thread when there is one
void BeginInitResource(FRenderResource* resource);    // 8257a5a8
void BeginUpdateResource(FRenderResource* resource);  // 8257a6b0
void BeginReleaseResource(FRenderResource* resource); // 8257a7e8
// releases it and waits until that is done
void ReleaseResourceAndFlush(FRenderResource* resource); // 8257a8b8

// counts up until the render thread has come to this point. without a render thread that is at once.
void BeginFence(INT& fence); // 82445278
void WaitForFence(INT& fence, DWORD pending = 0); // 824453a0

// something the render thread may still use when the game lets go of it
class FDeferredCleanupInterface {
public:
    virtual void FinishCleanup() = 0; // 0x00

protected:
    ~FDeferredCleanupInterface() = default;
};
// what is to be cleaned up when the render thread is past it
struct FPendingCleanupObjects : TArray<FDeferredCleanupInterface*> {
    ~FPendingCleanupObjects(); // 822184a0
};
extern FPendingCleanupObjects* GPendingCleanupObjects; // 82bfa394
void BeginCleanup(FDeferredCleanupInterface* object);  // 82445500

class FVertexBuffer : public FRenderResource {
public:
    void* VertexBufferRHI = nullptr; // 0x14

    void ReleaseRHI() override; // 82456b10
};

class FIndexBuffer : public FRenderResource {
public:
    void* IndexBufferRHI = nullptr; // 0x14

#if defined(__vita__)
    // the vertex that the indices from firstIndex on count from
    virtual INT GetBaseVertex(INT firstIndex) const { return 0; }
#endif
    void ReleaseRHI() override; // 82456b10
};
