// the script interpreter's tables and the frame.
#include "UnScript.h"

Native GNatives[MaxNatives];
UProperty* GProperty;
BYTE* GPropAddr;
UObject* GPropObject;
DWORD GRuntimeUCFlags;

// 82482408: this build drops what script logs through its frame
void FFrame::Serialize(const TCHAR* text, DWORD event) {}

void RegisterNatives(const FNativeFunction* natives)
{
    for (; natives->Name; natives++)
        GRegisterNative(natives->Token, natives->Function);
}

const void* FindNative(const FNativeFunction* natives, const char* name)
{
    for (; natives->Name; natives++)
        if (!strcmp(natives->Name, name))
            return &natives->Function;
    return nullptr;
}
