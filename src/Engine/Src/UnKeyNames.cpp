#include "UnKeyNames.h"

#define X(name) FName KEY_##name;
KEY_NAMES(X)
#undef X
#define X(name) FName UIKEY_##name;
UIKEY_NAMES(X)
#undef X

// the first part of UEngine::Init
void RegisterKeyNames()
{
#define X(name) KEY_##name = FName(TEXT(#name), FNAME_Add);
    KEY_NAMES(X)
#undef X
}

// 822f0ba0
void RegisterUIKeyNames()
{
#define X(name) UIKEY_##name = FName(TEXT(#name), FNAME_Add);
    UIKEY_NAMES(X)
#undef X
}
