// the solid geometry of a level or a brush.
#pragma once

#include "EngineClasses.h"
#include "UnRenderResource.h"
#include "UnStaticMesh.h"

// an array that tells the editor's undo about its owner
template <class T>
struct TTransArray : TArray<T> {
    UObject* Owner = nullptr; // 0x0c

    explicit TTransArray(UObject* owner) : Owner(owner) {}
};

struct FPoly {
    FVector Base;                // 0x00
    FVector Normal;              // 0x0c
    FVector TextureU;            // 0x18
    FVector TextureV;            // 0x24
    TArray<FVector> Vertices;    // 0x30
    DWORD PolyFlags;             // 0x3c
    ABrush* Actor;               // 0x40
    UMaterialInstance* Material; // 0x44
    FName ItemName;              // 0x48
    INT iLink;                   // 0x50
    INT iBrushPoly;              // 0x54
    FLOAT ShadowMapScale;        // 0x5c

    enum ESide { SP_Coplanar, SP_Front, SP_Back, SP_Split };
    ESide SplitWithPlane(const FPlane& plane, FPoly* front, FPoly* back) const; // 82534f90
    INT Split(const FVector& normal, const FVector& base); // 82535360
    FLOAT Area() const; // 82534d80
};

class UPolys : public UObject {
    DECLARE_CLASS(UPolys, UObject, UObject, 0x10000000, "Engine", "Engine")

    TTransArray<FPoly> Element; // 0x3c

    UPolys() : Element(this) {} // 8252ed58
    void StaticConstructor();   // 82535478
    void Serialize(FArchive& ar) override; // 8252ee90
};

// a plane that splits space, with the polygon that lies on it (0x44 bytes)
struct FBspNode {
    FPlane Plane;                // 0x00
    QWORD ZoneMask;              // 0x10, the zones at or under the node
    INT iVertPool;               // 0x18
    INT iSurf;                   // 0x1c
    INT iVertexIndex;            // 0x20, in the vertex buffer
    WORD ComponentIndex;         // 0x24
    WORD ComponentNodeIndex;     // 0x26
    INT iBack;                   // 0x28
    INT iFront;                  // 0x2c
    INT iPlane;                  // 0x30, the next node on the same plane
    INT iCollisionBound;         // 0x34, the hull of a solid leaf in UModel::LeafHulls
    BYTE iZone[2];               // 0x38
    BYTE NumVertices;            // 0x3a
    BYTE NodeFlags;              // 0x3b
    INT iLeaf[2];                // 0x3c
};

// a polygon of a brush (0x34 bytes)
struct FBspSurf {
    UMaterialInstance* Material; // 0x00
    DWORD PolyFlags;             // 0x04
    INT pBase;                   // 0x08
    INT vNormal;                 // 0x0c
    INT vTextureU;               // 0x10
    INT vTextureV;               // 0x14
    INT iBrushPoly;              // 0x18
    ABrush* Actor;               // 0x1c
    FPlane Plane;                // 0x20
    FLOAT ShadowMapScale;        // 0x30
};
constexpr DWORD PF_TwoSided = 0x100;

struct FVert {
    INT pVertex;
    INT iSide;
    FVector2D ShadowTexCoord;
    FVector2D BackfaceShadowTexCoord;
};

struct FZoneProperties {
    AInfo* ZoneActor;
    FLOAT LastRenderTime;
    QWORD Connectivity;
    QWORD Visibility;
};

// a vertex as the device reads it (0x28 bytes)
struct FModelVertex {
    FVector Position;
    DWORD Tangents[3]; // packed
    FVector2D TexCoord;
    FVector2D ShadowTexCoord;
};
class FModelVertexBuffer : public FVertexBuffer {
public:
    TArray<FModelVertex> Vertices; // 0x1c

    void InitRHI() override; // 825c4c20
    FString GetFriendlyName() const override { return TEXT("BSP vertices"); } // 825c8f78
};

// the points of the nodes once as they are and once pushed away from the light
class FModelShadowVertexBuffer final : public FSkinShadowVertexBuffer {
public:
    explicit FModelShadowVertexBuffer(UModel* model) : FSkinShadowVertexBuffer(0.f, 0), Model(model) {}
    void InitRHI() override; // 825c4cd8
    FString GetFriendlyName() const override { return TEXT("BSP shadow vertices"); } // 825c8f40

private:
    UModel* Model; // 0xe0
};

// triangles with 32 bit indices, made on the console
class FRawIndexBuffer32 : public FIndexBuffer {
public:
    TArray<INT> Indices; // 0x18
#if defined(__vita__)
    // each part is drawn by itself, so its indices can count from its lowest vertex and fit 16 bits. Indices is empty then
    struct FPart {
        INT FirstIndex, BaseVertex;
    };
    TArray<FPart> Parts; // in the order of their indices
    TArray<WORD> NarrowIndices;

    INT GetBaseVertex(INT firstIndex) const override;
#endif

    void InitRHI() override; // 825921e0
};

class UModel : public UObject {
    DECLARE_CLASS(UModel, UObject, UObject, 0x10000000, "Engine", "Engine")

    static constexpr INT MaxZones = 64;

    UPolys* Polys;                      // 0x3c
    TTransArray<FBspNode> Nodes;        // 0x40
    TTransArray<FVert> Verts;           // 0x50
    TTransArray<FVector> Vectors;       // 0x60
    TTransArray<FVector> Points;        // 0x70
    TTransArray<FBspSurf> Surfs;        // 0x80
    TArray<INT> LeafHulls;              // 0x90
    TArray<INT> Leaves;                 // 0x9c
    TArray<INT> PortalNodes;            // 0xa8
    TMap<UMaterialInstance*, FRawIndexBuffer32*> MaterialIndexBuffers; // 0xb4
    FModelVertexBuffer VertexBuffer;    // 0xd0
    FLocalVertexFactory VertexFactory;  // 0xfc
    TArray<FMeshEdge> Edges;            // 0x1ec
    FModelShadowVertexBuffer ShadowVertexBuffer{ this }; // 0x1f8
    INT ReleaseResourcesFence = 0;      // 0x2dc
    UBOOL InvalidSurfaces = 0;          // 0x2e0
    INT NumVertices;                    // 0x2e4
    UBOOL RootOutside = 1;              // 0x2e8
    UBOOL Linked;                       // 0x2ec
    INT NumSharedSides;                 // 0x2f4
    INT NumZones;                       // 0x2f8
    FZoneProperties Zones[MaxZones];    // 0x2fc
    FBoxSphereBounds Bounds;            // 0x8fc

    UModel();                              // 8252f210
    void UpdateVertices();                 // 8252d6c0
    void StaticConstructor();              // 8252d298
    void Serialize(FArchive& ar) override; // 8252c930
    void PostLoad() override;              // 8252cbb0
    void InitResources();                  // 8252d528
    void ReleaseResources();               // 8252d470
    void Modify(UBOOL alwaysMarkDirty = 0) override; // 8252cdc0
    void BeginDestroy() override;          // 8252cd78
    UBOOL IsReadyForFinishDestroy() override { return ReleaseResourcesFence == 0; } // 8252cdb0
    void PostDuplicate() override;         // 8252cd28
    UBOOL Rename(const TCHAR* newName = nullptr, UObject* newOuter = nullptr, DWORD flags = 0) override; // 8252cc48
    void BuildShadowData();                // 8252dc38
    // takes everything out. the surfaces, points and vectors can stay
    void EmptyModel(INT emptySurfInfo, INT emptyPolys); // 8252cde8
};
