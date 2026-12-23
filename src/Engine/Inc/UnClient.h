// the window, the movie players and the commandlets that have no script.
#pragma once

#include "EngineClasses.h"
#include "UnMemory.h"

class UClient : public UObject, public FExec {
    DECLARE_CLASS(UClient, UObject, UObject, 0x10000005, "Engine", "Engine")

    FLOAT MinDesiredFrameRate;      // 0x40
    FLOAT DisplayGamma;             // 0x44
    FLOAT InitialButtonRepeatDelay; // 0x48
    FLOAT ButtonRepeatDelay;        // 0x4c
    UBOOL StartupFullscreen;        // 0x50
    INT StartupResolutionX;         // 0x54
    INT StartupResolutionY;         // 0x58

    void StaticConstructor();                 // 824a47e0
    void InitializeIntrinsicPropertyValues(); // 824a4978
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override { NOT_DECOMPILED(0x824a49b8); }
    virtual UAudioDevice* GetAudioDevice() { return nullptr; } // 0xe0, 82790788
    virtual void ForceClearForceFeedback() {}                  // 0xe4, the controllers of all players stop shaking
};

class UCodecMovieTheora : public UCodecMovie {
    DECLARE_CLASS(UCodecMovieTheora, UCodecMovie, UObject, 0x10000000, "Engine", "Engine")
};
class UCodecMovieWMV : public UCodecMovie {
    DECLARE_CLASS(UCodecMovieWMV, UCodecMovie, UObject, 0x10000000, "Engine", "Engine")
};

class UServerCommandlet : public UCommandlet {
    DECLARE_CLASS(UServerCommandlet, UCommandlet, UObject, 0x10000008, "Engine", "Engine")

    void InitializeIntrinsicPropertyValues(); // 82288698
    INT Main(const FString& params) override { NOT_DECOMPILED(0x82287d70); }
};
class USmokeTestCommandlet : public UCommandlet {
    DECLARE_CLASS(USmokeTestCommandlet, UCommandlet, UObject, 0x10000008, "Engine", "Engine")

    void InitializeIntrinsicPropertyValues(); // 82288698, one function for both
    INT Main(const FString& params) override { NOT_DECOMPILED(0x82287f10); }
};
