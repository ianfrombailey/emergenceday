// the foundation services the sdk uses: errors, memory and the remote debugger connection.
#pragma once

#include "NxMath.h"

enum NxErrorCode
{
    NXE_NO_ERROR = 0,
    NXE_INVALID_PARAMETER = 1,
    NXE_INVALID_OPERATION = 2,
    NXE_OUT_OF_MEMORY = 3,
    NXE_INTERNAL_ERROR = 4,
};

// 828fb148: formats a message and hands it to the user's output stream.
void NxReportError(NxErrorCode code, const char* file, int line, int unknown, const char* format, ...);

#define NX_SOURCE_FILE(path) "\\Projects\\EpicPhysX\\Epic\\2.5.1_57844\\novodex\\SDKs\\" path
#define NX_WRITE_LOCK_MESSAGE \
    "PhysicsSDK: %s: WriteLock is still acquired. Procedure call skipped to avoid a deadlock!"

class NxUserAllocator
{
public:
    virtual void* mallocDEBUG(size_t size, const char* file, int line) = 0;
    virtual void* mallocDEBUG(size_t size, const char* file, int line, const char* className, int type) = 0;
    virtual void* malloc(size_t size, int type) = 0;
    virtual void* malloc(size_t size) = 0;
    virtual void* realloc(void* memory, size_t size) = 0;
    virtual void free(void* memory) = 0;

protected:
    ~NxUserAllocator() = default;
};

enum NxRemoteDebuggerObjectType
{
    NX_DBG_OBJECTTYPE_GENERIC = 0,
    NX_DBG_OBJECTTYPE_JOINT = 10,
};

enum NxRemoteDebuggerEventMask : u32
{
    NX_DBG_EVENTMASK_JOINTS = 0x8,
    NX_DBG_EVENTMASK_JOINT_DETAILS = 0x10,
};

class NxRemoteDebugger
{
public:
    virtual void connect(const char* host, unsigned int port, u32 eventMask) = 0;
    virtual void disconnect() = 0;
    virtual bool isConnected() = 0;
    virtual void frameBreak() = 0;
    virtual void createObject(void* object, NxRemoteDebuggerObjectType type, const char* className, u32 mask) = 0;
    virtual void removeObject(void* object, u32 mask) = 0;
    virtual void addChild(void* object, void* child, u32 mask) = 0;
    virtual void removeChild(void* object, void* child, u32 mask) = 0;
    virtual void writeParameter(const void* parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const bool& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const char* parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const NxPlane& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const NxVec3& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const NxU32& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const NxReal& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual u32 getMask() = 0;

protected:
    ~NxRemoteDebugger() = default;
};

// 82bd26e4 and the debugger that 82bd26e8 hands out.
extern NxUserAllocator* GNxAllocator;
extern NxRemoteDebugger* GNxRemoteDebugger;
