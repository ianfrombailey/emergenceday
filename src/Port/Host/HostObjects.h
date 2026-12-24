// the objects behind the console's handles.
#pragma once

#include "Decomp.h"
#include "PortLock.h"

namespace host {

// one lock for the state of every object: a wait on several takes them all or none
port::Lock& WaitLock();

struct HandleObject {
    virtual ~HandleObject() = default;
    // with WaitLock() held. Take is called only when IsSignaled said yes
    virtual bool IsSignaled() const { return true; }
    virtual void Take() {}
    s32 References = 1;
};

// gives a signaled object to the threads that wait for it, with WaitLock() held
void WakeWaiters(HandleObject* object);
void Release(HandleObject* object);
template <class T>
T* As(void* handle)
{
    return handle && handle != reinterpret_cast<void*>(~uintptr_t(0)) ? dynamic_cast<T*>(static_cast<HandleObject*>(handle)) : nullptr;
}

u32 LastError();
void SetLastError(u32 error);
void SignalEvent(void* event);

enum : u32 {
    ErrorSuccess = 0,
    ErrorFileNotFound = 2,
    ErrorPathNotFound = 3,
    ErrorInvalidHandle = 6,
    ErrorNoMoreFiles = 18,
    ErrorInvalidParameter = 87,
    ErrorInsufficientBuffer = 122,
    ErrorAlreadyExists = 183,
    ErrorNoSuchUser = 1317,
};

}
