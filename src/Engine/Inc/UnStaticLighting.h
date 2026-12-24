// light and shadow that is traced once and kept: the samples of a surface before they are packed.
#pragma once

#include "UnLightMap.h"

// how the static light of the actors and components is built
struct FLightingCacheOptions {
    INT Unknown0 = 0;
    INT Unknown4 = 0;
    UBOOL bKeepCache = 0; // 0x08, the lights that do not reach a terrain are kept
    INT UnknownC[3] = {};
    UBOOL bHighQuality = 0; // 0x18, traces every sample of a level's surfaces and not one for each four
};

// the three directions a light map keeps light for, in tangent space. (82bfaaf0, 82abc898)
extern const FVector LightMapBasis[NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS];

struct FLightSample {
    FVector Coefficients[NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS]{}; // 0x00, red, green and blue
    UBOOL bIsMapped = 0;                                          // 0x24

    // 82528af8
    void AddLight(const FLinearColor& intensity, const FVector& direction);
};
struct FLightMapData2D {
    TArray<FGuid> LightGuids;   // 0x00
    TArray<FLightSample> Data;  // 0x0c
    INT SizeX, SizeY;           // 0x18

    FLightMapData2D(INT sizeX, INT sizeY); // 824c8ec8
    FLightSample& operator()(INT x, INT y) { return Data(SizeX * y + x); }
};

// the same for the vertices of a mesh
struct FLightMapData1D {
    TArray<FGuid> LightGuids;  // 0x00
    TArray<FLightSample> Data; // 0x0c

    explicit FLightMapData1D(INT numVertices) { Data.AddZeroed(numVertices); }
};

struct FShadowSample {
    FLOAT Visibility = 0.f;
    UBOOL bIsMapped = 0;
};
struct FShadowMapData2D {
    TArray<FShadowSample> Data; // 0x04
    INT SizeX, SizeY;           // 0x10

    FShadowMapData2D(INT sizeX, INT sizeY); // 824c8e18
    virtual FLOAT GetSizeX() const { return static_cast<FLOAT>(SizeX); } // 824c8e98
    virtual FLOAT GetSizeY() const { return static_cast<FLOAT>(SizeY); } // 824c8eb0
    virtual ~FShadowMapData2D() = default;
    FShadowSample& operator()(INT x, INT y) { return Data(SizeX * y + x); }
};

struct FQuantizedShadowSample {
    BYTE Visibility;
    BYTE Coverage;
};
// a shadow map that waits for a place in a texture
struct FShadowMapAllocation {
    UShadowMap2D* ShadowMap;             // 0x00
    const UMaterialInstance* Material;   // 0x04
    UObject* Outer;                      // 0x08
    FGuid LightGuid;                     // 0x0c
    INT SizeX, SizeY;                    // 0x24
    TArray<FQuantizedShadowSample> Data; // 0x2c
};
extern TIndirectArray<FShadowMapAllocation> PendingShadowMaps; // 82c0d7a8

// 82538978: packs the samples and lets the map wait for its texture
UShadowMap2D* CreateShadowMap2D(UObject* outer, const FShadowMapData2D& data, const FGuid& lightGuid,
    const UMaterialInstance* material = nullptr);

// 82528e48: packs the light of the vertices of a mesh, data changes
FLightMap* CreateLightMap1D(UObject* owner, FLightMapData1D& data);
// 82538c18: the console drops the samples of new maps, only cooked ones have them
class UShadowMap1D* CreateShadowMap1D(UObject* outer, const FGuid& lightGuid, const TArray<FLOAT>& samples);

// 823765f0: the lights of the world's actors with light that is built into a primitive. bOnlyStatic leaves out those whose shadows on it move
void GetRelevantLights(UPrimitiveComponent* primitive, UBOOL bOnlyStatic, TArray<ULightComponent*>& lights);
