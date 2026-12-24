// the foundation services the sdk uses: errors, memory and the remote debugger connection.
#pragma once

#include "NxMath.h"

enum NxErrorCode : int
{
    NXE_NO_ERROR = 0,
    NXE_INVALID_PARAMETER = 1,
    NXE_INVALID_OPERATION = 2,
    NXE_OUT_OF_MEMORY = 3,
    NXE_INTERNAL_ERROR = 4,
    NXE_ASSERTION = 107,
    NXE_DB_INFO = 205,
    NXE_DB_WARNING = 206,
    NXE_DB_PRINT = 208,
};

enum NxAssertResponse
{
    NX_AR_CONTINUE = 0,
    NX_AR_IGNORE = 1,
    NX_AR_BREAKPOINT = 2,
};

class NxUserOutputStream
{
public:
    virtual void reportError(NxErrorCode code, const char* message, const char* file, int line) = 0;
    virtual NxAssertResponse reportAssertViolation(const char* message, const char* file, int line) = 0;
    virtual void print(const char* message) = 0;

protected:
    ~NxUserOutputStream() = default;
};

// 828fb148: formats a message and hands it to the user's output stream. an assertion the user ignores sets *ignore.
void NxReportError(NxErrorCode code, const char* file, int line, bool* ignore, const char* format, ...);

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
    NX_DBG_OBJECTTYPE_ACTOR = 1,
    NX_DBG_OBJECTTYPE_PLANE = 2,
    NX_DBG_OBJECTTYPE_BOX = 3,
    NX_DBG_OBJECTTYPE_SPHERE = 4,
    NX_DBG_OBJECTTYPE_CAPSULE = 5,
    NX_DBG_OBJECTTYPE_MESH = 8,
    NX_DBG_OBJECTTYPE_WHEEL = 9,
    NX_DBG_OBJECTTYPE_JOINT = 10,
    NX_DBG_OBJECTTYPE_CONTACT = 11,
    NX_DBG_OBJECTTYPE_BOUNDS = 12,
};

enum NxRemoteDebuggerEventMask : u32
{
    NX_DBG_EVENTMASK_OBJECTS = 0x1,
    NX_DBG_EVENTMASK_BOUNDS = 0x2,
    NX_DBG_EVENTMASK_DYNAMICS = 0x2,    // the same bit carries velocities and the sleep state
    NX_DBG_EVENTMASK_OBJECT_DETAILS = 0x4,
    NX_DBG_EVENTMASK_JOINTS = 0x8,
    NX_DBG_EVENTMASK_JOINT_DETAILS = 0x10,
    NX_DBG_EVENTMASK_CONTACTS = 0x20,
    NX_DBG_EVENTMASK_TRIGGERS = 0x80,
    NX_DBG_EVENTMASK_PROFILE = 0x100,
};

class NxRemoteDebugger
{
public:
    virtual void connect(const char* host, unsigned int port, u32 eventMask) = 0;
    virtual void flush() = 0;
    virtual bool isConnected() = 0;
    virtual void frameBreak() = 0;
    virtual void createObject(void* object, NxRemoteDebuggerObjectType type, const char* className, u32 mask) = 0;
    virtual void removeObject(void* object, u32 mask) = 0;
    virtual void addChild(void* object, void* child, u32 mask) = 0;
    virtual void removeChild(void* object, void* child, u32 mask) = 0;
    virtual void writeParameter(const void* parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const bool& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const char* parameter, void* object, bool create, const char* name, u32 mask) = 0;
    // a block of memory that starts with its size in bytes.
    virtual void writeParameterBlock(const void* block, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const NxMat33& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const NxMat34& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const NxPlane& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const NxVec3& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const NxU32& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual void writeParameter(const NxReal& parameter, void* object, bool create, const char* name, u32 mask) = 0;
    virtual u32 getMask() = 0;
    virtual void* getPickedObject() = 0;
    virtual NxVec3 getPickPoint() = 0;
    virtual ~NxRemoteDebugger() = default;
};

// 82bd26e4 and the debugger that 82bd26e8 hands out.
extern NxUserAllocator* GNxAllocator;

// for the parts of a mesh: the quick loader has them all in one block.
struct NxAllocated
{
    static void* operator new(size_t size) { return GNxAllocator->malloc(size, 0); }
    static void* operator new(size_t, void* memory) { return memory; }
    static void operator delete(void* memory) { GNxAllocator->free(memory); }
};
extern NxRemoteDebugger* GNxRemoteDebugger;
