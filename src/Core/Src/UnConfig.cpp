#include "UnConfig.h"
#include "UnMisc.h"
#include "UnClass.h"
#include "UnOutputDevice.h"
#include "UnNames.h"
#include "UnSecureHash.h"
#include "Crt.h"

FConfigCache* GConfig;
TCHAR GGameName[64] = TEXT("Demo");
TCHAR GLanguage[64] = TEXT("int");
TCHAR GEngineIni[1024];
TCHAR GEditorIni[1024];
TCHAR GInputIni[1024];
TCHAR GGameIni[1024];

INT FConfigSection::StaticForUser;
s16 FConfigSection::StaticUserIndex = -1;

static UBOOL IsLineEnd(TCHAR c) { return c == '\r' || c == '\n'; }
static UBOOL IsBlank(TCHAR c) { return c == ' ' || c == '\t'; }

// takes blanks away at both ends
static TCHAR* Trim(TCHAR* text)
{
    while (IsBlank(*text))
        text++;
    for (TCHAR* end = text + appStrlen(text); end > text && IsBlank(end[-1]);)
        *--end = 0;
    return text;
}

static INT HexDigit(TCHAR c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0;
}

// the text up to the next quote. \\ and \" stand for one character, any other backslash is before two hex digits.
static FString ReadQuoted(const TCHAR* text)
{
    FString value;
    while (*text && *text != '"') {
        if (*text != '\\') {
            value.AppendChar(*text++);
        } else if (text[1] == '\\' || text[1] == '"') {
            value.AppendChar(text[1]);
            text += 2;
        } else {
            value.AppendChar(static_cast<TCHAR>(HexDigit(text[1]) * 16 + HexDigit(text[2])));
            // the original can step past the end here
            text += text[1] && text[2] ? 3 : appStrlen(text);
        }
    }
    return value;
}

// calls section(name) and line(key, value) for the parts of a file. the text is cut up on the way.
template <class Section, class Line>
static void ParseConfig(const FString& contents, Section section, Line line)
{
    FString text = contents.Replace(TEXT("%GAME%"), GGameName);
    if (!text.Len())
        return;
    UBOOL inSection = 0;
    TCHAR* next = text.GetData();
    for (UBOOL done = 0; !done;) {
        while (IsLineEnd(*next))
            next++;
        TCHAR* start = next;
        while (*next && !IsLineEnd(*next))
            next++;
        done = !*next;
        *next++ = 0;
        const INT length = appStrlen(start);
        if (*start == '[' && start[length - 1] == ']') {
            start[length - 1] = 0;
            section(start + 1);
            inSection = 1;
        } else if (inSection && *start) {
            if (TCHAR* equals = const_cast<TCHAR*>(appStrstr(start, TEXT("=")))) {
                *equals = 0;
                line(start, Trim(equals + 1));
            }
        }
    }
}

// 8248fc08 when the section is new
FConfigSection& FConfigFile::FindOrAddSection(const TCHAR* name)
{
    FConfigSection* found = Find(name);
    return found ? *found : Set(name, FConfigSection());
}

// 8248bdf8
void FConfigFile::Combine(const TCHAR* name)
{
    FArchive* reader = GFileManager->CreateFileReader(name);
    FString text;
    if (!reader || !appLoadFileToString(text, reader))
        return;
    FConfigSection* current = nullptr;
    ParseConfig(text, [&](const TCHAR* section) { current = &FindOrAddSection(section); },
        [&](TCHAR* key, const TCHAR* value) {
            while (IsBlank(*key))
                key++;
            const TCHAR mark = *key == '+' || *key == '-' || *key == '.' || *key == '!' ? *key++ : ' ';
            for (INT end = appStrlen(key); end > 0 && IsBlank(key[end - 1]); end--)
                key[end - 1] = 0;
            const FString read = *value == '"' ? ReadQuoted(value + 1) : FString(value);
            switch (mark) {
            case '+': current->AddUnique(key, read); break;
            case '-': current->RemovePair(key, read); break;
            case '.': current->AddPair(key, read); break;
            case '!': current->Remove(key); break;
            default:
                if (FString* found = current->Find(key))
                    *found = read;
                else
                    current->AddPair(key, read);
            }
            Dirty = 1;
        });
}

