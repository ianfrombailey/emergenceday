#include "UnOutputDevices.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include "UnClass.h"
#include "UnFile.h"
#include "UnMisc.h"

UBOOL GIsGuarded;
UBOOL GIsRunning;
TCHAR GErrorHist[16384];

static FOutputDeviceNull NullDevice;
FOutputDevice* const GNull = &NullDevice;

// lines that only control the console window
static UBOOL IsForConsoleOnly(DWORD event) { return event == NAME_Color || event == NAME_Title; }

FString appGameLogDir() { return appGameDir() + TEXT("Logs\\"); }

struct FNow {
    std::tm Parts;
    FNow()
    {
        const std::time_t now = std::time(nullptr);
        Parts = *std::localtime(&now);
    }
};

const TCHAR* appTimestamp()
{
    static TCHAR text[1024]; // 82c11b40
    char narrow[64];
    const FNow now;
    const size_t length = std::strftime(narrow, sizeof(narrow), "%m/%d/%y %H:%M:%S", &now.Parts);
    std::copy(narrow, narrow + length + 1, text);
    return text;
}

// ---- redirector

// 82486438
static FOutputDeviceRedirector MainLog; // 82bbde70
FOutputDeviceRedirector* GLog = &MainLog;

void FOutputDeviceRedirector::Serialize(const TCHAR* text, DWORD event)
{
    std::lock_guard<std::recursive_mutex> lock(Mutex);
    if (std::this_thread::get_id() != MasterThread) {
        BufferedLines.AddItem({ text, event });
        return;
    }
    PassOnBufferedLines();
    for (INT i = 0; i < OutputDevices.Num(); i++)
        OutputDevices(i)->Serialize(text, event);
}

// 82486300
void FOutputDeviceRedirector::PassOnBufferedLines()
{
    for (INT line = 0; line < BufferedLines.Num(); line++)
        for (INT i = 0; i < OutputDevices.Num(); i++)
            OutputDevices(i)->Serialize(*BufferedLines(line).Text, BufferedLines(line).Event);
    BufferedLines.Empty();
}

// 82486520
void FOutputDeviceRedirector::Flush()
{
    if (std::this_thread::get_id() != MasterThread)
        return;
    std::lock_guard<std::recursive_mutex> lock(Mutex);
    PassOnBufferedLines();
    for (INT i = 0; i < OutputDevices.Num(); i++)
        OutputDevices(i)->Flush();
}

// 824865a8
void FOutputDeviceRedirector::TearDown()
{
    std::lock_guard<std::recursive_mutex> lock(Mutex);
    PassOnBufferedLines();
    for (INT i = 0; i < OutputDevices.Num(); i++)
        OutputDevices(i)->TearDown();
    OutputDevices.Empty();
}

// 82486120
void FOutputDeviceRedirector::AddOutputDevice(FOutputDevice* device)
{
    std::lock_guard<std::recursive_mutex> lock(Mutex);
    if (device)
        OutputDevices.AddUniqueItem(device);
}

// 824861f0
void FOutputDeviceRedirector::RemoveOutputDevice(FOutputDevice* device)
{
    std::lock_guard<std::recursive_mutex> lock(Mutex);
    for (INT i = OutputDevices.Num() - 1; i >= 0; i--)
        if (OutputDevices(i) == device)
            OutputDevices.Remove(i);
}

// 82486280
UBOOL FOutputDeviceRedirector::IsRedirectingTo(const FOutputDevice* device)
{
    std::lock_guard<std::recursive_mutex> lock(Mutex);
    for (INT i = 0; i < OutputDevices.Num(); i++)
        if (OutputDevices(i) == device)
            return 1;
    return 0;
}

// 824863a8
void FOutputDeviceRedirector::FlushThreadedLogs()
{
    std::lock_guard<std::recursive_mutex> lock(Mutex);
    PassOnBufferedLines();
}

// 824863f8
void FOutputDeviceRedirector::SetCurrentThreadAsMasterThread()
{
    FlushThreadedLogs();
    MasterThread = std::this_thread::get_id();
}

