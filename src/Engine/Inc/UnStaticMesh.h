// a mesh without bones: its levels of detail, collision tree and materials.
#pragma once

#include "UnVertexFactory.h"
#include "EngineClasses.h"
#include "UnRenderResource.h"

constexpr INT MAX_TEXCOORDS = 4;
constexpr INT STATICMESH_VERSION = 0xf;

// a vertex as the device reads it. there are NumTexCoords pairs at the end.
struct FStaticMeshVertex {
    FVector Position;
    FLOAT ShadowExtrusion; // 1 in the second half of the buffer
    DWORD Tangents[3];     // packed
    FVector2D UVs[MAX_TEXCOORDS];
};

// the vertices of a mesh, each as long as the pairs it has. the device reads them where they are.
class FStaticMeshVertexArray {
public:
    FStaticMeshVertexArray() = default;
    FStaticMeshVertexArray(const FStaticMeshVertexArray&) = delete;
    FStaticMeshVertexArray& operator=(const FStaticMeshVertexArray&) = delete;
    ~FStaticMeshVertexArray() { Empty(); }

    void Empty(); // gives the memory back
    void Allocate(INT count, INT stride);
    INT Num() const { return Count; }
    INT GetStride() const { return Stride; }
    BYTE* GetData() { return Data; }
    // no more than its pairs may be read, and of a packed array only the position: the rest through Tangents and UV
    const FStaticMeshVertex& operator()(INT i) const { return *reinterpret_cast<const FStaticMeshVertex*>(Data + i * Stride); }
    FStaticMeshVertex& operator()(INT i) { return *reinterpret_cast<FStaticMeshVertex*>(Data + i * Stride); }
    // the three packed axes of a vertex
    const DWORD* Tangents(INT i) const { return reinterpret_cast<const DWORD*>(Data + i * Stride + TangentOffset); }
    FVector2D UV(INT i, INT channel) const;

    // port: the layout after packing. a pair is two floats, or two half floats where its bit is set in HalfPairs
    UBOOL IsPacked() const { return bPacked; }
    INT GetTangentOffset() const { return TangentOffset; }
    INT GetUVOffset(INT channel) const { return UVOffsets[channel]; }
    UBOOL IsHalfPair(INT channel) const { return HalfPairs >> channel & 1; }
    // takes a block from PhysicalAlloc holding count vertices in the layout given, in place of its own
    void TakePacked(BYTE* data, INT stride, INT tangentOffset, const BYTE* uvOffsets, BYTE halfPairs);

private:
    BYTE* Data = nullptr;
    INT Count = 0;
    INT Stride = 0;
    BYTE TangentOffset = 0x10;
    BYTE UVOffsets[MAX_TEXCOORDS] = {0x1c, 0x24, 0x2c, 0x34};
    BYTE HalfPairs = 0;
    UBOOL bPacked = 0;
};

class FStaticMeshVertexBuffer : public FVertexBuffer {
public:
    FStaticMeshVertexArray Vertices;    // 0x18, one of four classes on the console, by the number of pairs
    INT NumTexCoords = 0;               // 0x1c
    INT Stride = 0;                     // 0x24
    INT NumVertices = 0;                // 0x28, both halves if there are shadow volumes

    void Serialize(FArchive& ar); // 824501d0
    void InitRHI() override;      // 824502a0
    FString GetFriendlyName() const override { return TEXT("Static-mesh vertices"); } // 82456ad8
    void Init(const TArray<FStaticMeshVertex>& vertices, INT numTexCoords); // 8244fff8
    INT SerializeOldStreams(FArchive& ar);                                  // gives the number of vertices in one half
};

class FRawStaticIndexBuffer : public FIndexBuffer {
public:
    TArray<WORD> Indices;

    void InitRHI() override;
};

// thinned copies of an element's triangles, behind the mesh's own in its index buffer: the same vertices, fewer triangles, each
// level coarser than the one before. drawn when the mesh is small on screen. no triangles when the element has none of that level
struct FThinLevel {
    INT FirstIndex, NumTriangles;
    UBOOL bOrdered; // in the gpu's order as it came from the package
    UBOOL bFlat;    // stairs that became a ramp: not drawn, what is drawn before it goes on
};
constexpr INT ThinLevelCount = 3;
// radii of the mesh from which each level is drawn, before the detail bias
constexpr FLOAT ThinLevelFrom[ThinLevelCount] = {6.f, 16.f, 40.f};

struct FStaticMeshElement {
    UMaterialInstance* Material; // 0x00
    UBOOL EnableCollision;       // 0x10
    UBOOL OldEnableCollision;    // 0x14
    INT FirstIndex;              // 0x18
    INT NumTriangles;            // 0x1c
    INT MinVertexIndex;          // 0x20
    INT MaxVertexIndex;          // 0x24
#if defined(__vita__)
    FThinLevel Thin[ThinLevelCount]; // port: made when the mesh is set up
#endif
};

// an edge and the triangles at its sides
struct FMeshEdge {
    INT Vertices[2];
    INT Faces[2];
};

