// the options of an address: reading, changing and keeping them in the configuration.
#include "UnConfig.h"
#include "UnWorld.h"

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
