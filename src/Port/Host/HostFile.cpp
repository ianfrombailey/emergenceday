// files: the disc's in the game folder, the ones the game writes in the storage folder.
#include "HostFile.h"

#include <dirent.h>
#if !defined(__vita__)
#include <execinfo.h>
#endif
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>

#include "BinkXdk.h"
#include "HostObjects.h"
#include "PortApp.h"
#if defined(__vita__)
#include "PortDisc.h"
#endif
#include "UnFileManager.h"

namespace host {

namespace {
std::mutex GDriveMutex;
std::map<std::string, std::string>& Drives()
{
    static auto& drives = *new std::map<std::string, std::string>;
    return drives;
}

struct Place {
    std::string Disc; // empty for a drive that is not the disc
    std::string Storage;
};
Place Find(std::string path)
{
    std::replace(path.begin(), path.end(), '\\', '/');
    std::string drive = "D";
    if (const size_t colon = path.find(':'); colon != std::string::npos) {
        drive = path.substr(0, colon);
        path = path.substr(colon + 1);
    }
    while (!path.empty() && path[0] == '/')
        path.erase(0, 1);
    while (path.compare(0, 3, "../") == 0)
        path.erase(0, 3);
    if (strcasecmp(drive.c_str(), "D") == 0 || strcasecmp(drive.c_str(), "game") == 0)
        return {std::string(port::GameRoot()) + "/" + path, std::string(port::StoragePath()) + "/disc/" + path};
    const std::lock_guard<std::mutex> lock(GDriveMutex);
    const auto mounted = Drives().find(drive);
    return {"", (mounted != Drives().end() ? mounted->second : std::string(port::StoragePath()) + "/" + drive) + "/" + path};
}
#if defined(__vita__)
bool InImage(const std::string& path) { return path.compare(0, sizeof(port::disc::Root) - 1, port::disc::Root) == 0; }
std::string WithinImage(const std::string& path) { return path.substr(std::min(path.size(), sizeof(port::disc::Root))); }
#endif
bool Exists(const std::string& path)
{
#if defined(__vita__)
    if (port::disc::Place place; InImage(path))
        return port::disc::Find(WithinImage(path), place);
#endif
    struct stat info;
    return stat(path.c_str(), &info) == 0;
}
void MakeFolders(const std::string& path)
{
    for (size_t slash = path.find('/', 1); slash != std::string::npos; slash = path.find('/', slash + 1))
        mkdir(path.substr(0, slash).c_str(), 0755);
}
}

std::string Narrow(const TCHAR* text)
{
    std::string narrow;
    for (; *text; text++)
        narrow += static_cast<char>(*text);
    return narrow;
}
std::string PathToRead(const std::string& path)
{
    const Place place = Find(path);
    return place.Disc.empty() || Exists(place.Storage) ? place.Storage : place.Disc;
}
std::string PathToWrite(const std::string& path)
{
    const Place place = Find(path);
    MakeFolders(place.Storage);
    return place.Storage;
}
void MountDrive(const std::string& name, const std::string& folder)
{
    const std::lock_guard<std::mutex> lock(GDriveMutex);
    if (folder.empty())
        Drives().erase(name);
    else
        Drives()[name] = folder;
}

namespace {

struct File final : HandleObject {
    int Descriptor = -1;
#if defined(__vita__)
    port::disc::Place Image{}; // for a file in the disc's image, which has no descriptor
    off_t Position = 0;
    std::string Path; // a file on the card, and how it is opened again
    int Flags = 0;

