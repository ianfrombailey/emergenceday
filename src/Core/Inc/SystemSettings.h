// what the machine is set to.
#pragma once

#include "UnTypes.h"

namespace SystemSettings {
void Init();          // 8245d248: random seed and the size of the drawing buffers
extern void (*ReadDeviceSettings)(); // the part that belongs to the graphics device, set by its owner
DWORD GetLanguage();  // 826125c8, numbered as on the console: 1 is english
UBOOL IsInEurope();   // with 82ac61e4
UBOOL IsInNorthAmerica();
// the buttons that are held, in the bits of the console. 0 without that controller. (826127c8)
UBOOL GetControllerButtons(DWORD index, WORD& buttons);
// a named part of the program file. 0 when there is none. (82613288)
UBOOL GetProgramSection(const char* name, const BYTE*& data, DWORD& size);
}
