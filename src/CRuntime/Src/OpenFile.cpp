// opens the files of the c library.
#include "OpenFile.h"

#include <cerrno>

namespace crt {

static s32 GetCommonMode() { return CommonMode; }

// 8294fcf8: reads the mode, "r+b" and the like
FStream* OpenStream(const char* name, const char* mode, s32 share, FStream* stream)
{
    u32 open = 0;
    u32 flags = GetCommonMode();
    while (*mode == ' ')
        mode++;
    switch (*mode) {
    case 'r': open = O_ReadOnly; flags |= S_Read; break;
    case 'w': open = O_WriteOnly | O_Create | O_Truncate; flags |= S_Write; break;
    case 'a': open = O_WriteOnly | O_Create | O_Append; flags |= S_Write; break;
    default: errno = EINVAL; return nullptr;
    }

    bool hasCommit = false;
    bool hasScan = false;
    // each option counts once, the second one ends the list
    for (bool isOption = true; isOption && *++mode;) {
        switch (*mode) {
        case ' ': break;
        case '+':
            isOption = !(open & O_ReadWrite);
            if (isOption) {
                open = (open & ~O_WriteOnly) | O_ReadWrite;
                flags = (flags & ~(S_Read | S_Write)) | S_ReadWrite;
            }
            break;
        case 'b':
            isOption = !(open & (O_Text | O_Binary));
            open |= isOption ? O_Binary : 0;
            break;
        case 't':
            isOption = !(open & (O_Text | O_Binary));
            open |= isOption ? O_Text : 0;
            break;
        case 'c':
            isOption = !hasCommit;
            hasCommit = true;
            flags |= isOption ? S_Commit : 0;
            break;
        case 'n':
            isOption = !hasCommit;
            hasCommit = true;
            flags &= isOption ? ~S_Commit : ~0u;
            break;
        case 'S':
            isOption = !hasScan;
            hasScan = true;
            open |= isOption ? O_Sequential : 0;
            break;
        case 'R':
            isOption = !hasScan;
            hasScan = true;
            open |= isOption ? O_Random : 0;
            break;
        case 'T':
            isOption = !(open & O_ShortLived);
            open |= O_ShortLived;
            break;
        case 'D':
            isOption = !(open & O_Temporary);
            open |= O_Temporary;
            break;
        case 'N': open |= O_NoInherit; break;
        default: errno = EINVAL; return nullptr;
        }
        if (!isOption)
            break;
    }
    while (*mode == ' ')
        mode++;
    if (*mode) {
        errno = EINVAL;
        return nullptr;
    }

    constexpr s32 readAndWrite = 0x180;
    s32 file;
    if (OpenDescriptor(file, name, open, share, readAndWrite))
        return nullptr;
    NumOpenedStreams++;
    stream->Flags = flags;
    stream->Count = 0;
    stream->Position = nullptr;
    stream->Base = nullptr;
    stream->TemporaryName = nullptr;
    stream->File = file;
    return stream;
}

// 8294f1e8. 8294f320 and 8294f340: the stream is unlocked however it ends
FStream* OpenShared(const char* name, const char* mode, s32 share)
{
    if (!name || !mode || !*mode) {
        errno = EINVAL;
        return nullptr;
    }
    FStream* const stream = GetFreeStream();
    if (!stream) {
        errno = EMFILE;
        return nullptr;
    }
    const FStreamLock lock(stream);
    if (!*name) {
        errno = EINVAL;
        return nullptr;
    }
    return OpenStream(name, mode, share, stream);
}
// 8294f378
FStream* Open(const char* name, const char* mode)
{
    constexpr s32 shareAll = 0x40;
    return OpenShared(name, mode, shareAll);
}

}
