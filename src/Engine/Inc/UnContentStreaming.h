// decides which mips of the textures are in memory.
#pragma once

#include "EngineClasses.h"

// what texture streaming goes by, one for each player
struct FStreamingViewInfo {
    FVector ViewOrigin;
    FLOAT ScreenSize;
    FLOAT FOVScreenSize;
};
extern TArray<FStreamingViewInfo> GStreamingViewInfos; // 82c0cb48, empty again after each tick

class FStreamingManagerBase {
public:
    virtual ~FStreamingManagerBase() = default;                             // 0x00
    virtual void Tick(FLOAT deltaTime) = 0;                                 // 0x04
    virtual void BlockTillAllRequestsFinished() = 0;                        // 0x08
    virtual void NotifyLevelChange() = 0;                                   // 0x0c
};

// passes everything on to its managers (0x14 bytes, 820bc2cc)
class FStreamingManagerCollection : public FStreamingManagerBase {
public:
    void Tick(FLOAT deltaTime) override;
    void BlockTillAllRequestsFinished() override;
    void NotifyLevelChange() override;
    void AddStreamingManager(FStreamingManagerBase* manager) { StreamingManagers.AddItem(manager); }

private:
    TArray<FStreamingManagerBase*> StreamingManagers; // 0x04, not owned
    INT NumIterations = 1;                            // 0x10, of the next tick
};
extern FStreamingManagerCollection* GStreamingManager; // 82be81e4

// knows how many mips a texture needs for its use
class FStreamingHandlerTextureBase {
public:
    virtual ~FStreamingHandlerTextureBase() = default;
    // INDEX_NONE when it does not know the texture
    virtual INT GetWantedMips(UTexture2D* texture, const TArray<FStreamingViewInfo>& views, FLOAT fudgeFactor, INT maxMips) = 0; // 0x00
};

// textures of static meshes, by the distance of their instances in the levels (820bc2dc)
class FStreamingHandlerTextureStatic final : public FStreamingHandlerTextureBase {
public:
    INT GetWantedMips(UTexture2D* texture, const TArray<FStreamingViewInfo>& views, FLOAT fudgeFactor, INT maxMips) override;
};
// textures a level wants in full (820bc2e0)
class FStreamingHandlerTextureLevelForced final : public FStreamingHandlerTextureBase {
public:
    INT GetWantedMips(UTexture2D* texture, const TArray<FStreamingViewInfo>& views, FLOAT fudgeFactor, INT maxMips) override;
};
// all others, by the time they were last seen
class FStreamingHandlerTextureLastRender final : public FStreamingHandlerTextureBase {
public:
    INT GetWantedMips(UTexture2D* texture, const TArray<FStreamingViewInfo>& views, FLOAT fudgeFactor, INT maxMips) override;
};

// looks at a tenth of the streamable textures in each tick (0x74 bytes, 82106f70)
class FStreamingManagerTexture final : public FStreamingManagerBase {
public:
    FStreamingManagerTexture(); // 82445840
    void Tick(FLOAT deltaTime) override;
    void BlockTillAllRequestsFinished() override;
    void NotifyLevelChange() override;
    void AddTextureStreamingHandler(FStreamingHandlerTextureBase* handler) { TextureStreamingHandlers.AddItem(handler); } // 824f8ed0

private:
    INT GetWantedMips(UTexture2D* texture) const;

    TArray<FStreamingHandlerTextureBase*> TextureStreamingHandlers; // 0x04, not owned
    INT RemainingTicksToDisregardWorldTextures = 0; // 0x10
    INT RemainingTicksToSuspendActivity = 0;        // 0x14
    FLOAT FudgeFactor = 1.f;                        // 0x18, above 1 textures get smaller earlier
    FLOAT FudgeFactorRateOfChange = 0.f;            // 0x1c, for each second
    DOUBLE LastLevelChangeTime = 0.0;               // 0x20
    UBOOL bUseMinRequestedLimit = 0;                // 0x28, after a level change small mips come first
    // bytes that are free in the texture memory
    INT HysteresisLimit = 0;     // 0x2c
    INT DropMipLevelsLimit = 0;  // 0x30
    INT StopIncreasingLimit = 0; // 0x34
    INT StopStreamingLimit = 0;  // 0x38
    FLOAT FudgeFactorIncreaseRateOfChange = 0.f; // 0x3c
    FLOAT FudgeFactorDecreaseRateOfChange = 0.f; // 0x40
    INT MinRequestedMipsToConsider = 0;          // 0x44
    FLOAT MinTimeToGuaranteeMinMipCount = 0.f;   // 0x48
    FLOAT MaxTimeToGuaranteeMinMipCount = 0.f;   // 0x4c
    // counted over one round through all textures
    INT NumStreamingTextures = 0;        // 0x50
    INT NumRequestsInCancelationPhase = 0; // 0x54
    INT NumRequestsInUpdatePhase = 0;    // 0x58
    INT NumRequestsInFinalizePhase = 0;  // 0x5c
    INT TotalIntermediateTexturesSize = 0; // 0x60
    INT NumIntermediateTextures = 0;     // 0x64
    INT TotalStreamingTexturesSize = 0;  // 0x68
    INT TotalStreamingTexturesMaxSize = 0; // 0x6c
    INT NumTexturesIncreasing = 0;       // 0x70
};
