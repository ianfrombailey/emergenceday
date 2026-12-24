// the options of an address: reading, changing and keeping them in the configuration.
#include "UnConfig.h"
#include "UnParse.h"
#include "UnWorld.h"

// read from the config
static FString DefaultProtocol; // 82c0cab4
static FString DefaultName;     // 82c0cac0
static FString DefaultMap;      // 82c0cacc
FString DefaultLocalMap;        // 82c0cad8
FString DefaultTransitionMap;   // 82c0cae4
static FString DefaultHost;     // 82c0caf0
static FString DefaultPortal;   // 82c0cafc
static FString DefaultMapExt;   // 82c0cb08
static FString DefaultSaveExt;  // 82c0cb14
static INT DefaultPort;         // 82bfa314

// 8242d1d8
void InitURLDefaults()
{
    const auto read = [](const TCHAR* key) { return GConfig->GetStr(TEXT("URL"), key, GEngineIni); };
    DefaultProtocol = read(TEXT("Protocol"));
    DefaultName = read(TEXT("Name"));
    DefaultMap = read(TEXT("Map"));
    DefaultLocalMap = read(TEXT("LocalMap"));
    DefaultTransitionMap = read(TEXT("TransitionMap"));
    DefaultHost = read(TEXT("Host"));
    DefaultPortal = read(TEXT("Portal"));
    DefaultMapExt = read(TEXT("MapExt"));
    DefaultSaveExt = read(TEXT("SaveExt"));
    DefaultPort = appAtoi(*read(TEXT("Port")));
}

void ClearURLDefaults()
{
    for (FString* const text : {&DefaultProtocol, &DefaultName, &DefaultMap, &DefaultLocalMap, &DefaultTransitionMap, &DefaultHost, &DefaultPortal,
             &DefaultMapExt, &DefaultSaveExt})
        *text = TEXT("");
}

FURL DefaultURL(const TCHAR* filename)
{
    FURL url;
    url.Protocol = DefaultProtocol;
    url.Host = DefaultHost;
    url.Port = DefaultPort;
    url.Map = filename ? FString(filename) : DefaultMap;
    url.Portal = DefaultPortal;
    url.Valid = 1;
    return url;
}

static const TCHAR* FindChar(const TCHAR* text, TCHAR c)
{
    for (; *text; text++)
        if (*text == c)
            return text;
    return nullptr;
}
static UBOOL HasSpace(const FString& text) { return FindChar(*text, TEXT(' ')) != nullptr; }
static FString Until(const TCHAR* text, const TCHAR* end) { return FString(static_cast<INT>(end - text), text); }
static UBOOL IsAlnum(TCHAR c) { return (c >= TEXT('0') && c <= TEXT('9')) || (c >= TEXT('A') && c <= TEXT('Z')) || (c >= TEXT('a') && c <= TEXT('z')); }

// whether the dot begins the extension, and nothing of a longer name
static UBOOL HasExtension(const TCHAR* dot, const FString& extension)
{
    return !appStrnicmp(dot + 1, *extension, extension.Len()) && !IsAlnum(dot[extension.Len() + 1]);
}
static const TCHAR* EarlierOf(const TCHAR* a, const TCHAR* b) { return a && (!b || a < b) ? a : b; }