// 8248c438
void FConfigFile::ProcessInputFileContents(const TCHAR* name, const FString& contents)
{
    FConfigSection* current = nullptr;
    ParseConfig(contents, [&](const TCHAR* section) { current = &FindOrAddSection(section); },
        [&](TCHAR* key, const TCHAR* value) {
            // quotes inside the value stay
            if (*value == '"')
                current->AddPair(Trim(key), ReadQuoted(*FString(value).TrimQuotes().ReplaceQuotesWithEscapedQuotes()));
            else
                current->AddPair(Trim(key), value);
        });
}

// 8248ca18
void FConfigFile::Read(const TCHAR* name)
{
    if (GConfig->AreFileOperationsDisabled())
        return;
    Empty();
    FArchive* reader = GFileManager->CreateFileReader(name);
    FString text;
    if (reader && appLoadFileToString(text, reader))
        ProcessInputFileContents(name, text);
}

// 8248caf8
UBOOL FConfigFile::Write(const TCHAR* name)
{
    if (!Dirty || NoSave)
        return 1;
    FString text;
    for (INT i = 0; i < Pairs.Num(); i++) {
        text += *Printf(TEXT("[%s]%s"), *Pairs(i).Key, TEXT("\r\n"));
        const FConfigSection& section = Pairs(i).Value;
        for (INT j = 0; j < section.Pairs.Num(); j++) {
            const FString& value = section.Pairs(j).Value;
            const TCHAR* quote = Quotes || **value == ' ' ? TEXT("\"") : TEXT("");
            text += *Printf(TEXT("%s=%s%s%s%s"), *section.Pairs(j).Key, quote, *value, quote, TEXT("\r\n"));
        }
        text += TEXT("\r\n");
    }
    const UBOOL saved = appSaveStringToFile(text, name, GFileManager);
    Dirty = !saved;
    return saved;
}

// 8248d018
FConfigFile* FConfigCache::Find(const TCHAR* file, UBOOL create)
{
    FConfigFile* found = Files.Find(file);
    if (!found && !FileOperationsDisabled && (create || GFileManager->FileSize(file) >= 0)) {
        found = &Files.Set(file, FConfigFile());
        found->Read(file);
    }
    return found;
}

// 8248cfa0
FConfigFile* FConfigCache::FindConfigFile(const TCHAR* file) { return Files.Find(file); }

// 8248de10
void FConfigCache::LoadFile(const TCHAR* file, const FConfigFile* fallback)
{
    if (GFileManager->FileSize(file) >= 0)
        Files.Set(file, FConfigFile()).Read(file);
    else if (fallback)
        Files.Set(file, *fallback);
}

// 8248df60
void FConfigCache::SetFile(const TCHAR* file, const FConfigFile& contents) { Files.Set(file, contents); }

// 8248e030
void FConfigCache::UnloadFile(const TCHAR* file)
{
    if (Find(file, 0))
        Files.Remove(file);
}

// 8248e098
void FConfigCache::Detach(const TCHAR* file)
{
    if (FConfigFile* found = Find(file, 1))
        found->NoSave = 1;
}

// 8248d1a8
void FConfigCache::Flush(UBOOL read, const TCHAR* file)
{
    if (FileOperationsDisabled)
        return;
    for (INT i = 0; i < Files.Pairs.Num(); i++)
        if (!file || !appStricmp(*Files.Pairs(i).Key, file))
            Files.Pairs(i).Value.Write(*Files.Pairs(i).Key);
    if (!read)
        return;
    if (file)
        Files.Remove(file);
    else
        Files.Empty();
}

