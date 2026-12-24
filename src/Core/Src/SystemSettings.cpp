#include "SystemSettings.h"

#include "Decomp.h"

namespace SystemSettings {
void Init() { NOT_PORTED(0x8245d248); }
DWORD GetLanguage() { NOT_PORTED(0x826125c8); }
UBOOL IsInEurope() { NOT_PORTED(0x82ac61e4); }
UBOOL IsInNorthAmerica() { NOT_PORTED(0x82ac61e4); }
UBOOL GetControllerButtons(DWORD, WORD&) { NOT_PORTED(0x826127c8); }
UBOOL GetProgramSection(const char* name, const BYTE*& data, DWORD& size) { NOT_PORTED(0x82613288); }
}