    // a suspend takes the descriptor of a file on the card: it is opened again where it was. the card can refuse for a moment
    bool OpenAgain()
    {
        for (int attempt = 0; attempt < 20; attempt++) {
            if (attempt)
                usleep(100 * 1000);
            const int again = open(Path.c_str(), Flags);
            if (again < 0)
                continue;
            if (Descriptor >= 0)
                close(Descriptor);
            Descriptor = again;
            std::fprintf(stderr, "file: %s opened again at %d\n", Path.c_str(), static_cast<int>(Position));
            return lseek(Descriptor, Position, SEEK_SET) == Position;
        }
        return false;
    }
#endif
    ~File() override
    {
        if (Descriptor >= 0)
            close(Descriptor);
    }
};

void* OpenFile(const std::string& path, int flags)
{
#if defined(__vita__)
    if (InImage(path)) {
        port::disc::Place place;
        if (!port::disc::Find(WithinImage(path), place) || place.Folder) {
            SetLastError(ErrorFileNotFound);
            return nullptr;
        }
        File* const file = new File;
        file->Image = place;
        return static_cast<HandleObject*>(file);
    }
#endif
    const int descriptor = open(path.c_str(), flags, 0644);
    if (descriptor < 0) {
        SetLastError(ErrorFileNotFound);
        return nullptr;
    }
    File* const file = new File;
    file->Descriptor = descriptor;
#if defined(__vita__)
    file->Path = path;
    file->Flags = flags & ~(O_CREAT | O_EXCL | O_TRUNC);
#endif
    return static_cast<HandleObject*>(file);
}
DWORD ReadFrom(void* handle, void* data, DWORD bytes)
{
    File* const file = As<File>(handle);
    DWORD done = 0;
#if defined(__vita__)
    if (file && file->Path.empty()) {
        const off_t left = static_cast<off_t>(file->Image.Size) - file->Position;
        done = left > 0 ? static_cast<DWORD>(std::min<off_t>(left, bytes)) : 0;
        if (done && !port::disc::Read(file->Image.Offset + static_cast<uint64_t>(file->Position), data, done))
            done = 0;
        file->Position += done;
        return done;
    }
#endif
    [[maybe_unused]] bool triedAgain = false;
    while (file && done < bytes) {
        const ssize_t part = read(file->Descriptor, static_cast<char*>(data) + done, bytes - done);
#if defined(__vita__)
        if (part < 0 && !triedAgain) {
            triedAgain = true;
            if (file->OpenAgain())
                continue;
        }
        if (part > 0)
            file->Position += part;
#endif
        if (part <= 0)
            break;
        done += static_cast<DWORD>(part);
    }
    return done;
}
off_t SeekTo(void* handle, off_t position, int from)
{
    File* const file = As<File>(handle);
#if defined(__vita__)
    if (file && file->Path.empty()) {
        const off_t start = from == SEEK_SET ? 0 : from == SEEK_CUR ? file->Position : static_cast<off_t>(file->Image.Size);
        return start + position < 0 ? -1 : file->Position = start + position;
    }
    if (file) {
        off_t place = lseek(file->Descriptor, position, from);
        if (place < 0 && file->OpenAgain())
            place = lseek(file->Descriptor, position, from);
        return place < 0 ? -1 : file->Position = place;
    }
#endif
    return file ? lseek(file->Descriptor, position, from) : -1;
}
[[noreturn]] void EndOnBadDisc(const char* what)
{
    std::fprintf(stderr, "the disc could not be read: %s\n", what);
#if defined(__vita__)
    std::fprintf(stderr, "asked for by %p\n", __builtin_return_address(0));
#else
    // who wanted it
    void* frames[24];
    backtrace_symbols_fd(frames, backtrace(frames, 24), 2);
#endif
    port::FlushLogNow();
    port::ExitApp(1);
}
std::string GLastMissing;

// * for any text, ? for any letter, capitals or not
bool Matches(const char* pattern, const char* name)
{
    for (; *pattern != '*'; pattern++, name++) {
        if (!*pattern || !*name)
            return *pattern == *name;
        if (*pattern != '?' && std::tolower(static_cast<unsigned char>(*pattern)) != std::tolower(static_cast<unsigned char>(*name)))
            return false;
    }
    for (;; name++) {
        if (Matches(pattern + 1, name))
            return true;
        if (!*name)
            return false;
    }
}

}

}

using namespace host;