// 8248e0d0
UBOOL FConfigCache::GetString(const TCHAR* section, const TCHAR* key, FString& value, const TCHAR* file)
{
    value = TEXT("");
    FConfigFile* config = Find(file, 0);
    FConfigSection* lines = config ? config->Find(section) : nullptr;
    const FString* found = lines ? lines->Find(key) : nullptr;
    if (!found)
        return 0;
    value = **found;
    return 1;
}

// 8248ebd8
FString FConfigCache::GetStr(const TCHAR* section, const TCHAR* key, const TCHAR* file)
{
    FString value;
    GetString(section, key, value, file);
    return value;
}

// 8248ec38
UBOOL FConfigCache::GetInt(const TCHAR* section, const TCHAR* key, INT& value, const TCHAR* file)
{
    FString text;
    if (!GetString(section, key, text, file))
        return 0;
    value = CrtWcstoi(*text, nullptr, 10);
    return 1;
}

// 8248ece0
UBOOL FConfigCache::GetFloat(const TCHAR* section, const TCHAR* key, FLOAT& value, const TCHAR* file)
{
    FString text;
    if (!GetString(section, key, text, file))
        return 0;
    value = static_cast<FLOAT>(CrtWtof(*text));
    return 1;
}

// 8248ed88
UBOOL FConfigCache::GetDouble(const TCHAR* section, const TCHAR* key, DOUBLE& value, const TCHAR* file)
{
    FString text;
    if (!GetString(section, key, text, file))
        return 0;
    value = CrtWtof(*text);
    return 1;
}

// 8248ee30
UBOOL FConfigCache::GetBool(const TCHAR* section, const TCHAR* key, UBOOL& value, const TCHAR* file)
{
    FString text;
    if (!GetString(section, key, text, file))
        return 0;
    value = 0;
    for (const TCHAR* yes : { TEXT("On"), TEXT("True"), TEXT("Yes"), static_cast<const TCHAR*>(GYesText), static_cast<const TCHAR*>(GTrueText), TEXT("1") })
        value |= !appStricmp(*text, yes);
    return 1;
}

// 8248ef98
INT FConfigCache::GetArray(const TCHAR* section, const TCHAR* key, TArray<FString>& values, const TCHAR* file)
{
    values.Empty();
    FConfigFile* config = Find(file, 0);
    if (const FConfigSection* lines = config ? config->Find(section) : nullptr) {
        TArray<FString> found;
        lines->MultiFind(key, found);
        for (INT i = found.Num() - 1; i >= 0; i--)
            values.AddItem(found(i));
    }
    return values.Num();
}

// 8248e1c0
UBOOL FConfigCache::GetSection(const TCHAR* section, TArray<FString>& lines, const TCHAR* file)
{
    lines.Empty();
    FConfigFile* config = Find(file, 0);
    const FConfigSection* found = config ? config->Find(section) : nullptr;
    if (!found)
        return 0;
    for (INT i = 0; i < found->Pairs.Num(); i++)
        lines.AddItem(Printf(TEXT("%s=%s"), *found->Pairs(i).Key, *found->Pairs(i).Value));
    return 1;
}

// 8248e318
FConfigSection* FConfigCache::GetSectionPrivate(const TCHAR* section, UBOOL force, UBOOL readOnly, const TCHAR* file)
{
    FConfigFile* config = Find(file, force);
    if (!config)
        return nullptr;
    FConfigSection* found = config->Find(section);
    if (!found && force)
        found = &config->Set(section, FConfigSection());
    if (found && (force || !readOnly))
        config->Dirty = 1;
    return found;
}

// 8248e6b0
void FConfigCache::GetConfigFilenames(TArray<FString>& names)
{
    for (INT i = 0; i < Files.Pairs.Num(); i++)
        names.AddItem(Files.Pairs(i).Key);
}

