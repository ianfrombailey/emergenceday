#include "UnInit.h"

#include <algorithm>
#include <iterator>

#include "UnClass.h"
#include "UnConfig.h"
#include "UnLinker.h"
#include "UnMemStack.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnPaths.h"
#include "UnSystem.h"
#include "SystemSettings.h"

UBOOL GIsSilent;
UBOOL GIsTimeAvailable;
UBOOL GIsEpicInternal;
UBOOL GIsRequestingExit;
void (*GFlushStreaming)();

static bool IsBlank(TCHAR c) { return c == ' ' || c == '\t'; }

static void SkipBlanks(const TCHAR** stream)
{
    while (IsBlank(**stream))
        (*stream)++;
}

UBOOL ParseCommand(const TCHAR** stream, const TCHAR* match)
{
    SkipBlanks(stream);
    const INT length = FString(match).Len();
    if (appStrnicmp(*stream, match, length))
        return 0;
    const TCHAR next = (*stream)[length];
    if ((next >= '0' && next <= '9') || (next >= 'A' && next <= 'Z') || (next >= 'a' && next <= 'z'))
        return 0;
    *stream += length;
    SkipBlanks(stream);
    return 1;
}

static void CopyText(TCHAR* to, INT size, const FString& text)
{
    const INT length = std::min(text.Len(), size - 1);
    std::copy_n(*text, length, to);
    to[length] = 0;
}

// 822b6e80
void UObject::SetLanguage(const TCHAR* language)
{
    if (!appStricmp(language, GLanguage))
        return;
    CopyText(GLanguage, 64, language);
    const auto text = [](TCHAR (&to)[64], const TCHAR* key) { CopyText(to, 64, Localize(TEXT("General"), key)); };
    text(GNoneText, TEXT("None"));
    text(GTrueText, TEXT("True"));
    text(GFalseText, TEXT("False"));
    text(GYesText, TEXT("Yes"));
    text(GNoText, TEXT("No"));
    for (FObjectIterator it; it; ++it)
        it->LanguageChange();
}

// 8245d3e0: the language the console is set to
FString GetConsoleLanguage()
{
    constexpr DWORD Spanish = 5;
    const DWORD language = SystemSettings::GetLanguage();
    UBOOL iberianAndLatin = 0;
    GConfig->GetBool(TEXT("Engine.Engine"), TEXT("bSupportIberianLatamSpanish"), iberianAndLatin, GEngineIni);
    if (iberianAndLatin && language == Spanish)
        return SystemSettings::IsInEurope() ? TEXT("ESN") : TEXT("ESM");
    static const TCHAR* const names[] = { TEXT("INT"), TEXT("INT"), TEXT("JPN"), TEXT("DEU"), TEXT("FRA"), TEXT("SPA"), TEXT("ITA"),
        TEXT("KOR"), TEXT("CHI") }; // 82bc6418
    constexpr DWORD Portuguese = 9;
    if (language == Portuguese) {
        FString extension(TEXT("POR")); // 8245d318
        GConfig->GetString(TEXT("Engine.Engine"), TEXT("PortugueseLanguageExt"), extension, GEngineIni);
        return extension;
    }
    return language < std::size(names) ? names[language] : TEXT("INT");
}

