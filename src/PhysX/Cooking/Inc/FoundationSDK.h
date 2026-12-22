// the foundation object behind the sdk and the cooking library: error stream, allocator and remote debugger.
#pragma once

#include "NxFoundation.h"

#include <cstdarg>

// the objects that keep the foundation alive.
class FoundationUserArray
{
public:
    static constexpr int LAST_USER_GONE = 2;

    FoundationUserArray() = default;
    FoundationUserArray(const FoundationUserArray&) = delete;
    FoundationUserArray& operator=(const FoundationUserArray&) = delete;
    virtual ~FoundationUserArray();
    virtual void OnEvent(int event) = 0;

    u32 GetCount() const { return static_cast<u32>(Last - First); }
    void Remove(void* user);
    void Add(void* user);

private:
    void** First = nullptr;
    void** Last = nullptr;
    void** End = nullptr;
};

class NxFoundationSDK
{
public:
    virtual void release() = 0;
    virtual void setErrorStream(NxUserOutputStream* stream) = 0;
    virtual NxUserOutputStream* getErrorStream() = 0;
    virtual NxErrorCode getLastError() = 0;
    virtual NxErrorCode getFirstError() = 0;
    virtual NxUserAllocator& getAllocator() = 0;
    virtual NxRemoteDebugger* getRemoteDebugger() = 0;

protected:
    virtual ~NxFoundationSDK() = default;
};

constexpr u32 NX_FOUNDATION_SDK_VERSION = 0x02050000;

class FoundationSDK final : public FoundationUserArray, public NxFoundationSDK
{
public:
    FoundationSDK();
    ~FoundationSDK() override;

    // null for an other version. the allocator only counts for the first caller, every call adds a reference.
    static FoundationSDK* Create(u32 version, NxUserOutputStream* stream, NxUserAllocator* allocator);

    void OnEvent(int event) override;
    void release() override;
    void setErrorStream(NxUserOutputStream* stream) override { ErrorStream = stream; }
    NxUserOutputStream* getErrorStream() override { return ErrorStream; }
    NxErrorCode getLastError() override;
    NxErrorCode getFirstError() override;
    NxUserAllocator& getAllocator() override { return *GNxAllocator; }
    NxRemoteDebugger* getRemoteDebugger() override { return RemoteDebugger; }

    // true when the user wants a breakpoint for an assertion.
    bool ReportError(NxErrorCode code, const char* file, int line, bool* ignore, const char* format, va_list args);

private:
    static void Destroy();

    NxUserOutputStream* ErrorStream = nullptr;
    NxRemoteDebugger* RemoteDebugger = nullptr;
    NxErrorCode FirstError = NXE_NO_ERROR;
    NxErrorCode LastError = NXE_NO_ERROR;
    int References = 0;
    bool Referenced = true;
};

extern FoundationSDK* GNxFoundation; // 82bd26e8
