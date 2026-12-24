// starting the engine.
#pragma once

#include "UnFile.h"
#include "UnOutputDevice.h"

// sets the global objects up, reads the ini files and makes the first classes. (82331b60)
void appInit(const TCHAR* commandLine, FFileManager& files, FOutputDevice& debugOutput, FOutputDevice& error, FFeedbackContext& warn);
// takes a word off the front of a line. 0 when the line starts with another one. (8232e130)
UBOOL ParseCommand(const TCHAR** stream, const TCHAR* match);

FString GetConsoleLanguage(); // 8245d3e0

extern void (*GFlushStreaming)(); // 82bf7ab4
extern UBOOL GIsSilent;          // 82bf5250
extern UBOOL GIsTimeAvailable;   // 82bf7a7c, for the time in log lines
extern UBOOL GIsEpicInternal;    // 82bf7a8c
extern UBOOL GIsRequestingExit;  // 82bf525c
extern UBOOL GIsCriticalError;   // 82bf7ab0, all threads stop
