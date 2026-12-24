#pragma once

#include "ExceptionFrame.h"

namespace crt {

// 0x20 bytes
struct FStream {
    char* Position;      // 0x00
    s32 Count;           // 0x04
    char* Base;          // 0x08
    u32 Flags;           // 0x0c
    s32 File;            // 0x10
    s32 CharBuffer;      // 0x14
    s32 BufferSize;      // 0x18
    char* TemporaryName; // 0x1c
};
enum EStreamFlags : u32 { S_Read = 1, S_Write = 2, S_ReadWrite = 0x80, S_Commit = 0x4000 };
enum EOpenFlags : u32 {
    O_ReadOnly = 0, O_WriteOnly = 1, O_ReadWrite = 2, O_Append = 8, O_Random = 0x10, O_Sequential = 0x20, O_Temporary = 0x40,
    O_NoInherit = 0x80, O_Create = 0x100, O_Truncate = 0x200, O_ShortLived = 0x1000, O_Text = 0x4000, O_Binary = 0x8000,
};

extern s32 CommonMode;       // 82bca044
extern s32 NumOpenedStreams; // 82bc9e08

FStream* GetFreeStream();                                                           // 828e2288, locked
void UnlockStream(FStream* stream);                                                 // 828d1fa8
s32 OpenDescriptor(s32& file, const char* name, u32 flags, s32 share, s32 permissions); // 828e2260, not 0 when it did not work

struct FStreamLock {
    explicit FStreamLock(FStream* stream) : Stream(stream) {}
    FStreamLock(const FStreamLock&) = delete;
    ~FStreamLock() { UnlockStream(Stream); }
    FStream* Stream;
};

FStream* OpenStream(const char* name, const char* mode, s32 share, FStream* stream); // 8294fcf8
FStream* OpenShared(const char* name, const char* mode, s32 share);                  // 8294f1e8
FStream* Open(const char* name, const char* mode);                                   // 8294f378

}
