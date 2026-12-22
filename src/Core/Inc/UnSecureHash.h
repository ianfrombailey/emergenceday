// SHA-1, and the check of the packed settings against it.
#pragma once

#include "UnFile.h"
#include "UnMap.h"

class FSHA1 {
public:
    static constexpr INT DigestSize = 20;

    void Update(const BYTE* data, DWORD length); // 8232d9c8
    void Final(BYTE digest[DigestSize]);         // 8232daa8

private:
    void Transform(const BYTE block[64]); // 8232c0e0

    DWORD State[5] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0 };
    QWORD Bits = 0;
    BYTE Buffer[64] = {};
};

// work for another thread. the offsets are those in the vtable.
class FQueuedWork {
public:
    virtual ~FQueuedWork() = default; // 0x00
    virtual void DoWork() = 0;        // 0x04
    virtual void Abandon() {}         // 0x08
    virtual void Dispose() = 0;       // 0x0c, after the work
};

class FQueuedThreadPool {
public:
    virtual ~FQueuedThreadPool() = default;
    virtual void AddQueuedWork(FQueuedWork* work) = 0; // 0x0c
};
extern FQueuedThreadPool* GThreadPool; // 82bfa360

// the known hashes by file name, 20 bytes each
extern TMap<FString, const BYTE*> GFileSHAHashes; // 82bbe740
// reads them from the program: a name of 8 bit characters, then the hash. the data has to stay. (8245d150)
void appReadFileHashes();

// compares data with a hash and shows the dirty disc message when it is wrong (0x3c bytes, 8212ff24)
class FAsyncSHAVerify : public FQueuedWork {
public:
    FAsyncSHAVerify(void* data, INT size, UBOOL freeData, const TCHAR* name, UBOOL unknownIsError)
        : Data(data), Size(size), Name(name), UnknownIsError(unknownIsError), FreeData(freeData)
    {
    }
    void DoWork() override;                  // 825883b0
    void Dispose() override { delete this; } // 825882c0, once no one waits for it

private:
    void* Data;           // 0x0c
    INT Size;             // 0x10
    BYTE Hash[20] = {};   // 0x14
    FString Name;         // 0x28
    UBOOL UnknownIsError; // 0x34
    UBOOL FreeData;       // 0x38
};

// a memory reader that checks its data when it is done (0x88 bytes, 82110988)
class FBufferReaderWithSHA : public FMemoryReader {
public:
    FBufferReaderWithSHA(void* data, INT size, UBOOL freeData, const TCHAR* name, UBOOL unknownIsError = 0)
        : FMemoryReader(static_cast<const BYTE*>(data), size, name), Data(data), FreeData(freeData), UnknownIsError(unknownIsError)
    {
    }
    ~FBufferReaderWithSHA() override { CloseBuffer(); } // 824910a0
    UBOOL Close() override { return CloseBuffer(); }

private:
    UBOOL CloseBuffer(); // 824912f8

    void* Data;
    UBOOL FreeData;
    UBOOL UnknownIsError;
};
