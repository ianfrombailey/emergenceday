// the window of the console: the client, its viewports, and the controllers with their motors.
#pragma once

#include "UnClient.h"
#include "UnMap.h"
#include "UnViewport.h"
#include "UnViewportClient.h"

inline DWORD GetTypeHash(BYTE value) { return value; } // 8249c900

class UXenonClient;

void InitXenonSockets();

class FXenonViewport final : public FViewportFrame, public FViewport {
public:
    FXenonViewport(UXenonClient* client, FViewportClient* viewportClient, DWORD sizeX, DWORD sizeY); // 825a69b8
    ~FXenonViewport() override;                                                                      // 825a6b40

    // FViewportFrame
    FViewport* GetViewport() override { return this; }                                               // 82453910
    void Resize(DWORD sizeX, DWORD sizeY, UBOOL bFullscreen, INT posX, INT posY) override;           // 825a6bc0

    // FViewport
    DWORD GetSizeX() const override { return SizeX; }                        // 825a69a8
    DWORD GetSizeY() const override { return SizeY; }                        // 825a69b0
    void* GetWindow() override { return nullptr; }                           // 82790788
    void CaptureMouseInput(UBOOL bCapture) override {}
    UBOOL KeyState(FName key) const override;                                // 825a6be8
    void GetMousePos(FIntPoint& position) override {}
    void SetMouse(INT x, INT y) override {}
    UBOOL MouseHasMoved() override { return bMouseHasMoved; }                // 825a6998
    UBOOL IsFullscreen() const override { return 1; }                        // 823e2388
    FLOAT GetDesiredAspectRatio() const override { return DesiredAspectRatio; } // 825a69a0
    FViewportFrame* GetViewportFrame() override { return this; }             // 825a6bb8

    void ProcessInput(FLOAT deltaTime); // 825a6e78

private:
    static constexpr INT NumControllers = 4;
    static constexpr INT NumButtons = 16;
    static constexpr INT NumKeyCodes = 256;

    struct FControllerState {
        INT Values[NumButtons]{};             // 0x00, 255 is all the way down
        DOUBLE NextRepeatTimes[NumButtons]{}; // 0x40
    };

    void UpdateButton(INT button, INT controllerId, FName key, INT value, DOUBLE currentTime); // 825a6c98

    UXenonClient* Client;                         // 0x88
    DWORD SizeX;                                  // 0x8c
    DWORD SizeY;                                  // 0x90
    UBOOL KeyStates[NumKeyCodes]{};               // 0x94, no keyboard sets them
    UBOOL bMouseHasMoved = 0;                     // 0x494, the console never sets it
    FControllerState Controllers[NumControllers]; // 0x498
    FLOAT DesiredAspectRatio;                     // 0x798
};

class UXenonClient : public UClient { // 0x9c bytes
public:
    DECLARE_CLASS(UXenonClient, UClient, UObject, 0xc, "XeDrv", "Engine")

    TArray<FXenonViewport*> Viewports;     // 0x5c
    UEngine* Engine;                       // 0x68
    TMap<BYTE, FName> KeyMapVirtualToName; // 0x6c
    TMap<FName, BYTE> KeyMapNameToVirtual; // 0x80
    UClass* AudioDeviceClass;              // 0x94
    UAudioDevice* AudioDevice;             // 0x98

    UXenonClient();           // 8249b6d0
    void StaticConstructor(); // 8249bfc0
    void Serialize(FArchive& ar) override;
    void FinishDestroy() override;
    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override;
    void Init(UEngine* engine) override;
    void Tick(FLOAT deltaTime) override;
    void* CreateViewportFrame(FViewportClient* client, const TCHAR* title, INT sizeX, INT sizeY, UBOOL bFullscreen) override;
    void CloseViewport(FViewport* viewport) override;
    UAudioDevice* GetAudioDevice() override { return AudioDevice; } // 8249b638
    void ForceClearForceFeedback() override;
};

class UXnaForceFeedbackManager : public UForceFeedbackManager { // 0x50 bytes
public:
    DECLARE_CLASS(UXnaForceFeedbackManager, UForceFeedbackManager, APlayerController, 0xc, "XeDrv", "Engine")

    UXnaForceFeedbackManager(); // 825a64a0
    void ApplyForceFeedback(INT controllerId, FLOAT deltaTime) override;
    void ClearForceFeedback(INT controllerId) override;

private:
    void GetForceFeedbackAmplitudes(FLOAT deltaTime, WORD& left, WORD& right);                       // 825a65c8
    WORD EvaluateFunction(BYTE function, BYTE amplitude, FLOAT deltaTime, FLOAT duration) const;     // 825a6710
};

void AutoInitializeRegistrantsXeDrv();
