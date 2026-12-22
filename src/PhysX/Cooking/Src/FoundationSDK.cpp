#include "FoundationSDK.h"
#include "IceCore.h"
#include "RemoteDebugger.h"

#include <cstdio>
#include <cstdlib>
#include <new>

NxUserAllocator* GNxAllocator;
NxRemoteDebugger* GNxRemoteDebugger;
FoundationSDK* GNxFoundation;

namespace
{
// 82bb4d04, used when the user gives no allocator.
class DefaultAllocator final : public NxUserAllocator
{
public:
    void* mallocDEBUG(size_t, const char*, int) override { return nullptr; }                   // 828f8798
    void* mallocDEBUG(size_t, const char*, int, const char*, int) override { return nullptr; } // 828f8798
    void* malloc(size_t size, int) override { return std::malloc(size); }                      // 828fc330
    void* malloc(size_t size) override { return std::malloc(size); }                           // 828fc330
    void* realloc(void* memory, size_t size) override { return std::realloc(memory, size); }   // 828fbeb8
    void free(void* memory) override { std::free(memory); }                                    // 828fbec8
};

DefaultAllocator GDefaultAllocator;
}

FoundationUserArray::~FoundationUserArray()
{
    if (First)
        GNxAllocator->free(First);
}

// 829059a8
void FoundationUserArray::Remove(void* user)
{
    const u32 count = GetCount();
    for (u32 i = 0; i < count; ++i)
    {
        if (First[i] != user)
            continue;
        if (i < count - 1)
            First[i] = First[count - 1];
        --Last;
        if (Last == First)
            OnEvent(LAST_USER_GONE);
        return;
    }
}

// 82905a50
void FoundationUserArray::Add(void* user)
{
    if (End <= Last)
    {
        const u32 count = GetCount();
        const u32 capacity = (count + 1) * 2;
        void** users = static_cast<void**>(GNxAllocator->malloc(capacity * sizeof(void*), 0x10e));
        for (u32 i = 0; i < count; ++i)
            users[i] = First[i];
        if (First)
            GNxAllocator->free(First);
        First = users;
        Last = users + count;
        End = users + capacity;
    }
    *Last++ = user;
}

// 828fc058
FoundationSDK::FoundationSDK()
{
    void* memory = GNxAllocator->malloc(sizeof(::RemoteDebugger), 0x72);
    RemoteDebugger = memory ? new (memory)::RemoteDebugger : nullptr;
    GNxRemoteDebugger = RemoteDebugger;
}

// 828fbf20
FoundationSDK::~FoundationSDK()
{
    if (RemoteDebugger)
    {
        RemoteDebugger->~NxRemoteDebugger();
        GNxAllocator->free(RemoteDebugger);
    }
    GNxRemoteDebugger = nullptr;
}

// 828fc1f8
FoundationSDK* FoundationSDK::Create(u32 version, NxUserOutputStream* stream, NxUserAllocator* allocator)
{
    if (version != NX_FOUNDATION_SDK_VERSION)
        return nullptr;
    if (!GNxFoundation)
    {
        GNxAllocator = allocator ? allocator : &GDefaultAllocator;
        void* memory = GNxAllocator->malloc(sizeof(FoundationSDK), 0x1d);
        GNxFoundation = memory ? new (memory) FoundationSDK : nullptr;
    }
    GNxFoundation->setErrorStream(stream);
    GNxFoundation->Referenced = true;
    ++GNxFoundation->References;
    return GNxFoundation;
}

void FoundationSDK::Destroy()
{
    if (GNxFoundation)
    {
        GNxFoundation->~FoundationSDK();
        GNxAllocator->free(GNxFoundation);
    }
    GNxFoundation = nullptr;
}

// 828fbc28
void FoundationSDK::release()
{
    if (--References != 0)
        return;
    Referenced = false;
    if (GetCount() == 0)
        Destroy();
}

// 828fbcb8
void FoundationSDK::OnEvent(int event)
{
    if (event == LAST_USER_GONE && !Referenced)
        Destroy();
}

// 828fbd20
NxErrorCode FoundationSDK::getLastError()
{
    const NxErrorCode error = LastError;
    LastError = NXE_NO_ERROR;
    return error;
}

// 828fbd38
NxErrorCode FoundationSDK::getFirstError()
{
    const NxErrorCode error = FirstError;
    FirstError = NXE_NO_ERROR;
    return error;
}

// 828fbd50
bool FoundationSDK::ReportError(NxErrorCode code, const char* file, int line, bool* ignore, const char* format, va_list args)
{
    LastError = code;
    if (FirstError == NXE_NO_ERROR)
        FirstError = code;
    if (!ErrorStream)
        return false;

    if (code == NXE_ASSERTION)
    {
        const NxAssertResponse response = ErrorStream->reportAssertViolation(format, file, line);
        if (response == NX_AR_IGNORE)
            *ignore = true;
        return response == NX_AR_BREAKPOINT;
    }

    // the console hands its stack buffer to realloc for a long text and never frees the result.
    char shortText[0xa0];
    char* longText = nullptr;
    char* text = shortText;
    int size = sizeof(shortText);
    va_list copy;
    va_copy(copy, args);
    int length = std::vsnprintf(text, size, format, copy);
    va_end(copy);
    while ((length < 0 || length >= size) && size < 1000000)
    {
        size *= 2;
        text = longText = static_cast<char*>(GNxAllocator->realloc(longText, size + 1));
        va_copy(copy, args);
        length = std::vsnprintf(text, size, format, copy);
        va_end(copy);
    }

    if (code == NXE_DB_PRINT)
        ErrorStream->print(text);
    else
        ErrorStream->reportError(code, text, file, line);
    if (longText)
        GNxAllocator->free(longText);
    return false;
}

// 828fb148
void NxReportError(NxErrorCode code, const char* file, int line, bool* ignore, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    if (GNxFoundation)
        GNxFoundation->ReportError(code, file, line, ignore, format, args);
    va_end(args);
}
