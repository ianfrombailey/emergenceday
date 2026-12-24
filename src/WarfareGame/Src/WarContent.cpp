#include "WarContent.h"
#include "Decomp.h"

DWORD XContentCreate(DWORD user, const char* root, const FContentData& data, DWORD flags) { NOT_PORTED(0x82611900); }
DWORD XContentClose(const char* root) { NOT_PORTED(0x82611858); }
DWORD XContentDelete(DWORD user, const FContentData& data) { NOT_PORTED(0x82611850); }
DWORD XContentGetCreator(DWORD user, const FContentData& data, UBOOL& isCreator) { NOT_PORTED(0x82611860); }
DWORD XContentCreateEnumerator(DWORD user, DWORD device, DWORD type, DWORD flags, DWORD count, DWORD& bufferSize, void*& handle) { NOT_PORTED(0x82611868); }
DWORD XContentEnumerate(void* handle, void* buffer, DWORD bufferSize, DWORD& count) { NOT_PORTED(0x826120b0); }
UBOOL ContentFileExists(const char* path) { NOT_PORTED(0x82611e90); }
DWORD ReadContentFile(const char* path, void*& data, DWORD& size) { NOT_PORTED(0x82612390); }
void WriteContentFile(const char* path, const void* data, DWORD size) { NOT_PORTED(0x826120c8); }
DWORD XNetGetTitleXnAddr(FTitleNetAddress& address) { NOT_PORTED(0x826ba108); }