// ---- log file

static void Append(TCHAR* text, const TCHAR* more) { std::copy(more, more + appStrlen(more) + 1, text + appStrlen(text)); }

// 82486680
FOutputDeviceFile::FOutputDeviceFile(const TCHAR* name) : LogAr(nullptr), Filename{}, Opened(0), Dead(0)
{
    if (name)
        std::copy_n(name, std::min(appStrlen(name), 1022), Filename);
}

// 82486788: keeps the log of the last run under a name with the time
static void CreateBackupCopy(const TCHAR* name)
{
    if (GFileManager->FileSize(name) <= 0)
        return;
    const FNow now;
    const FString text(name);
    const INT dot = text.InStr(TEXT("."), 1);
    const FString base = dot >= 0 ? text.Left(dot) : FString();
    const FString extension = dot >= 0 ? text.Mid(dot + 1) : FString();
    const FString backup = Printf(TEXT("%s%s%i.%02i.%02i-%02i.%02i.%02i.%s"), *base, TEXT("-backup-"), now.Parts.tm_year + 1900,
        now.Parts.tm_mon + 1, now.Parts.tm_mday, now.Parts.tm_hour, now.Parts.tm_min, now.Parts.tm_sec, *extension);
    GFileManager->Copy(*backup, name, 0, 0, 0, nullptr);
}

FArchive* FOutputDeviceFile::CreateWriter() const
{
    if (!Opened)
        CreateBackupCopy(Filename);
    return GFileManager->CreateFileWriter(Filename, FILEWRITE_AllowRead | FILEWRITE_Unbuffered | (Opened ? FILEWRITE_Append : 0));
}

void FOutputDeviceFile::Open()
{
    if (!Filename[0]) {
        Append(Filename, *appGameLogDir());
        const INT length = appStrlen(Filename);
        if (!Parse(GCmdLine, TEXT("LOG="), Filename + length, 1024 - length) && !Parse(GCmdLine, TEXT("ABSLOG="), Filename, 1024)) {
            Append(Filename, TEXT("Launch"));
            Append(Filename, TEXT(".log"));
        }
    }
    LogAr = CreateWriter();
    if (!LogAr) {
        // an other game may have it open
        Filename[appStrlen(Filename) - 4] = 0;
        Append(Filename, TEXT("_2.log"));
        LogAr = CreateWriter();
    }
    if (LogAr) {
        Opened = 1;
        Logf(NAME_Log, TEXT("Log file open, %s"), appTimestamp());
    } else {
        Dead = 1;
    }
}

static UBOOL IsSuppressed(DWORD event) { return FName::Initialized && (FName::Names(event)->Flags & RF_Suppress); }

// 82486908
void FOutputDeviceFile::Serialize(const TCHAR* text, DWORD event)
{
    static UBOOL inside; // 82c0eb3c
    if (GIsCriticalError && !inside) {
        inside = 1;
        Serialize(text, event);
        inside = 0;
        return;
    }
    if (IsSuppressed(event))
        return;
    if (!LogAr && !Dead)
        Open();
    if (!LogAr || IsForConsoleOnly(event))
        return;

    const auto write = [this](const TCHAR* from, bool replaceWide) {
        while (*from) {
            char narrow[1024];
            INT count = 0;
            for (; *from && count < 1024; from++)
                narrow[count++] = static_cast<char>(replaceWide && *from >= 0x100 ? 0x7f : *from);
            LogAr->Serialize(narrow, count);
        }
    };
    write(*(FName::SafeString(static_cast<EName>(event)) + TEXT(": ")), true);
    write(text, false);
    write(TEXT("\r\n"), false);
}

// 82486760
void FOutputDeviceFile::Flush()
{
    if (LogAr)
        LogAr->Flush();
}

// 824866e8
void FOutputDeviceFile::TearDown()
{
    if (!LogAr)
        return;
    Logf(NAME_Log, TEXT("Log file closed, %s"), appTimestamp());
    delete LogAr;
    LogAr = nullptr;
}