// a triangle as it was imported (0xfc bytes)
struct FStaticMeshTriangle {
    FVector Vertices[3];
    FVector2D UVs[3][8];
    FColor Colors[3];
    INT MaterialIndex;
    DWORD SmoothingMask;
    INT NumUVs;
};
struct FStaticMeshTriangleBulkData : FUntypedBulkData {
    INT GetElementSize() const override { return sizeof(FStaticMeshTriangle); }            // 8244fc70
    void SerializeElement(FArchive& ar, void* data, INT element) override;                 // 8244fc78
    // the layout of a triangle was another one before that version
    UBOOL RequiresSingleElementSerialization(FArchive& ar) override { return ar.ArVer < 0x10f; } // 8244ff40
};

class UStaticMesh;

// one level of detail
struct FStaticMeshRenderData {
    FStaticMeshVertexBuffer VertexBuffer;       // 0x00
    INT NumVertices = 0;                        // 0x2c, one half
    FRawStaticIndexBuffer IndexBuffer;          // 0x30
    FRawStaticIndexBuffer WireframeIndexBuffer; // 0x58
    TArray<FStaticMeshElement> Elements;        // 0x7c
    TArray<FMeshEdge> Edges;                    // 0x88
    TArray<BYTE> ShadowTriangleDoubleSided;     // 0x94
    FStaticMeshTriangleBulkData RawTriangles;   // 0xa0
    FLocalVertexFactory VertexFactory;             // 0xd0
    FLocalShadowVertexFactory ShadowVertexFactory; // 0x1c0

    void Serialize(FArchive& ar, UObject* owner); // 82450980
    void InitResources(const UStaticMesh* owner); // 82450e58
};

// null when the element has none of that level
inline const FThinLevel* FindThinLevel([[maybe_unused]] const FStaticMeshElement* element, [[maybe_unused]] INT level = 0)
{
#if defined(__vita__)
    if (element->Thin[level].NumTriangles)
        return &element->Thin[level];
#endif
    return nullptr;
}

struct FStaticMeshLODElement {
    UMaterialInstance* Material;
    UBOOL bEnableCollision;
};
struct FStaticMeshLODInfo {
    TArray<FStaticMeshLODElement> Elements;
};

class UStaticMesh : public UObject {
    DECLARE_CLASS(UStaticMesh, UObject, UObject, 0x10002040, "Engine", "Engine")

    TIndirectArray<FStaticMeshRenderData> LODModels{NoInit};  // 0x3c
    TArray<FStaticMeshLODInfo> LODInfo{NoInit};               // 0x48
    FLOAT LODDistanceRatio;                                   // 0x54
    FLOAT LODMaxRange;                                        // 0x58
    FRotator ThumbnailAngle;                                  // 0x5c
    FLOAT ThumbnailDistance;                                  // 0x68
    INT LightMapResolution;                                   // 0x6c
    INT LightMapCoordinateIndex;                              // 0x70
    TArray<FkDOPNode> CollisionNodes{NoInit};                 // 0x74
    TArray<FkDOPCollisionTriangle> CollisionTriangles{NoInit}; // 0x80
    URB_BodySetup* BodySetup;                                 // 0x8c
    FBoxSphereBounds Bounds;                                  // 0x90
    TArray<class NxTriangleMesh*> PhysMesh{NoInit};           // 0xac, all triangles, one for each scale
    TArray<class NxTriangleMesh*> PhysMeshHW{NoInit};         // 0xb8, the same for the hardware scene
    TArray<FVector> PhysMeshScale3D{NoInit};                  // 0xc4
    UBOOL UseSimpleLineCollision;                             // 0xd0
    UBOOL UseSimpleBoxCollision;                              // 0xd4
    UBOOL UseVertexColor;                                     // 0xd8
    UBOOL UseSimpleRigidBodyCollision;                        // 0xdc
    UBOOL ForceDoubleSidedShadowVolumes;                      // 0xe0
    INT InternalVersion;                                      // 0xe4
    INT ReleaseResourcesFence;                                // 0xe8, objects of the render thread that are still in use

    UStaticMesh() : ReleaseResourcesFence(0) {}
    void StaticConstructor();                  // 824511a0
    void InitializeIntrinsicPropertyValues();  // 82451970
    void Serialize(FArchive& ar) override;     // 82451ca0
    void PostLoad() override;                  // 82451ee8
    FString GetDesc() override;                // 82452058
    void ReleaseResources();                   // 82451128
    void BeginDestroy() override;              // 82451c28
    UBOOL IsReadyForFinishDestroy() override; // 82451c60
    void ClearPhysMeshCache();                 // 82418700
    void PreEditChange(UProperty* property) override;  // 82451a30
    void PostEditChange(UProperty* property) override; // 82451a70
    void StripData() override;                 // 82451f50
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 824519a8
};

FArchive& operator<<(FArchive& ar, FKCachedConvexDataElement& element);
FArchive& operator<<(FArchive& ar, FKCachedConvexData& data);