void* SystemFiles::OpenRead(const TCHAR* path)
{
    const std::string name = Narrow(path);
    void* const file = OpenFile(PathToRead(name), O_RDONLY);
    if (!file) {
        const std::lock_guard<std::mutex> lock(GDriveMutex);
        GLastMissing = name;
    }
    return file;
}
void* SystemFiles::OpenWrite(const TCHAR* path, ECreate how, UBOOL allowRead)
{
    const int access = allowRead ? O_RDWR : O_WRONLY;
    const int create = how == CREATE_New ? O_CREAT | O_EXCL : how == CREATE_Append ? O_CREAT : O_CREAT | O_TRUNC;
    return OpenFile(PathToWrite(Narrow(path)), access | create);
}
DWORD SystemFiles::Read(void* file, void* data, DWORD bytes) { return ReadFrom(file, data, bytes); }
UBOOL SystemFiles::Write(void* handle, const void* data, DWORD bytes)
{
    File* const file = As<File>(handle);
#if defined(__vita__)
    if (!file || file->Path.empty())
        return 0;
    ssize_t written = write(file->Descriptor, data, bytes);
    if (written < 0 && file->OpenAgain())
        written = write(file->Descriptor, data, bytes);
    if (written > 0)
        file->Position += written;
    return written == static_cast<ssize_t>(bytes);
#else
    return file && write(file->Descriptor, data, bytes) == static_cast<ssize_t>(bytes);
#endif
}
UBOOL SystemFiles::Seek(void* file, INT position) { return SeekTo(file, position, SEEK_SET) >= 0; }
INT SystemFiles::SeekEnd(void* file) { return static_cast<INT>(SeekTo(file, 0, SEEK_END)); }
INT SystemFiles::Size(void* handle)
{
    const File* const file = As<File>(handle);
    struct stat info;
#if defined(__vita__)
    if (file && file->Path.empty())
        return static_cast<INT>(file->Image.Size);
    if (file && fstat(file->Descriptor, &info) != 0)
        return stat(file->Path.c_str(), &info) == 0 ? static_cast<INT>(info.st_size) : -1;
#endif
    return file && fstat(file->Descriptor, &info) == 0 ? static_cast<INT>(info.st_size) : -1;
}
UBOOL SystemFiles::Close(void* file) { return Xdk::CloseHandle(file) != 0; }
UBOOL SystemFiles::IsReadOnly(const TCHAR* path)
{
    // the disc's files are covered by a written one, so none is read only
    static_cast<void>(path);
    return 0;
}
void SystemFiles::ClearReadOnly(const TCHAR*) {}
UBOOL SystemFiles::Delete(const TCHAR* path, UBOOL& notFound)
{
    const std::string name = PathToWrite(Narrow(path));
    notFound = !Exists(name);
    return unlink(name.c_str()) == 0;
}
UBOOL SystemFiles::Copy(const TCHAR* from, const TCHAR* to, UBOOL replace)
{
    void* const source = OpenRead(from);
    if (!source)
        return 0;
    void* const target = OpenWrite(to, replace ? CREATE_Always : CREATE_New, 0);
    UBOOL worked = target != nullptr;
    char block[0x4000];
    while (const DWORD bytes = worked ? Read(source, block, sizeof(block)) : 0)
        worked = Write(target, block, bytes);
    Close(source);
    if (target)
        Close(target);
    return worked;
}
UBOOL SystemFiles::Move(const TCHAR* from, const TCHAR* to)
{
    return rename(PathToRead(Narrow(from)).c_str(), PathToWrite(Narrow(to)).c_str()) == 0;
}
UBOOL SystemFiles::MakeDirectory(const TCHAR* path)
{
    const std::string name = PathToWrite(Narrow(path));
    return mkdir(name.c_str(), 0755) == 0 || Exists(name);
}
UBOOL SystemFiles::DeleteDirectory(const TCHAR* path, UBOOL& notFound)
{
    const std::string name = PathToWrite(Narrow(path));
    notFound = !Exists(name);
    return rmdir(name.c_str()) == 0;
}
void SystemFiles::Find(const TCHAR* wildcard, TArray<FFound>& found)
{
    std::string path = Narrow(wildcard);
    std::replace(path.begin(), path.end(), '\\', '/');
    const size_t slash = path.rfind('/');
    const std::string folder = slash == std::string::npos ? "" : path.substr(0, slash);
    std::string pattern = slash == std::string::npos ? path : path.substr(slash + 1);
    if (pattern == "*.*")
        pattern = "*";
    const Place place = host::Find(folder);
    std::map<std::string, FFound> names; // sorted, as on the disc, and each only once
    for (const std::string& where : {place.Storage, place.Disc}) {
#if defined(__vita__)
        if (InImage(where)) {
            port::disc::List(WithinImage(where), [&](const char* name, const port::disc::Place& file) {
                if (Matches(pattern.c_str(), name) && !names.count(name))
                    names[name] = {FString(std::u16string(name, name + std::strlen(name)).c_str()), file.Size, file.Folder};
            });
            continue;
        }
#endif
        DIR* const directory = where.empty() ? nullptr : opendir(where.c_str());
        if (!directory)
            continue;
        while (const dirent* const entry = readdir(directory)) {
            struct stat info;
            if (entry->d_name[0] == '.' || !Matches(pattern.c_str(), entry->d_name)
                || stat((where + "/" + entry->d_name).c_str(), &info) || names.count(entry->d_name))
                continue;
            std::u16string wide(entry->d_name, entry->d_name + std::strlen(entry->d_name));
            names[entry->d_name] = {FString(wide.c_str()), static_cast<DWORD>(info.st_size), S_ISDIR(info.st_mode)};
        }
        closedir(directory);
    }
    for (const auto& [name, file] : names)
        found.AddItem(file);
}

void ShowDirtyDisc() { EndOnBadDisc(GLastMissing.c_str()); }
void appShowDirtyDiscError() { EndOnBadDisc("a file does not have the right checksum"); }

namespace Xdk {

// bink's
void* CreateFileA(const char* path, u32, u32, void*, u32, u32, void*)
{
    void* const file = OpenFile(PathToRead(path), O_RDONLY);
    return file ? file : reinterpret_cast<void*>(~uintptr_t(0));
}
u32 ReadFile(void* file, void* buffer, u32 size, u32* read, void*)
{
    *read = ReadFrom(file, buffer, size);
    return 1;
}
u32 SetFilePointer(void* file, s32 distance, s32* distanceHigh, u32 method)
{
    const off_t offset = distanceHigh ? static_cast<off_t>(static_cast<s64>(*distanceHigh) << 32 | static_cast<u32>(distance)) : distance;
    return static_cast<u32>(SeekTo(file, offset, method == 0 ? SEEK_SET : method == 1 ? SEEK_CUR : SEEK_END));
}
void OutputDebugStringA(const char* text) { std::fputs(text, stderr); }

}