// 8242d748: an address as the player types it: protocol://host:port/map?option#portal. what it leaves out comes from base.
FURL ParseURL(const FURL* base, const TCHAR* text, ETravelType type)
{
    constexpr INT MaxURLLength = 1024;
    const auto invalid = [] {
        FURL url = DefaultURL();
        url.Valid = 0;
        return url;
    };
    FURL url = DefaultURL();
    if (type == TRAVEL_Relative) {
        url.Protocol = base->Protocol;
        url.Host = base->Host;
        url.Map = base->Map;
        url.Portal = base->Portal;
        url.Port = base->Port;
    }
    if (type == TRAVEL_Relative || type == TRAVEL_Partial) {
        // these are only for the travel they were given with
        for (INT i = 0; i < base->Op.Num(); i++) {
            UBOOL isKept = 1;
            for (const TCHAR* const once : {TEXT("PUSH"), TEXT("POP"), TEXT("PEER"), TEXT("LOAD"), TEXT("QUIET")})
                isKept = isKept && appStricmp(*base->Op(i), once);
            if (isKept)
                url.Op.AddItem(base->Op(i));
        }
    }

    while (*text == TEXT(' '))
        text++;
    FString place(MaxURLLength - 1, text);
    if (const TCHAR* mark = EarlierOf(FindChar(*place, TEXT('?')), FindChar(*place, TEXT('#')))) {
        const FString rest(mark);
        place = Until(*place, mark);
        for (const TCHAR* part = *rest; part;) {
            const TCHAR kind = *part++;
            const TCHAR* const next = EarlierOf(FindChar(part, TEXT('?')), FindChar(part, TEXT('#')));
            const FString value = next ? Until(part, next) : FString(part);
            if (HasSpace(value))
                return invalid();
            if (kind == TEXT('?'))
                AddURLOption(url, *value);
            else
                url.Portal = value;
            part = next;
        }
    }

    UBOOL isHostGiven = 0;
    UBOOL isMapGiven = 0;
    const TCHAR* s = *place;
    if (place.Len() > 2 && s[1] == TEXT(':')) {
        // a file with its drive
        url.Protocol = DefaultProtocol;
        url.Map = s;
        url.Portal = DefaultPortal;
        url.Host = TEXT("");
        isHostGiven = isMapGiven = 1;
        s = nullptr;
    } else {
        const TCHAR* const colon = FindChar(s, TEXT(':'));
        const TCHAR* const dot = FindChar(s, TEXT('.'));
        // a colon behind a dot is in front of the port
        if (colon && colon > s + 1 && (!dot || colon < dot)) {
            url.Protocol = Until(s, colon);
            s = colon + 1;
        }
        UBOOL canBeHost = 1;
        if (*s == TEXT('/')) {
            if (s[1] == TEXT('/')) {
                s += 2;
                isHostGiven = 1;
                url.Host = TEXT("");
            } else {
                s++;
                canBeHost = 0;
            }
        }
        const TCHAR* const hostDot = canBeHost ? FindChar(s, TEXT('.')) : nullptr;
        if (hostDot && hostDot > s && !HasExtension(hostDot, DefaultMapExt) && !HasExtension(hostDot, DefaultSaveExt)) {
            const TCHAR* const slash = FindChar(s, TEXT('/'));
            FString host = slash ? Until(s, slash) : FString(s);
            if (const TCHAR* const port = FindChar(*host, TEXT(':'))) {
                url.Port = appAtoi(port + 1);
                host = Until(*host, port);
            }
            url.Host = host;
            url.Map = url.Protocol == DefaultProtocol ? DefaultMap : FString(TEXT(""));
            isHostGiven = 1;
            s = slash ? slash + 1 : nullptr;
        }
    }

    // the player stays who it is
    if (type == TRAVEL_Absolute && base && url.Protocol == DefaultProtocol) {
        for (INT i = 0; i < base->Op.Num(); i++) {
            const TCHAR* const option = *base->Op(i);
            for (const TCHAR* const kept :
                {TEXT("Name="), TEXT("Team="), TEXT("Class="), TEXT("Skin="), TEXT("Face="), TEXT("Voice="), TEXT("OverrideClass=")}) {
                if (appStrnicmp(option, kept, appStrlen(kept)))
                    continue;
                const TCHAR* const equals = FindChar(option, TEXT('='));
                if (!appStrcmp(GetURLOption(url, *Until(option, equals + 1), TEXT("")), TEXT("")))
                    url.Op.AddItem(base->Op(i));
                break;
            }
        }
    }

    if (s && *s) {
        if (url.Protocol == DefaultProtocol) {
            isMapGiven = 1;
            if (const TCHAR* const slash = FindChar(s, TEXT('/'))) {
                const TCHAR* const second = FindChar(slash + 1, TEXT('/'));
                if (second && second[1])
                    return invalid();
                url.Portal = second ? Until(slash + 1, second) : FString(slash + 1);
                url.Map = Until(s, slash);
            } else {
                url.Map = s;
            }
        } else {
            url.Map = s;
        }
    }
    if (HasSpace(url.Protocol) || HasSpace(url.Host) || HasSpace(url.Portal) || (!isHostGiven && !isMapGiven && !url.Op.Num()))
        return invalid();
    return url;
}