void appInit(const TCHAR* commandLine, FFileManager& files, FOutputDevice& debugOutput, FOutputDevice& error, FFeedbackContext& warn)
{
    GFileManager = &files;

    // the name of the program goes first, maybe in quotes
    if (*commandLine == '"') {
        for (commandLine++; *commandLine && *commandLine != '"'; commandLine++) {}
        if (*commandLine)
            commandLine++;
    }
    while (*commandLine && *commandLine != ' ')
        commandLine++;
    if (*commandLine)
        commandLine++;
    CopyText(GCmdLine, 4096, commandLine);

    CopyText(GErrorHist, 16384, TEXT("General protection fault!\r\n\r\nHistory: "));
    GError = &error;
    GLog->AddOutputDevice(&debugOutput);
    GWarn = &warn;
    if (ParseParam(GCmdLine, TEXT("WARNINGSASERRORS")) == 1)
        GWarn->TreatWarningsAsErrors = 1;
    if (ParseParam(GCmdLine, TEXT("UNATTENDED")) == 1)
        GIsUnattended = 1;
    if (ParseParam(GCmdLine, TEXT("SILENT")) == 1)
        GIsSilent = 1;

    GFileManager->Init(1);
    GFileManager->SetDefaultDirectory();
    GIsTimeAvailable = 1;
    if (GFileManager->FileSize(TEXT("..\\Binaries\\EpicInternal.txt")) >= 0)
        GIsEpicInternal = 1;

    GConfig = new FConfigCache;
    const FString folder = appGameConfigDir();
    const auto iniName = [&](TCHAR (&to)[1024], const TCHAR* name) { CopyText(to, 1024, folder + TEXT("Xe-") + GGameName + name); };
    iniName(GEngineIni, TEXT("Engine.ini"));
    iniName(GGameIni, TEXT("Game.ini"));
    iniName(GInputIni, TEXT("Input.ini"));
    GConfig->LoadCoalescedFile(*(folder + TEXT("Xenon\\Cooked\\")));

    SystemSettings::Init();
    UObject::StaticInit();
    GMem.Init(65536);

    UClass* systemClass = USystem::StaticClass();
    FArchive dummy;
    systemClass->GetDefaultObject();
    systemClass->Link(dummy, 0);
    systemClass->GetDefaultObject()->LoadConfig(nullptr, nullptr, 1);
    GSys = static_cast<USystem*>(UObject::StaticConstructObject(systemClass, UObject::GObjTransientPkg));
    GSys->ObjectFlags |= RF_RootSet;
    for (INT i = 0; i < GSys->Suppress.Num(); i++)
        FName::Names(GSys->Suppress(i).Index)->Flags |= RF_Suppress;

    TCHAR language[8];
    if (Parse(GCmdLine, TEXT("LANGUAGEFORCOOKING="), language, 8) == 1)
        UObject::SetLanguage(language);
    else
        UObject::SetLanguage(*GetConsoleLanguage());

    // the texts of the language
    GConfig->LoadCoalescedFile(nullptr);
    GConfig->DisableFileOperations();
    GPackageFileCache = new FMapPackageFileCache;
    GPackageFileCache->CachePaths();
}

// 82369bd8
static void DisplayNameHash(FOutputDevice& out)
{
    INT used = 0, names = 0, memory = 0;
    for (const FNameEntry* entry : FName::NameHash) {
        used += entry != nullptr;
        for (; entry; entry = entry->HashNext) {
            memory += (FString(entry->Name).Len() + 7) * 2;
            names++;
        }
    }
    out.Logf(TEXT("Hash: %i names, %i/%i hash bins, Mem in bytes %i"), names, used, 4096, memory);
}

UBOOL USystem::Exec(const TCHAR* command, FOutputDevice& out)
{
    if (ParseCommand(&command, TEXT("CONFIGHASH"))) {
        GConfig->Dump(out);
        return 1;
    }
    if (ParseCommand(&command, TEXT("CONFIGMEM"))) {
        GConfig->ShowMemoryUsage(out);
        return 1;
    }
    if (ParseCommand(&command, TEXT("EXIT")) || ParseCommand(&command, TEXT("QUIT"))) {
        out.Log(TEXT("Closing by request"));
        GIsRequestingExit = 1;
        return 1;
    }
    if (ParseCommand(&command, TEXT("DEBUG"))) {
        // the final build has nothing behind CRASH and ASSERT
        if (ParseCommand(&command, TEXT("CRASH")))
            return 1;
        if (ParseCommand(&command, TEXT("GPF"))) {
            out.Log(TEXT("Crashing with voluntary GPF"));
            abort();
        }
        if (ParseCommand(&command, TEXT("ASSERT")))
            return 1;
        if (!ParseCommand(&command, TEXT("RESETLOADERS")))
            return 0;
        UObject::ResetLoaders(nullptr);
        return 1;
    }
    if (ParseCommand(&command, TEXT("DIR"))) {
        TArray<FString> files, folders;
        GFileManager->FindFiles(files, command, 1, 0);
        GFileManager->FindFiles(folders, command, 0, 1);
        for (TArray<FString>* list : { &folders, &files }) {
            Sort(list->GetData(), list->Num(), [](const FString& a, const FString& b) { return appStricmp(*a, *b); });
            for (INT i = 0; i < list->Num(); i++)
                out.Logf(TEXT("[%s]"), *(*list)(i));
        }
        return 1;
    }
    if (ParseCommand(&command, TEXT("NAMEHASH"))) {
        DisplayNameHash(out);
        return 1;
    }
    if (ParseCommand(&command, TEXT("VIEWNAMES"))) {
        INT count = 0;
        if (Parse(command, TEXT("NUM="), count))
            for (INT i = FName::Names.Num() - count; i < FName::Names.Num(); i++)
                out.Logf(TEXT("%d->%s"), i, *FName(static_cast<EName>(i)).ToString());
        return 1;
    }
    return 0;
}
