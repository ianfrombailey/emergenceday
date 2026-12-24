// a device that shows what a command prints in the console.
#pragma once

#include "EngineClasses.h"
#include "EngineNames.h"
#include "UnOutputDevices.h"

// 820f4b44: collects what a command prints, and shows it in the console and the log
class FConsoleOutputDevice : public FOutputDevice {
public:
    explicit FConsoleOutputDevice(UConsole* console) : Console(console) {}

    // 82380c38
    void Serialize(const TCHAR* text, DWORD event) override
    {
        Text += text;
        Text += TEXT("\n");
        GLog->Serialize(text, event);
        if (Console) {
            FString parm(text);
            Console->ProcessEvent(Console->FindFunctionChecked(ENGINE_OutputText), &parm);
        }
    }

    FString Text;      // 0x04
    UConsole* Console; // 0x10
};