// 8242e1e0
FString URLToString(const FURL& url, UBOOL bFullyQualified)
{
    FString text;
    if (url.Protocol != DefaultProtocol || bFullyQualified) {
        text = url.Protocol + TEXT(":");
        if (url.Host != DefaultHost)
            text += TEXT("//");
    }
    if (url.Host != DefaultHost || url.Port != DefaultPort) {
        text += *url.Host;
        if (url.Port != DefaultPort) {
            text += TEXT(":");
            text += *Printf(TEXT("%i"), url.Port);
        }
        text += TEXT("/");
    }
    text += *url.Map;
    for (INT i = 0; i < url.Op.Num(); i++) {
        text += TEXT("?");
        text += *url.Op(i);
    }
    if (url.Portal.Len() > 0) {
        text += TEXT("#");
        text += *url.Portal;
    }
    return text;
}

// 8242e440
UBOOL IsLocalInternalURL(const FURL& url) { return url.Protocol == DefaultProtocol && !url.Host.Len(); }

// the length of the name with its equals sign, or of the whole text and its end without one
static INT NameLength(const TCHAR* option)
{
    INT n = 0;
    while (option[n] && option[n] != TEXT('='))
        n++;
    return n + 1;
}

// 8242e4b0
void AddURLOption(FURL& url, const TCHAR* option)
{
    const INT length = NameLength(option);
    for (INT i = 0; i < url.Op.Num(); i++)
        if (!appStrnicmp(*url.Op(i), option, length)) {
            url.Op(i) = option;
            return;
        }
    url.Op.AddItem(FString(option));
}

// 8242ea20
const TCHAR* GetURLOption(const FURL& url, const TCHAR* match, const TCHAR* defaultValue)
{
    const INT length = appStrlen(match);
    for (INT i = 0; i < url.Op.Num(); i++)
        if (!appStrnicmp(*url.Op(i), match, length))
            return *url.Op(i) + length;
    return defaultValue;
}

// 8242e7c0
void LoadURLConfig(FURL& url, const TCHAR* section, const TCHAR* filename)
{
    TArray<FString> options;
    GConfig->GetSection(section, options, filename);
    for (INT i = 0; i < options.Num(); i++)
        AddURLOption(url, *options(i));
}

// 8242e8b0
void SaveURLConfig(const FURL& url, const TCHAR* section, const TCHAR* item, const TCHAR* filename)
{
    const INT itemLength = appStrlen(item);
    for (INT i = 0; i < url.Op.Num(); i++) {
        const TCHAR* const option = *url.Op(i);
        const INT length = NameLength(option);
        if (length - 1 == itemLength && option[itemLength] == TEXT('=') && !appStrnicmp(option, item, itemLength))
            GConfig->SetString(section, item, option + length, filename);
    }
}

// 8242e990
UBOOL HasURLOption(const FURL& url, const TCHAR* option)
{
    for (INT i = 0; i < url.Op.Num(); i++)
        if (!appStricmp(*url.Op(i), option))
            return 1;
    return 0;
}

// 8242e608: takes the options that start with the text away, from the configuration too
void RemoveURLOption(FURL& url, const TCHAR* option, const TCHAR* section, const TCHAR* filename)
{
    if (!option)
        return;
    const INT length = appStrlen(option);
    for (INT i = url.Op.Num() - 1; i >= 0; i--) {
        if (appStricmp(*url.Op(i).Left(length), option))
            continue;
        FConfigSection* const values = GConfig->GetSectionPrivate(section ? section : TEXT("DefaultPlayer"), 0, 0, filename ? filename : GGameIni);
        if (values && values->Remove(option) > 0)
            GConfig->Flush(0, filename ? filename : GGameIni);
        url.Op.Remove(i);
    }
}

// 82426c38
void UGameEngine::SetClientTravel(const TCHAR* nextURL, BYTE travelType)
{
    TravelURL = nextURL;
    TravelType = travelType;
    // a client that goes elsewhere is no longer a listen server
    if (HasURLOption(LastURL, TEXT("Listen")))
        RemoveURLOption(LastURL, TEXT("Listen"), nullptr, nullptr);
}
