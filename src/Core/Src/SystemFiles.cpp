// files of the system. each platform writes its own.
#include "UnFileManager.h"

void* SystemFiles::OpenRead(const TCHAR* path) { NOT_PORTED(0x82611e90); }
void* SystemFiles::OpenWrite(const TCHAR* path, ECreate how, UBOOL allowRead) { NOT_PORTED(0x82611e90); }
DWORD SystemFiles::Read(void* file, void* data, DWORD bytes) { NOT_PORTED(0x82612390); }
UBOOL SystemFiles::Write(void* file, const void* data, DWORD bytes) { NOT_PORTED(0x826120c8); }
UBOOL SystemFiles::Seek(void* file, INT position) { NOT_PORTED(0x827a8168); }
INT SystemFiles::SeekEnd(void* file) { NOT_PORTED(0x827a8168); }
INT SystemFiles::Size(void* file) { NOT_PORTED(0x82612328); }
UBOOL SystemFiles::Close(void* file) { NOT_PORTED(0x82612078); }
UBOOL SystemFiles::IsReadOnly(const TCHAR* path) { NOT_PORTED(0x827a8560); }
void SystemFiles::ClearReadOnly(const TCHAR* path) { NOT_PORTED(0x827a8f48); }
UBOOL SystemFiles::Delete(const TCHAR* path, UBOOL& notFound) { NOT_PORTED(0x827a8468); }
UBOOL SystemFiles::Copy(const TCHAR* from, const TCHAR* to, UBOOL replace) { NOT_PORTED(0x827a8f28); }
UBOOL SystemFiles::Move(const TCHAR* from, const TCHAR* to) { NOT_PORTED(0x827a8928); }
UBOOL SystemFiles::MakeDirectory(const TCHAR* path) { NOT_PORTED(0x827a8a88); }
UBOOL SystemFiles::DeleteDirectory(const TCHAR* path, UBOOL& notFound) { NOT_PORTED(0x827a8ba8); }
void SystemFiles::Find(const TCHAR* wildcard, TArray<FFound>& found) { NOT_PORTED(0x827a8b18); }
