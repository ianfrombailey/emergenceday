#include "UnFileManager.h"

#include <algorithm>
#include <cstdio>
#include <memory>

#include "UnConfig.h"
#include "UnMisc.h"
#include "UnOutputDevice.h"

// 8245d088: the screen for a disc that cannot be read. it does not come back.
static void ShowDirtyDisc() { NOT_PORTED(0x8245d088); }

// ---- names

static FString FolderOf(const FString& name) // 8232ba18
{
    const INT slash = std::max(name.InStr(TEXT("\\"), 1), name.InStr(TEXT("/"), 1));
    return slash == -1 ? FString(TEXT("")) : name.Left(slash);
}

static FString ExtensionOf(const FString& name) // 8232b800
{
    const INT dot = name.InStr(TEXT("."), 1);
    return dot == -1 ? FString(TEXT("")) : name.Mid(dot + 1);
}

static FString BaseNameOf(const FString& name) // 8232b940
{
    const FString clean = appCleanFilename(name);
    const INT dot = clean.InStr(TEXT("."), 1);
    return dot == -1 ? clean : clean.Left(dot);
}

static FString JoinPath(const FString& folder, const TCHAR* name) // 821bca78
{
    if (folder.Len() && (*folder)[folder.Len() - 1] != '\\')
        return folder + TEXT("\\") + name;
    return folder + name;
}

static UBOOL IsDownloaded(const TCHAR* name) { return !appStrnicmp(name, TEXT("DLC"), 3); }

FString FFileManagerXenon::ConvertToXenonPath(const TCHAR* name)
{
    if (IsDownloaded(name))
        return name;
    // names start in the folder of the executable, "..\"
    if (*name == '.')
        name += 3;
    FString path = *name == '\\' ? TEXT("D:") : TEXT("D:\\");
    path += name;
    return path.Replace(TEXT("/"), TEXT("\\"));
}

// ---- reading

FArchiveFileReader::FArchiveFileReader(void* file, FOutputDevice* error, INT size)
    : File(file), Error(error), Size(size), Pos(0), BufferBase(0), BufferCount(0)
{
    ArIsLoading = 1;
    ArIsPersistent = 1;
}

FArchiveFileReader::~FArchiveFileReader() // 82483fb0
{
    if (File)
        FArchiveFileReader::Close();
}

void FArchiveFileReader::Failed(const TCHAR* format, INT count, INT wanted)
{
    ArIsError = 1;
    Error->Logf(format, count, wanted, TEXT(""));
    ShowDirtyDisc();
}

// 82484028: the buffer ends where a kilobyte of the file ends
void FArchiveFileReader::FillBuffer()
{
    if (BufferBase && BufferCount && BufferBase == Pos)
        return;
    BufferBase = Pos;
    BufferCount = std::min(1024 - (Pos & 1023), Size - Pos);
    const INT read = SystemFiles::Read(File, Buffer, BufferCount);
    if (read != BufferCount)
        Failed(TEXT("ReadFile failed: Count=%i BufferCount=%i Error=%s"), read, BufferCount);
}

// 82484208
void FArchiveFileReader::Serialize(void* data, INT length)
{
    BYTE* to = static_cast<BYTE*>(data);
    while (length > 0) {
        INT count = std::min(length, BufferBase + BufferCount - Pos);
        if (!count) {
            if (length >= 1024) {
                const INT read = SystemFiles::Read(File, to, length);
                if (read != length)
                    Failed(TEXT("ReadFile failed: Count=%i Length=%i Error=%s"), read, length);
                Pos += length;
                BufferBase += length;
                return;
            }
            FillBuffer();
            count = std::min(length, BufferBase + BufferCount - Pos);
            if (count <= 0) {
                ArIsError = 1;
                Error->Logf(TEXT("ReadFile beyond EOF %i+%i/%i"), Pos, length, Size);
            }
            if (ArIsError)
                return;
        }
        memcpy(to, Buffer + (Pos - BufferBase), count);
        Pos += count;
        length -= count;
        to += count;
    }
}

// 82484118
void FArchiveFileReader::Seek(INT position)
{
    if (!SystemFiles::Seek(File, position))
        ArIsError = 1, Error->Logf(TEXT("SetFilePointer Failed %i/%i: %i %s"), position, Size, Pos, TEXT("")), ShowDirtyDisc();
    Pos = position;
    BufferBase = position;
    BufferCount = 0;
}

// 824841b8
UBOOL FArchiveFileReader::Close()
{
    if (File)
        SystemFiles::Close(File);
    File = nullptr;
    return !ArIsError;
}

// ---- writing

FArchiveFileWriter::FArchiveFileWriter(void* file, FOutputDevice* error, INT pos) : File(file), Error(error), Pos(pos), BufferCount(0)
{
    ArIsSaving = 1;
    ArIsPersistent = 1;
}

