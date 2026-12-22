#include "EngineNames.h"

#define X(name) FName ENGINE_##name;
ENGINE_NAMES(X)
#undef X

// 8227fc50
void RegisterEngineNames()
{
#define X(name) ENGINE_##name = FName(TEXT(#name), FNAME_Add);
    ENGINE_NAMES(X)
#undef X
}
