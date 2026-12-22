// memory from the system. each platform writes its own.
#include "UnMalloc.h"

BYTE* SystemPages::Base;

void* SystemPages::Allocate(DWORD bytes) { NOT_PORTED(0x82612770); }
void SystemPages::Free(void* memory) { NOT_PORTED(0x82612658); }
void* SystemPages::AllocatePhysical(DWORD bytes, ECache cache) { NOT_PORTED(0x826126c0); }
void SystemPages::FreePhysical(void* memory) { NOT_PORTED(0x82612758); }