FArchiveFileWriter::~FArchiveFileWriter() // 82484380
{
    if (File)
        FArchiveFileWriter::Close();
    File = nullptr;
}

// 82484570
void FArchiveFileWriter::Serialize(void* data, INT length)
{
    const BYTE* from = static_cast<const BYTE*>(data);
    Pos += length;
    for (INT room = sizeof(Buffer) - BufferCount; length > room; room = sizeof(Buffer) - BufferCount) {
        memcpy(Buffer + BufferCount, from, room);
        BufferCount += room;
        length -= room;
        from += room;
        Flush();
    }
    if (length) {
        memcpy(Buffer + BufferCount, from, length);
        BufferCount += length;
    }
}

// 82484628
void FArchiveFileWriter::Flush()
{
    if (BufferCount && !SystemFiles::Write(File, Buffer, BufferCount)) {
        ArIsError = 1;
        Error->Logf(*LocalizeError(TEXT("WriteFailed")));
    }
    BufferCount = 0;
}

// 82484400
void FArchiveFileWriter::Seek(INT position)
{
    Flush();
    if (!SystemFiles::Seek(File, position)) {
        ArIsError = 1;
        Error->Logf(*LocalizeError(TEXT("SeekFailed")));
    }
    Pos = position;
}

// 824844b8
UBOOL FArchiveFileWriter::Close()
{
    Flush();
    if (File && !SystemFiles::Close(File)) {
        ArIsError = 1;
        Error->Logf(*LocalizeError(TEXT("WriteFailed")));
    }
    File = nullptr;
    return !ArIsError;
}

// ---- without the system

// 8249cce8
DWORD FFileManagerGeneric::Copy(const TCHAR* to, const TCHAR* from, UBOOL replace, UBOOL evenIfReadOnly, UBOOL, void* shown)
{
    static struct : FOutputDevice {
        void Serialize(const TCHAR*, DWORD) override {}
    } quiet; // 82bbde00
    FCopyProgress* progress = static_cast<FCopyProgress*>(shown);
    if (progress && !progress->Poll(0.f))
        return COPY_Canceled;

    const FString source(from), target(to);
    std::unique_ptr<FArchive> reader(CreateFileReader(*source, 0, &quiet));
    if (!reader)
        return COPY_ReadFail;
    DWORD result = COPY_OK;
    const INT size = reader->TotalSize();
    std::unique_ptr<FArchive> writer(CreateFileWriter(*target,
        (replace ? 0 : FILEWRITE_NoReplaceExisting) | (evenIfReadOnly ? FILEWRITE_EvenIfReadOnly : 0), &quiet));
    if (!writer) {
        result = COPY_WriteFail;
    } else {
        constexpr INT Block = 0x8000;
        BYTE data[Block];
        INT shownPercent = 0;
        for (INT done = 0; done < size; done += Block) {
            const INT count = std::min(size - done, Block);
            reader->Serialize(data, count);
            if (reader->ArIsError) {
                result = COPY_ReadFail;
                break;
            }
            writer->Serialize(data, count);
            if (writer->ArIsError) {
                result = COPY_WriteFail;
                break;
            }
            // 32 bits, so this is only right for files up to 20 mb
            const INT percent = static_cast<INT>(static_cast<DWORD>(done / Block) * (100u * Block)) / size;
            if (progress && percent != shownPercent) {
                if (!progress->Poll(percent * 0.01f)) {
                    result = COPY_Canceled;
                    break;
                }
                shownPercent = percent;
            }
        }
        if (!writer->Close())
            result = COPY_WriteFail;
        writer.reset();
        if (result != COPY_OK)
            Delete(*target, 0, 0);
    }
    if (!reader->Close())
        result = COPY_ReadFail;
    if (progress && result == COPY_OK && !progress->Poll(1.f))
        result = COPY_Canceled;
    return result;
}

// 8249d150: makes every folder on the way
UBOOL FFileManagerGeneric::MakeDirectory(const TCHAR* path, UBOOL)
{
    TCHAR part[256] = {};
    INT length = 0, made = 0;
    for (;; path++) {
        if (*path == '\\' || !*path) {
            part[length] = 0;
            if (length && !IsDrive(part)) {
                if (!MakeDirectory(part, 0))
                    return 0;
                made++;
            }
        }
        if (!*path)
            return made != 0;
        part[length++] = *path;
    }
}

