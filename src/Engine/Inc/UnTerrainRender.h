// the vertices and indices of a piece of terrain, and what draws them.
#pragma once

#include "UnTerrain.h"
#include "UnParticleRender.h"
#include "UnVertexFactory.h"

struct FTerrainObject;

// colours are replaced, as for all solid things
void RHISetOpaqueBlendState(FCommandContextRHI* context); // 82493908, 8254ed40

inline ATerrain* GetTerrain(const UTerrainComponent* component) { return Cast<ATerrain>(component->Owner); } // 824c83f8
inline TArray<FTerrainMaterialMask>& GetBatchMaterials(UTerrainComponent* component)
{
    return reinterpret_cast<TArray<FTerrainMaterialMask>&>(component->BatchMaterials);
}
UBOOL IsTerrainPatchVisible(const UTerrainComponent* component, INT patchX, INT patchY); // no hole
INT GetTerrainPatchBatch(const UTerrainComponent* component, INT patchX, INT patchY);

// the console reads the first four bytes as one word
struct FTerrainVertex {
    // in this order in memory: the device reads the four bytes from the last to the first
    BYTE ZHigh, ZLow;
    BYTE Y, X;            // in steps of the current tessellation
    FLOAT Displacement;   // 0x04
    short GradientX;      // 0x08
    short GradientY;      // 0x0a
};
static_assert(sizeof(FTerrainVertex) == 0xc);

// vtable 82131e54
class FTerrainVertexBuffer : public FVertexBuffer {
public:
    FTerrainVertexBuffer(UTerrainComponent* component, INT maxTessellation, UBOOL dynamic)
        : bDynamic(dynamic), Component(component), MaxTessellation(maxTessellation), bRepackRequired(dynamic)
    {
    }
    void InitDynamicRHI() override;    // 825abec8
    void ReleaseDynamicRHI() override; // 825abf98
    void InitRHI() override;           // 825abde8
    FString GetFriendlyName() const override { return TEXT("Terrain component vertices"); } // 825aa128
    void SetCurrentTessellation(INT tessellation); // 825aa160
    virtual void FillData(INT tessellation);       // 0x20, 825ac028

    UBOOL bDynamic;               // 0x18
    UTerrainComponent* Component; // 0x1c
    INT MaxTessellation;          // 0x20
    INT MaxVertexCount = 0;       // 0x24
    INT CurrentTessellation = -1; // 0x28
    INT VertexCount = 0;          // 0x2c
    UBOOL bRepackRequired;        // 0x30

private:
    INT CountVertices(INT tessellation) const;
};
// one quad for a patch, vtable 82131e78
class FTerrainFullVertexBuffer final : public FTerrainVertexBuffer {
public:
    explicit FTerrainFullVertexBuffer(UTerrainComponent* component) : FTerrainVertexBuffer(component, 1, 0) {}
    void InitDynamicRHI() override {}
    void ReleaseDynamicRHI() override {}
    FString GetFriendlyName() const override { return TEXT("Terrain FULL component vertices"); } // 825aa190
};

// the triangles of the patches with one set of materials. a patch joins its neighbours without gaps when they have other
// tessellation. vtable 82131e34
class FTerrainTessellationIndexBuffer final : public FIndexBuffer {
public:
    FTerrainTessellationIndexBuffer(FTerrainObject* object, INT maxTessellation, INT batchIndex, UBOOL deferredFill);
    ~FTerrainTessellationIndexBuffer() override { FIndexBuffer::ReleaseRHI(); } // 825adc50
    void InitDynamicRHI() override;    // 825ac508
    void ReleaseDynamicRHI() override; // 825ac5e8
    void InitRHI() override;           // 825ac410
    void FillData();                   // 0x1c, 825acca8
    void SetCurrentTessellation(INT tessellation);
    INT DetermineTriangleCount(INT batchIndex);                         // 825ac840
    DWORD GetVertexIndex(INT patchX, INT patchY, INT x, INT y) const;    // 825ac678

