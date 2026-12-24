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
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override; // 824a49b8
    virtual void Init(UEngine* engine) {}                      // 0xc8, 82482408
    virtual void Tick(FLOAT deltaTime) {}                      // 0xcc, 82482408
    // the window with its viewport, null when there is none
    virtual void* CreateViewportFrame(FViewportClient* client, const TCHAR* title, INT sizeX, INT sizeY, UBOOL bFullscreen) { return nullptr; } // 0xd4
    virtual void CloseViewport(FViewport* viewport) {}         // 0xdc
    virtual UAudioDevice* GetAudioDevice() { return nullptr; } // 0xe0, 82790788
    virtual void ForceClearForceFeedback() {}                  // 0xe4, the controllers of all players stop shaking
};

class UCodecMovieTheora : public UCodecMovie {
    DECLARE_CLASS(UCodecMovieTheora, UCodecMovie, UObject, 0x10000000, "Engine", "Engine")
};
class UCodecMovieWMV : public UCodecMovie {
    DECLARE_CLASS(UCodecMovieWMV, UCodecMovie, UObject, 0x10000000, "Engine", "Engine")

    void* Movie;          // 0x40, the decoder
    DWORD MovieSizeX;     // 0x44
    DWORD MovieSizeY;     // 0x48
    FLOAT FrameRate;      // 0x4c
    DWORD Milliseconds;   // 0x50
    void* File;           // 0x54, null when the movie is in memory
    DWORD FileOffset;     // 0x60
    DWORD MovieBytes;     // 0x64
    void* MovieData;      // 0x68, owned
    UBOOL bIsOpen;        // 0x6c

    void FinishDestroy() override;                                       // 825b1b18
    DWORD GetSizeX() override { return MovieSizeX; }                     // 827e6898
    DWORD GetSizeY() override { return MovieSizeY; }                     // 827dabb0
    BYTE GetFormat() override { return PF_A8R8G8B8; }                    // 823820e8
    FLOAT GetFrameRate() override { return FrameRate; }                  // 825b19e0
    UBOOL Open(void* source, DWORD size) override;                       // 825b1af8
    UBOOL Open(const FString& file, DWORD offset, DWORD size) override;  // 825b19e8
    void Close() override;                                               // 825b1b68
    void ResetStream() override { CreateDecoder(); }                     // 825b1bd8
    FLOAT GetMovieTime() override;                                       // 825b1be0
    UBOOL GetFrameData(void* dest, DWORD size) override;                 // 825b1c48

private:
    UBOOL CreateDecoder(); // 825b1c78, from the start of the movie
};

class UServerCommandlet : public UCommandlet {
    DECLARE_CLASS(UServerCommandlet, UCommandlet, UObject, 0x10000008, "Engine", "Engine")

    void InitializeIntrinsicPropertyValues(); // 82288698
    INT Main(const FString& params) override; // 82287d70
};
class USmokeTestCommandlet : public UCommandlet {
    DECLARE_CLASS(USmokeTestCommandlet, UCommandlet, UObject, 0x10000008, "Engine", "Engine")

    void InitializeIntrinsicPropertyValues(); // 82288698, one function for both
    INT Main(const FString& params) override; // 82287f10
};