// 8249d238: with all that is inside
UBOOL FFileManagerGeneric::DeleteDirectory(const TCHAR* path, UBOOL requireExists, UBOOL)
{
    if (!appStrlen(path))
        return 1;
    const FString all = JoinPath(path, TEXT("*"));
    TArray<FString> found;
    FindFiles(found, *all, 1, 0);
    for (INT i = 0; i < found.Num(); i++)
        if (!Delete(*JoinPath(path, *found(i)), 1, 1))
            return 0;
    found.Empty();
    FindFiles(found, *all, 0, 1);
    for (INT i = 0; i < found.Num(); i++)
        if (!DeleteDirectory(*JoinPath(path, *found(i)), 1, 1))
            return 0;
    return DeleteDirectory(path, requireExists, 0);
}

// 8249daa8: the first of base0001.ext to base9999.ext after start that is free
UBOOL FFileManagerGeneric::FindAvailableFilename(const TCHAR* base, const TCHAR* extension, FString& name, INT start)
{
    FString text(base);
    const INT digits = text.Len();
    text += TEXT("0000.");
    text += extension;
    for (INT number = start + 1; number < 10000; number++) {
        for (INT i = 3, rest = number; i >= 0; i--, rest /= 10)
            text(digits + i) = '0' + rest % 10;
        if (GFileManager->FileSize(*text) == -1) {
            name = text;
            return 1;
        }
    }
    return 0;
}

// 8249d978: "", "C:", "\", "\\", "\\computer" and "\\computer\share"
UBOOL FFileManagerGeneric::IsDrive(const TCHAR* path)
{
    if (!*path)
        return 1;
    if (appToUpper(path[0]) != appToLower(path[0]) && path[1] == ':' && !path[2])
        return 1;
    if (!appStricmp(path, TEXT("\\")) || !appStricmp(path, TEXT("\\\\")))
        return 1;
    if (path[0] != '\\' || path[1] != '\\')
        return 0;
    const TCHAR* share = appStrstr(path + 2, TEXT("\\"));
    return !share || !appStrstr(share + 1, TEXT("\\"));
}

// ---- the console

// 824846f8: the table of contents has a line "size uncompressed-size sector name" for each file
void FFileManagerXenon::Init(UBOOL)
{
    std::lock_guard<std::recursive_mutex> lock(Mutex);
    void* file = SystemFiles::OpenRead(*ConvertToXenonPath(*(appGameDir() + TEXT("Xbox360TOC.txt"))));
    if (!file)
        ShowDirtyDisc();
    const DWORD size = SystemFiles::Size(file);
    // the original leaves the end of the text to chance
    std::unique_ptr<char[]> text(new char[size + 1]);
    if (SystemFiles::Read(file, text.get(), size) != size)
        ShowDirtyDisc();
    text[size] = 0;
    SystemFiles::Close(file);

    for (char* line = text.get(); *line;) {
        char* end = line;
        while (*end && *end != '\r' && *end != '\n')
            end++;
        const bool last = !*end;
        *end = 0;
        FTocEntry entry{};
        char name[1024];
        if (sscanf(line, "%d %d %d %1023s", &entry.Size, &entry.UncompressedSize, &entry.StartSector, name) == 4) {
            TCHAR wide[1024];
            std::copy(name, name + strlen(name) + 1, wide);
            Toc.Set(wide, entry);
        }
        line = end + !last;
    }
}

// 82484ab8
FArchive* FFileManagerXenon::CreateFileReader(const TCHAR* name, DWORD, FOutputDevice* error)
{
    void* file = SystemFiles::OpenRead(*ConvertToXenonPath(name));
    if (!file) {
        ShowDirtyDisc();
        return nullptr;
    }
    return new FArchiveFileReader(file, error, SystemFiles::Size(file));
}

// 82484c00
FArchive* FFileManagerXenon::CreateFileWriter(const TCHAR* name, DWORD flags, FOutputDevice* error)
{
    if (GFileManager->FileSize(name) >= 0 && flags & FILEWRITE_EvenIfReadOnly)
        SystemFiles::ClearReadOnly(*ConvertToXenonPath(name));
    const SystemFiles::ECreate how = flags & FILEWRITE_Append ? SystemFiles::CREATE_Append
        : flags & FILEWRITE_NoReplaceExisting ? SystemFiles::CREATE_New : SystemFiles::CREATE_Always;
    void* file = SystemFiles::OpenWrite(*ConvertToXenonPath(name), how, (flags & FILEWRITE_AllowRead) != 0);
    if (!file)
        return nullptr;
    return new FArchiveFileWriter(file, error, flags & FILEWRITE_Append ? SystemFiles::SeekEnd(file) : 0);
}

INT FFileManagerXenon::Look(const TCHAR* name, INT FTocEntry::*member, UBOOL zeroIsMissing)
{
    std::lock_guard<std::recursive_mutex> lock(Mutex);
    const FTocEntry* entry = Toc.Find(name);
    return !entry || (zeroIsMissing && !(entry->*member)) ? -1 : entry->*member;
}

