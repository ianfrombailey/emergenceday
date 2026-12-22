// the script interpreter's tables and the frame.
#include "UnScript.h"

Native GNatives[0x1000];
UProperty* GProperty;
BYTE* GPropAddr;
UObject* GPropObject;
DWORD GRuntimeUCFlags;

// slot 1 of the frame's vtable, not read yet
void FFrame::Serialize(const TCHAR* text, DWORD event) { NOT_DECOMPILED(0x00000000); }