// 8248e878
UBOOL FConfigCache::GetSectionNames(const TCHAR* file, TArray<FString>& names)
{
    const FConfigFile* config = Find(file, 0);
    if (!config)
        return 0;
    names.Empty(config->Pairs.Num());
    for (INT i = config->Pairs.Num() - 1; i >= 0; i--)
        names.AddItem(config->Pairs(i).Key);
    return 1;
}

// 8248e948
UBOOL FConfigCache::GetPerObjectConfigSections(const TCHAR* file, const FString& className, TArray<FString>& names, INT maximum)
{
    const FConfigFile* config = Find(file, 0);
    if (!config)
        return 0;
    names.Empty();
    UBOOL any = 0;
    for (INT i = 0; i < config->Pairs.Num() && names.Num() < maximum; i++) {
        const FString& section = config->Pairs(i).Key;
        const INT blank = section.InStr(TEXT(" "));
        if (blank == -1 || section.Mid(blank + 1) != className)
            continue;
        // the original puts each at the front
        TArray<FString> rest(names);
        names.Empty();
        names.AddItem(section);
        for (INT j = 0; j < rest.Num(); j++)
            names.AddItem(rest(j));
        any = 1;
    }
    return any;
}

// 8248e400
void FConfigCache::SetString(const TCHAR* section, const TCHAR* key, const TCHAR* value, const TCHAR* file)
{
    FConfigFile* config = Find(file, 1);
    if (!config)
        return;
    FConfigSection& lines = config->FindOrAddSection(section);
    FString* found = lines.Find(key);
    if (!found) {
        lines.AddPair(key, value);
        config->Dirty = 1;
    } else if (appStricmp(**found, value)) {
        config->Dirty = appStrcmp(**found, value) != 0;
        *found = value;
    }
}

// 8248f0c0
void FConfigCache::SetInt(const TCHAR* section, const TCHAR* key, INT value, const TCHAR* file)
{
    SetString(section, key, *Printf(TEXT("%i"), value), file);
}

// 8248f120
void FConfigCache::SetFloat(const TCHAR* section, const TCHAR* key, FLOAT value, const TCHAR* file)
{
    SetString(section, key, *Printf(TEXT("%f"), value), file);
}

// 8248f188
void FConfigCache::SetDouble(const TCHAR* section, const TCHAR* key, DOUBLE value, const TCHAR* file)
{
    SetString(section, key, *Printf(TEXT("%f"), value), file);
}

// 8248f1e8
void FConfigCache::SetBool(const TCHAR* section, const TCHAR* key, UBOOL value, const TCHAR* file)
{
    SetString(section, key, value ? TEXT("True") : TEXT("False"), file);
}

// 8248f218
void FConfigCache::SetArray(const TCHAR* section, const TCHAR* key, const TArray<FString>& values, const TCHAR* file)
{
    FConfigFile* config = Find(file, 1);
    FConfigSection& lines = config->FindOrAddSection(section);
    if (lines.Remove(key) > 0)
        config->Dirty = 1;
    for (INT i = 0; i < values.Num(); i++) {
        lines.AddPair(key, values(i));
        config->Dirty = 1;
    }
}

// 8248e588
void FConfigCache::EmptySection(const TCHAR* section, const TCHAR* file)
{
    FConfigFile* config = Find(file, 0);
    if (!config || !config->Find(section))
        return;
    config->Remove(section);
    if (config->Num()) {
        config->Dirty = 1;
        Flush(0, file);
    } else {
        GFileManager->Delete(file);
    }
}

// 8248d360
void FConfigCache::StartUsingLocalUser(INT index)
{
    FConfigSection::StaticForUser = 1;
    FConfigSection::StaticUserIndex = static_cast<s16>(index);
}

// 8248d378
void FConfigCache::StopUsingLocalUser()
{
    FConfigSection::StaticForUser = 0;
    FConfigSection::StaticUserIndex = -1;
}