INT FFileManagerXenon::FileSize(const TCHAR* name) { return Look(name, &FTocEntry::Size, 0); }                         // 82484e00
INT FFileManagerXenon::UncompressedFileSize(const TCHAR* name) { return Look(name, &FTocEntry::UncompressedSize, 1); } // 82484e98
INT FFileManagerXenon::GetFileStartSector(const TCHAR* name) { return Look(name, &FTocEntry::StartSector, 1); }        // 82484f38

// 82485320
UBOOL FFileManagerXenon::IsReadOnly(const TCHAR* name)
{
    return FileSize(name) >= 0 && SystemFiles::IsReadOnly(*ConvertToXenonPath(name));
}

// 824851f8
UBOOL FFileManagerXenon::Delete(const TCHAR* name, UBOOL requireExists, UBOOL evenReadOnly)
{
    const FString path = ConvertToXenonPath(name);
    if (evenReadOnly)
        SystemFiles::ClearReadOnly(*path);
    UBOOL notFound = 0;
    return SystemFiles::Delete(*path, notFound) || (!requireExists && notFound);
}

// 82484fd8
DWORD FFileManagerXenon::Copy(const TCHAR* to, const TCHAR* from, UBOOL replace, UBOOL evenIfReadOnly, UBOOL attributes, void* progress)
{
    const FString target = ConvertToXenonPath(to);
    if (evenIfReadOnly)
        SystemFiles::ClearReadOnly(*target);
    DWORD result;
    if (progress)
        result = FFileManagerGeneric::Copy(to, from, replace, evenIfReadOnly, attributes, progress);
    else
        result = SystemFiles::Copy(*ConvertToXenonPath(from), *target, replace) ? COPY_OK : COPY_MiscFail;
    if (result == COPY_OK && !attributes)
        SystemFiles::ClearReadOnly(*target);
    return result;
}

// 824853d0: takes the place of a file that is there, whatever replace says
UBOOL FFileManagerXenon::Move(const TCHAR* to, const TCHAR* from, UBOOL, UBOOL evenIfReadOnly, UBOOL)
{
    Delete(to, 0, evenIfReadOnly);
    return SystemFiles::Move(*ConvertToXenonPath(from), *ConvertToXenonPath(to));
}

// 82485528
UBOOL FFileManagerXenon::MakeDirectory(const TCHAR* path, UBOOL tree)
{
    if (tree)
        return FFileManagerGeneric::MakeDirectory(path, tree);
    return SystemFiles::MakeDirectory(*ConvertToXenonPath(path));
}

// 824855f0
UBOOL FFileManagerXenon::DeleteDirectory(const TCHAR* path, UBOOL requireExists, UBOOL tree)
{
    if (tree)
        return FFileManagerGeneric::DeleteDirectory(path, requireExists, tree);
    UBOOL notFound = 0;
    return SystemFiles::DeleteDirectory(*ConvertToXenonPath(path), notFound) || (!requireExists && notFound);
}

// 824856c8: on the disc only "*" and "*.ext" are understood, and they reach into the folders below
void FFileManagerXenon::FindFiles(TArray<FString>& found, const TCHAR* wildcard, UBOOL files, UBOOL directories)
{
    const FString text(wildcard);
    std::lock_guard<std::recursive_mutex> lock(Mutex);
    const FString folder = FolderOf(text) + TEXT("\\");
    if (IsDownloaded(wildcard)) {
        TArray<SystemFiles::FFound> listed;
        SystemFiles::Find(*ConvertToXenonPath(wildcard), listed);
        for (INT i = 0; i < listed.Num(); i++) {
            const SystemFiles::FFound& entry = listed(i);
            if (!appStrcmp(*entry.Name, TEXT(".")) || !appStrcmp(*entry.Name, TEXT("..")) || !(entry.IsDirectory ? directories : files))
                continue;
            found.AddItem(entry.Name);
            // from now on its size is known like that of a file on the disc
            Toc.Set(folder + entry.Name, { static_cast<INT>(entry.Size), 0, 0 });
        }
        return;
    }
    if (directories || appStricmp(*BaseNameOf(text), TEXT("*")) || appStricmp(*folder.Left(2), TEXT("..")))
        return;
    const FString extension = ExtensionOf(text);
    const UBOOL any = !appStricmp(*extension, TEXT("*"));
    for (INT i = 0; i < Toc.Pairs.Num(); i++) {
        const FString& name = Toc.Pairs(i).Key;
        if (!appStrnicmp(*name, *folder, folder.Len()) && (any || ExtensionOf(name) == extension))
            found.AddItem(appCleanFilename(name));
    }
}