    FTerrainObject* TerrainObject; // 0x18
    INT MaxTessellation;           // 0x1c
    INT CurrentTessellation;       // 0x20
    INT NumTriangles = 0;          // 0x24
    INT MaxSize = 0;               // 0x28, bytes
    INT BatchIndex;                // 0x2c
    UBOOL bRepackRequired = 0;     // 0x30
    UBOOL bDeferredFill;           // 0x34
    INT PatchStride;               // 0x38, vertices of a patch
    INT RowStride;                 // 0x3c, vertices of a row of patches
    UBOOL bDynamic = 0;            // 0x40

private:
    void DetermineMaxSize(); // 825ac6f8
    void CreateAndFill();
    void StitchEdge(WORD*& destination, DWORD edgeTessellation, DWORD tessellation, INT patchX, INT patchY, INT neighborX,
                    INT neighborY, DWORD innerX, DWORD innerY, DWORD deltaX, DWORD deltaY, DWORD order) const; // 825aca88
};
// two triangles for each patch, vtable 82131e9c
class FTerrainFullIndexBuffer final : public FIndexBuffer {
public:
    explicit FTerrainFullIndexBuffer(FTerrainObject* object);
    void InitRHI() override; // 825ae830
    FString GetFriendlyName() const override { return TEXT("Terrain component indices (full batch)"); } // 825aa370

    FTerrainObject* TerrainObject; // 0x18
    INT SectionSizeX, SectionSizeY; // 0x1c
    INT NumTriangles = -1;         // 0x24
};

// vtable 82131dbc
class FTerrainVertexFactory : public FVertexFactory {
public:
    static FVertexFactoryType StaticType;
    FVertexFactoryType* GetType() const override { return &StaticType; } // 825b0bf0
    void InitRHI() override; // 825e0cb8

    struct FDataType {
        FVertexStreamComponent Position;     // 0xa4
        FVertexStreamComponent Displacement; // 0xac
        FVertexStreamComponent Gradient;     // 0xb4
    } Data;
    const FTerrainObject* TerrainObject = nullptr; // 0xbc
    INT TessellationLevel = 1;                     // 0xc0
};
// with the place of the decal that is being drawn, vtable 82131ddc
class FTerrainDecalVertexFactory final : public FTerrainVertexFactory {
public:
    static FVertexFactoryType StaticType; // 82c0e7dc
    FVertexFactoryType* GetType() const override { return &StaticType; } // 825b0be0
    void SetDecal(const FDecalState& state);

    FMatrix DecalMatrix;         // 0xd0
    FVector DecalLocation;       // 0x110
    FVector2D DecalOffset;       // 0x11c
};
void SetVertexFactoryData(FTerrainVertexFactory* factory, const FTerrainVertexFactory::FDataType& data); // 825b0450, 825b05c0

// the device objects of a component, shared by its proxies. vtable 82131da4
struct FTerrainObject final : FDeferredCleanupInterface {
    FTerrainObject(UTerrainComponent* component, INT maxTessellation); // 825aa1d0
    ~FTerrainObject();                                                 // 825ad8c8
    void FinishCleanup() override { delete this; }
    void InitResources();    // 0x08, 825addf8
    void ReleaseResources(); // 0x0c, 825ae4a8
    // 825ae568: makes the buffers again when the tessellation is another one or asked for
    UBOOL UpdateTessellation(INT tessellation, UBOOL bForce);
    FTerrainVertexFactory* GetVertexFactory() const { return VertexFactory; } // 825ae560
    BYTE GetTessellationLevel(INT patchX, INT patchY) const { return TessellationLevels[(patchY + 1) * (SectionSizeX + 2) + patchX + 1]; }

    UBOOL bReleased = 0;                           // 0x08
    UTerrainComponent* Component;                  // 0x0c
    INT SectionSizeX, SectionSizeY;                // 0x10
    INT SectionBaseX, SectionBaseY;                // 0x18
    INT NumVerticesX, NumVerticesY;                // 0x20
    INT MaxTessellation;                           // 0x28
    FLOAT TerrainZScale;                           // 0x2c
    FLOAT TessellationDistanceScale;               // 0x30
    INT StaticLightingResolution;                  // 0x34
    FVector2D ShadowCoordinateBias{};              // 0x38
    FVector2D ShadowCoordinateScale{};             // 0x40
    BYTE* TessellationLevels = nullptr;            // 0x48, of each patch and the ones around
    FTerrainVertexFactory* VertexFactory = nullptr;           // 0x4c
    FTerrainDecalVertexFactory* DecalVertexFactory = nullptr; // 0x50
    FTerrainVertexBuffer* VertexBuffer = nullptr;             // 0x54
    TArray<FTerrainTessellationIndexBuffer*> IndexBuffers;    // 0x58, for each batch
    FTerrainVertexFactory FullVertexFactory;                  // 0x70
    FTerrainDecalVertexFactory FullDecalVertexFactory;        // 0x140
    FTerrainFullVertexBuffer* FullVertexBuffer = nullptr;     // 0x270
    FTerrainFullIndexBuffer* FullIndexBuffer = nullptr;       // 0x274

private:
    void InitTessellationLevels(); // 825adcc8
};