// ---- errors

static void PrintLine(const TCHAR* text)
{
    for (; *text; text++)
        std::fputc(*text < 0x80 ? *text : '?', stderr);
}

void FOutputDeviceDebug::Serialize(const TCHAR* text, DWORD event)
{
    // while the game stops with an error, a lock around this one is not waited for
    static UBOOL inside; // 82c0eb40
    if (GIsCriticalError && !inside) {
        inside = 1;
        Serialize(text, event);
        inside = 0;
        return;
    }
    if (IsSuppressed(event) || IsForConsoleOnly(event))
        return;
    PrintLine(*(FName::SafeString(static_cast<EName>(event)) + TEXT(": ") + text + TEXT("\r\n")));
}

// 82486ee8
void FOutputDeviceError::Serialize(const TCHAR* text, DWORD event)
{
    PrintLine(TEXT("\nappError called: \n"));
    PrintLine(text);
    PrintLine(TEXT("\n"));
    // only the first error is kept
    if (!GIsCriticalError) {
        GIsCriticalError = 1;
        ErrorType = event;
        const INT length = std::min(appStrlen(text), 16379);
        std::copy_n(text, length, GErrorHist);
        GErrorHist[length] = 0;
        Append(GErrorHist, TEXT("\r\n\r\n"));
        ErrorPos = appStrlen(GErrorHist);
    }
    if (!GIsGuarded)
        HandleError();
    // the console stops in the debugger here, or sleeps for ever
    std::abort();
}

// 82487008
void FOutputDeviceError::HandleError()
{
    GIsGuarded = 0;
    GIsRunning = 0;
    GIsCriticalError = 1;
    // what the call stack added is for programmers
    GErrorHist[ErrorType == NAME_FriendlyError ? ErrorPos : 16383] = 0;
    PrintLine(GErrorHist);
    PrintLine(TEXT("\n\nExiting due to error\n"));
    UObject::StaticShutdownAfterError();
}

// ---- warnings

UBOOL GIsSlowTask;

static void Print(const TCHAR* text)
{
    for (; *text; text++)
        std::putchar(*text < 0x80 ? static_cast<char>(*text) : '?');
}

void FFeedbackContextConsole::Serialize(const TCHAR* text, DWORD event)
{
    FString line(text);
    switch (event) {
    case NAME_Title:
        return;
    case NAME_Progress:
        Print(text);
        Print(TEXT("\r"));
        std::fflush(stdout);
        return;
    case NAME_Heading:
        line = Printf(TEXT("--------------------%s--------------------"), text);
        break;
    case NAME_SubHeading:
        line = Printf(TEXT("%s..."), text);
        break;
    case NAME_Error:
    case NAME_Warning:
    case NAME_ExecWarning:
    case NAME_ScriptWarning: {
        const FString type = FName(static_cast<EName>(event)).ToString();
        if (Context)
            line = Printf(TEXT("%s : %s, %s"), *Context->GetContext(), *type, text);
        else
            line = Printf(TEXT("%s, %s"), *type, text);
        (event == NAME_Error || TreatWarningsAsErrors ? Errors : Warnings).AddItem(line);
        break;
    }
    default:
        break;
    }
    Print(*line);
    Print(TEXT("\n"));
    if (!GLog->IsRedirectingTo(this))
        GLog->Serialize(*line, event);
    if (AuxOut)
        AuxOut->Serialize(*line, event);
    std::fflush(stdout);
}

// nobody can answer on a console
UBOOL FFeedbackContextConsole::YesNo(const TCHAR* question)
{
    if (GIsClient) {
        Print(question);
        Print(TEXT(" (Y/N): Y\n"));
    }
    return 1;
}

void FFeedbackContextConsole::BeginSlowTask(const TCHAR*, UBOOL) { GIsSlowTask = ++SlowTaskCount > 0; }
void FFeedbackContextConsole::EndSlowTask() { GIsSlowTask = --SlowTaskCount > 0; }