// 8248d398
void FConfigCache::RemoveSectionsOfUser(INT index)
{
    for (INT i = 0; i < Files.Pairs.Num(); i++)
        Files.Pairs(i).Value.RemoveIf(
            [&](const auto& pair) { return pair.Value.ForUser && pair.Value.UserIndex == index; });
}

// 8248d500
void FConfigCache::LoadCoalescedFile(const TCHAR* folder)
{
    FString name;
    if (folder) {
        name = FString(folder) + TEXT("Coalesced.ini");
    } else {
        name = Printf(TEXT("%sLocalization%sCoalesced.%s"), *appGameDir(), TEXT("\\"), GLanguage);
        if (GFileManager->FileSize(*name) == -1)
            name = Printf(TEXT("%sLocalization%sCoalesced.%s"), *appGameDir(), TEXT("\\"), TEXT("INT"));
    }
    FArchive* reader = GFileManager->CreateFileReader(*name);
    const INT size = reader->TotalSize();
    BYTE* data = static_cast<BYTE*>(appMalloc(size));
    reader->Serialize(data, size);
    delete reader;
    FBufferReaderWithSHA buffer(data, size, 1, *name);
    buffer.ArForceByteSwapping = SwapConsoleFiles;
    // a name and a text for each file
    TArray<FString> strings;
    buffer << strings;
    for (INT i = 0; i < strings.Num(); i += 2) {
        const FString file = folder ? appGameConfigDir() + appCleanFilename(strings(i)) : strings(i);
        Files.Set(file, FConfigFile()).ProcessInputFileContents(*file, strings(i + 1));
    }
}

// 8248eac0
void FConfigCache::Dump(FOutputDevice& out)
{
    out.Logf(TEXT("Files map:"));
    Files.Dump(out);
}

// 8248f5a8: the files with the most memory first
void FConfigCache::ShowMemoryUsage(FOutputDevice& out)
{
    struct FCounter : FArchive {
        DWORD Num = 0;
        DWORD Max = 0;
        void CountBytes(DWORD num, DWORD max) override
        {
            Num += num;
            Max += max;
        }
    };
    struct FUsage {
        FString Name;
        DWORD Num, Max;
    };
    TArray<FUsage> usage;
    INT nameWidth = 0, numWidth = 0, maxWidth = 0;
    const auto widen = [](INT& width, INT needed) { width = needed > width ? needed : width; };
    for (INT i = 0; i < Files.Pairs.Num(); i++) {
        FCounter counter;
        counter.ArIsSaving = 1;
        counter << Files.Pairs(i).Key;
        Files.Pairs(i).Value.Serialize(counter);
        // the original gives Num for both
        usage.AddItem({ Files.Pairs(i).Key, counter.Num, counter.Num });
        widen(nameWidth, Files.Pairs(i).Key.Len());
        widen(numWidth, Printf(TEXT("%d"), counter.Num).Len());
        widen(maxWidth, Printf(TEXT("%d"), counter.Num).Len());
    }
    numWidth += 10;
    maxWidth += 10;
    DWORD totalNum = Files.Pairs.ArrayNum * 0x30, totalMax = Files.Pairs.ArrayMax * 0x30;
    out.Logf(TEXT("Config cache memory usage:"));
    out.Logf(TEXT("%*s %*s %*s"), nameWidth, TEXT("FileName"), numWidth, TEXT("NumBytes"), maxWidth, TEXT("MaxBytes"));
    Sort(usage.GetData(), usage.Num(), [](const FUsage& a, const FUsage& b) { return static_cast<INT>(b.Max - a.Max); });
    for (INT i = 0; i < usage.Num(); i++) {
        out.Logf(TEXT("%*s %*u %*u"), nameWidth, *usage(i).Name, numWidth, usage(i).Num, maxWidth, usage(i).Max);
        totalNum += usage(i).Num;
        totalMax += usage(i).Max;
    }
    out.Logf(TEXT("%*s %*u %*u"), nameWidth, TEXT("Total"), numWidth, totalNum, maxWidth, totalMax);
}
