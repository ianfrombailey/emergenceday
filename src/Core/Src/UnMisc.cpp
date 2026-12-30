#include "UnMisc.h"

#include <cstdarg>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <cstdlib>
#include <thread>

#include "Crt.h"
#include "UnConfig.h"
#include "UnSystem.h"
#if defined(__vita__)
#include <psp2/kernel/processmgr.h>
#endif

TCHAR GCmdLine[4096];
UBOOL GIsStarted;

static TCHAR GThrown[0x1000]; // 82c0f558

DOUBLE appSeconds()
{
#if defined(__vita__)
    // the c++ library's clocks are the time of day here: too large for a FLOAT, and set back when the user sets the clock
    return static_cast<DOUBLE>(sceKernelGetProcessTimeWide()) * 1e-6;
#endif
    return std::chrono::duration<DOUBLE>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void appErrorf(const TCHAR* format, ...)
{
    va_list args;
    va_start(args, format);
    CrtVsnwprintf(GThrown, 0x1000, format, args);
    va_end(args);
    // the console says nothing and stops here
    std::fputs("error: ", stderr);
    for (const TCHAR* c = GThrown; *c; c++)
        std::fputc(*c < 0x80 ? *c : '?', stderr);
    std::fputc('\n', stderr);
    abort();
}

const TCHAR* appStrfind(const TCHAR* text, const TCHAR* find)
{
    if (!find || !text || !*text)
        return nullptr;
    const auto upper = [](TCHAR c) { return c >= 'a' && c <= 'z' ? static_cast<TCHAR>(c - 32) : c; };
    const TCHAR first = upper(*find);
    const INT rest = appStrlen(find) - 1;
    UBOOL inWord = 0;
    for (; *text; text++) {
        const TCHAR c = upper(*text);
        if (!inWord && c == first && !appStrnicmp(text + 1, find + 1, rest))
            return text;
        inWord = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    }
    return nullptr;
}

UBOOL ParseParam(const TCHAR* stream, const TCHAR* name)
{
    if (!*stream)
        return 0;
    // the first character is never part of a match
    for (const TCHAR* found = stream; (found = appStrfind(found + 1, name));)
        if (found > stream && (found[-1] == '-' || found[-1] == '/')) {
            const TCHAR end = found[appStrlen(name)];
            if (!end || end == ' ' || end == '\t')
                return 1;
        }
    return 0;
}

UBOOL Parse(const TCHAR* stream, const TCHAR* match, TCHAR* value, INT maxLength)
{
    const TCHAR* found = appStrfind(stream, match);
    if (!found)
        return 0;
    found += appStrlen(match);
    const UBOOL quoted = *found == '"';
    found += quoted;
    INT length = 0;
    for (; found[length] && length < maxLength - 1; length++)
        value[length] = found[length];
    value[length] = 0;
    for (TCHAR* c = value; *c; c++)
        if (quoted ? *c == '"' : *c == ' ' || *c == '\r' || *c == '\n' || *c == '\t' || *c == ',')
            *c = 0;
    return 1;
}

UBOOL Parse(const TCHAR* stream, const TCHAR* match, FLOAT& value)
{
    const TCHAR* found = appStrfind(stream, match);
    if (found)
        value = static_cast<FLOAT>(CrtWtof(found + appStrlen(match)));
    return found != nullptr;
}

UBOOL Parse(const TCHAR* stream, const TCHAR* match, INT& value)
{
    const TCHAR* found = appStrfind(stream, match);
    if (found)
        value = CrtWcstoi(found + appStrlen(match), nullptr, 10);
    return found != nullptr;
}

FString LocalizationFile(INT path, const TCHAR* language, const TCHAR* package)
{
    return Printf(TEXT("%s\\%s\\%s.%s"), *GSys->LocalizationPaths(path), language, package, language);
}

FString Localize(const TCHAR* section, const TCHAR* key, const TCHAR* package, const TCHAR* language, UBOOL optional)
{
    if (!GIsStarted || !GConfig)
        return key;
    if (!language)
        language = GLanguage;
    FString text;
    const auto find = [&](const TCHAR* from) {
        for (INT i = 0; i < GSys->LocalizationPaths.Num(); i++)
            if (GConfig->GetString(section, key, text, *LocalizationFile(i, from, package)))
                return true;
        return false;
    };
    if (!find(language)) {
        UBOOL missing = !optional;
        if (appStricmp(language, TEXT("INT"))) {
            // a text that is only there in english, or empty when it is nowhere
            static const UBOOL showMissing = ParseParam(GCmdLine, TEXT("SHOWMISSINGLOC"));
            missing = find(TEXT("INT")) && showMissing;
        }
        if (missing)
            text = Printf(TEXT("<?%s?%s.%s.%s?>"), language, package, section, key);
    }
    text = text.Replace(TEXT("\\n"), TEXT("\n")).Replace(TEXT("\\t"), TEXT("\t"));
    const INT comment = text.InStr(TEXT("###"));
    return comment == -1 ? text : text.Left(comment);
}


INT appMsgf(INT, const TCHAR*, ...) { return 1; }

FSystemTime appSystemTime()
{
    using namespace std::chrono;
    const auto now = system_clock::now();
    const std::time_t seconds = system_clock::to_time_t(now);
    const std::tm parts = *std::localtime(&seconds);
    const INT milliseconds = static_cast<INT>(duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000);
    return {parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_wday, parts.tm_mday, parts.tm_hour, parts.tm_min, parts.tm_sec, milliseconds};
}
FGuid appCreateGuid()
{
    const FSystemTime time = appSystemTime();
    FGuid id;
    id.A = time.Day | time.Hour << 16;
    id.B = time.Month | time.Second << 16;
    id.C = time.Milliseconds | time.Minute << 16;
    id.D = time.Year ^ static_cast<DWORD>(appCycles());
    return id;
}
