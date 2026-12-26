// a mesh that moves with bones: its levels of detail as the file and the device have them.
#pragma once

#include "UnAnim.h"
#include "UnModel.h"
#include "UnStaticMesh.h"

// a part of a chunk with one material
struct FSkelMeshSection {
    WORD MaterialIndex; // 0x00
    WORD ChunkIndex;    // 0x02
    INT BaseIndex;      // 0x04
    WORD NumTriangles;  // 0x08
};

// a vertex that follows one bone (0x24 bytes)
struct FRigidSkinVertex {
    FVector Position;
    DWORD Tangents[3]; // packed
    FVector2D TexCoord;
    BYTE Bone;
};

// a vertex that follows up to four bones (0x28 bytes). the device reads the same layout, there the
// bytes of the bones and of the weights are in the order of a big endian word.
struct FSoftSkinVertex {
    FVector Position;
    DWORD Tangents[3];
    FVector2D TexCoord;
    BYTE InfluenceBones[4];
    BYTE InfluenceWeights[4];
};

// vertices that need no more bones than one draw call can have
struct FSkelMeshChunk {
    INT BaseVertexIndex;                    // 0x00
    TArray<FRigidSkinVertex> RigidVertices; // 0x04
    TArray<FSoftSkinVertex> SoftVertices;   // 0x10
    TArray<WORD> BoneMap;                   // 0x1c, bones of the mesh the bones of the vertices stand for
    INT NumRigidVertices;                   // 0x28
    INT NumSoftVertices;                    // 0x2c
    INT MaxBoneInfluences;                  // 0x30
};

class FSkeletalMeshVertexBuffer : public FVertexBuffer {
public:
    TArray<FSoftSkinVertex> Vertices; // 0x1c
    UBOOL bUsedByCPU = 0;             // 0x2c, the mesh is skinned without the device

    // port: what the device holds of a vertex when the cpu skins it (the place and the tangents come from the skinned buffer)
    struct FPackedVertex {
        FVector2D TexCoord;
        BYTE InfluenceBones[4];
        BYTE InfluenceWeights[4];
    };
    static UBOOL IsPackingOn(); // the device's buffer holds FPackedVertex, not FSoftSkinVertex

    void InitRHI() override; // 825c4c20
    FString GetFriendlyName() const override { return TEXT("Skeletal-mesh vertex positions"); } // 82477760
};

// what 8210d1f8 holds, one number for each vertex
struct FWordBulkData : FUntypedBulkData {
    INT GetElementSize() const override { return sizeof(WORD); } // 823820e8
    void SerializeElement(FArchive& ar, void* data, INT element) override { ar << static_cast<WORD*>(data)[element]; } // 8254bdc8
};

// one level of detail (0xe4 bytes)
struct FStaticLODModel {
    TArray<FSkelMeshSection> Sections;            // 0x00
    TArray<FSkelMeshChunk> Chunks;                // 0x0c
    TArray<WORD> ActiveBoneIndices;               // 0x18
    TArray<BYTE> RequiredBones;                   // 0x24
    FRawStaticIndexBuffer IndexBuffer;            // 0x30
    TArray<FMeshEdge> Edges;                      // 0x58
    TArray<WORD> ShadowIndices;                   // 0x64
    TArray<BYTE> ShadowTriangleDoubleSided;       // 0x70
    INT Size = 0;                                 // 0x7c
    INT NumVertices = 0;                          // 0x80
    FSkeletalMeshVertexBuffer VertexBufferGPUSkin; // 0x84
    FWordBulkData RawPointIndices;                 // 0xb4

    void Serialize(FArchive& ar, UObject* owner); // 82473278
    void BuildVertexBuffer(); // 824733b0, from the vertices of the chunks
};

// a vertex that a morph target moves (0x14 bytes)
struct FMorphTargetVertex {
    FVector PositionDelta;
    DWORD TangentZDelta; // packed
    WORD SourceIdx;
};
struct FMorphTargetLODModel {
    TArray<FMorphTargetVertex> Vertices;
    INT NumBaseMeshVerts;
};

// the polygons of a component that are drawn with one material and the same lights
struct FModelElement {
    UObject* Component = nullptr;            // 0x00
    UMaterialInstance* Material = nullptr;   // 0x04
    TArray<WORD> Nodes;                      // 0x08
    TArray<UObject*> ShadowMaps;             // 0x14
    TRefCountPtr<FLightMap> LightMap;        // 0x20
    TArray<FGuid> IrrelevantLights;          // 0x24
    // its part of the index buffer of the material, made after loading
    class FRawIndexBuffer32* IndexBuffer = nullptr; // 0x30
    INT FirstIndex = 0;                      // 0x34
    INT NumTriangles = 0;                    // 0x38
    DWORD MinVertexIndex = 0;                // 0x3c
    DWORD MaxVertexIndex = 0;                // 0x40
    FBox BoundingBox{};                      // 0x44
};

// the shadow of one light in the vertices of a mesh
class UShadowMap1D : public UObject, public FVertexBuffer {
    DECLARE_CLASS(UShadowMap1D, UObject, UObject, 0x10000000, "Engine", "Engine")

    TArray<FLOAT> Samples;         // 0x54
    FGuid LightGuid;               // 0x64
    INT ReleaseResourcesFence = 0; // 0x74

    void PostLoad() override;                   // 82538d38
    void BeginDestroy() override;               // 82538d80
    UBOOL IsReadyForFinishDestroy() override { return ReleaseResourcesFence == 0; } // 82538dc8
    void Serialize(FArchive& ar) override;      // 82538ce8
    void InitRHI() override;                    // 82538dd8
};

// script only knows these as mirrors of an array
static_assert(sizeof(TIndirectArray<FStaticLODModel>) == sizeof(FIndirectArray_Mirror));
extern TArray<class NxClothMesh*> GPendingKillClothMeshes; // 82c0daa0, let go of once no scene uses them

inline TIndirectArray<FStaticLODModel>& LODModels(USkeletalMesh* mesh) { return reinterpret_cast<TIndirectArray<FStaticLODModel>&>(mesh->LODModels); }
inline TMap<FName, INT>& BoneIndexMap(USkeletalMesh* mesh) { return reinterpret_cast<TMap<FName, INT>&>(mesh->NameIndexMap); }
inline TArray<FMorphTargetLODModel>& MorphLODModels(UMorphTarget* target) { return reinterpret_cast<TArray<FMorphTargetLODModel>&>(target->MorphLODModels); }
inline TIndirectArray<FModelElement>& ModelElements(UModelComponent* component) { return reinterpret_cast<TIndirectArray<FModelElement>&>(component->Elements); }
