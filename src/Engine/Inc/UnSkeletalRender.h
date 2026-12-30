// the drawn side of a skeletal mesh: the vertices are skinned by the cpu or by the vertex shader.
#pragma once

#include "UnParticleRender.h"
#include "UnScene.h"
#include "UnSkeletalMesh.h"
#include "UnStaticMeshRender.h"
#include "UnVertexFactory.h"

constexpr INT MaxGPUSkinBones = 75; // in one draw call

// a mesh that the vertex shader skins, vtable 8212f848
class FGPUSkinVertexFactory : public FVertexFactory {
public:
    // the upper three rows of a transposed matrix
    struct FSkinMatrix {
        FLOAT M[3][4];
    };

    static FVertexFactoryType StaticType;                                // 82c0e66c
    FVertexFactoryType* GetType() const override { return &StaticType; } // 82580d68
    void InitRHI() override;                                             // 825dee28

    struct FDataType {
        FVertexStreamComponent Position;              // 0xa4
        FVertexStreamComponent TangentBasis[3];       // 0xac
        FVertexStreamComponent TextureCoordinates[4]; // 0xc4
        INT NumTextureCoordinates = 0;                // 0xe4
        FVertexStreamComponent BoneIndices;           // 0xe8
        FVertexStreamComponent BoneWeights;           // 0xf0
    } Data;
    TArray<FSkinMatrix> BoneMatrices; // 0xf8
    INT MaxBoneInfluences = 0;        // 0x104
    // port: the mesh object that skins this chunk's vertices on the cpu before it is drawn, null for the console's way
    class FSkeletalMeshObjectGPUSkin* PreSkinObject = nullptr;
    INT PreSkinLOD = 0, PreSkinChunk = 0;
};

// port: the places and tangents of a mesh as the cpu skinned them, which the gpu skin factories read in place of the mesh's own
// (the rest of a vertex stays in the mesh's buffer). a new pose never writes what the gpu still draws from: on the vita each pose
// takes a buffer from a pool all meshes share, elsewhere a mesh has a few in turn
class FPreSkinnedVertexBuffer final : public FVertexBuffer {
public:
    struct FVertex {
        FVector Position;
        DWORD Tangents[3];
    };
    static constexpr INT NumBuffers = 3;

    void InitRHI() override;
    void ReleaseRHI() override;
    // another buffer becomes the one that is drawn from; its memory, null before the device is there. none is held before the first
    // turn: most levels of detail are never drawn
    FVertex* Turn();
    // whether there is a buffer. the pool takes it from a mesh that is not drawn, and its pose with it
    UBOOL Holds() const { return Buffer != nullptr; }
    // the pose they turned to was drawn from. without that the same buffer takes the next pose as well
    bool bDrawn = false;
    bool bReady = false;

    INT NumVertices = 0;
    TArray<struct FSkinJob*>* Jobs = nullptr; // what helper threads write into the buffers: over before these go

private:
    friend struct FSkinBufferPool;
    void GiveBack();

    FBufferRHIRef Buffer;              // the one drawn from
    FBufferRHIRef Buffers[NumBuffers]; // without the pool
    INT Current = 0;
    DWORD TurnedAt = 0; // the frame in which its buffer was taken or last drawn from
public:
    void NoteDrawn();
};
void SetVertexFactoryData(FGPUSkinVertexFactory* factory, const FGPUSkinVertexFactory::FDataType& data); // 825808c0

// vtable 82134260
struct FGPUSkinVertexFactoryShaderParameters final : FVertexFactoryShaderParameters {
    void Bind(const FShaderParameterMap& map) override; // 825df1c8
    void Serialize(FArchive& ar) override;              // 825df258
    void Set(FCommandContextRHI* context, FShader* vertexShader, const FVertexFactory* factory, const FSceneView* view) const override; // 825df2c8
    void SetLocalToWorld(FCommandContextRHI* context, FShader* vertexShader, const FMatrix& localToWorld, const FMatrix& worldToLocal) const override;

    FShaderParameter LocalToWorld;      // 0x04
    FShaderParameter WorldToLocal;      // 0x08
    FShaderParameter BoneMatrices;      // 0x0c
    FShaderParameter MaxBoneInfluences; // 0x10
};

// what the game thread hands over for one picture
struct FDynamicSkelMeshObjectData {
    FDynamicSkelMeshObjectData(const USkeletalMeshComponent* component, INT lodIndex);

    TArray<FMatrix> ReferenceToLocal; // 0x04, only the bones of the lod are set
    TArray<FMatrix> MeshSpaceBases;   // 0x10
    INT LODIndex;                     // 0x1c
    TArray<FActiveMorph> ActiveMorphs; // 0x20, only the cpu uses them

    // port: ReferenceToLocal is a product for each bone, which the thread that skins makes from these: the game thread only copies
    USkeletalMesh* OwedMesh = nullptr; // null when ReferenceToLocal is made
    TArray<FMatrix> OwedParentBases;   // the bones of the mesh it follows, when it follows one
    TArray<INT> OwedParentMap;
    void MakeReferenceToLocal();
};

// what both kinds have in common, vtable 8212f770
class FSkeletalMeshObjectBase : public FSkeletalMeshObject {
public:
    explicit FSkeletalMeshObjectBase(USkeletalMesh* mesh) : SkeletalMesh(mesh) {}
    ~FSkeletalMeshObjectBase() override { delete DynamicData; }

    void Update(INT lodIndex, USkeletalMeshComponent* component, const TArray<FActiveMorph>& activeMorphs) override;
    virtual void InitResources() = 0;                                                          // 0x08
    virtual const FVertexFactory* GetVertexFactory(INT lodIndex, INT chunkIndex) const = 0;      // 0x14
    virtual const FLocalShadowVertexFactory& GetShadowVertexFactory(INT lodIndex) const = 0;     // 0x18
    virtual void UpdateDynamicData(FDynamicSkelMeshObjectData* data) = 0;                        // 0x1c, on the rendering thread
    // the distance of the light from the plane of every triangle of the shadow, times twice the area. negative when it is behind it.
    virtual void GetTriangleDistances(FLOAT* distances, const FPlane& light, INT lodIndex) const = 0; // 0x20
    virtual void CacheVertices(INT lodIndex, UBOOL bForce, UBOOL bUpdateShadowVertices) = 0;     // 0x24
    const TArray<FMatrix>* GetSpaceBases() const { return DynamicData ? &DynamicData->MeshSpaceBases : nullptr; } // 0x28, 8257ee18, 825805a8
    INT GetLOD() const { return DynamicData ? DynamicData->LODIndex : 0; }                       // 0x2c, 8257d760, 8257f4f0
    // the lod for the size on the screen of this view. the first view of a picture starts anew.
    void UpdateMinDesiredLODLevel(const FSceneView* view, const FBoxSphereBounds& bounds, UBOOL bFirstView); // 8257d780

    USkeletalMesh* SkeletalMesh; // 0x0c
    // port: levels of detail below the one its size on screen asks for (the locust and their weapons: UnSkeletalSceneProxy.cpp)
    INT ExtraLODLevels = 0;

protected:
    FDynamicSkelMeshObjectData* DynamicData = nullptr;
    virtual UBOOL UsesMorphs() const = 0;
};

// vtable 8212f7c0
class FSkeletalMeshObjectCPUSkin final : public FSkeletalMeshObjectBase {
public:
    struct FFinalVertex {
        FVector Position;
        FPackedNormal Tangents[3];
        FVector2D TexCoord;
    };

    explicit FSkeletalMeshObjectCPUSkin(USkeletalMesh* mesh); // 8257da60
    void InitResources() override;                            // 8257dd78
    void ReleaseResources() override;                         // 8257ddc8
    const FVertexFactory* GetVertexFactory(INT lodIndex, INT) const override { return &LODs(lodIndex).VertexFactory; } // 8257eb50
    const FLocalShadowVertexFactory& GetShadowVertexFactory(INT lodIndex) const override { return LODs(lodIndex).ShadowVertices.VertexFactory; } // 8257eb60
    void UpdateDynamicData(FDynamicSkelMeshObjectData* data) override;                             // 8257dfa8
    void GetTriangleDistances(FLOAT* distances, const FPlane& light, INT lodIndex) const override; // 8257ecf0
    void CacheVertices(INT lodIndex, UBOOL bForce, UBOOL bUpdateShadowVertices) override;          // 8257e020

private:
    // vtable 8212f7a4
    class FSkinVertexBuffer final : public FVertexBuffer {
    public:
        FSkinVertexBuffer(USkeletalMesh* mesh, INT lodIndex) : LODIndex(lodIndex), SkeletalMesh(mesh) {}
        void InitRHI() override; // 8257d8a0
        FString GetFriendlyName() const override { return TEXT("CPU skinned mesh vertices"); } // 8257d728

        INT LODIndex;                // 0x18
        USkeletalMesh* SkeletalMesh; // 0x1c
    };
    struct FLOD {
        FLOD(USkeletalMesh* mesh, INT lodIndex);
        void InitResources(); // 8257eb78

        FLocalVertexFactory VertexFactory;      // 0x00
        FSkinVertexBuffer Vertices;             // 0xf0
        FSkinShadowVertexBuffer ShadowVertices; // 0x110
    };

    UBOOL UsesMorphs() const override { return 1; }
    INT StartMorphs(TArray<INT>& cursors) const; // 8257eea0

    TIndirectArray<FLOD> LODs;          // 0x10
    INT CachedVertexLOD = -1;           // 0x20
    INT CachedShadowLOD = -1;           // 0x24
    TArray<FFinalVertex> FinalVertices; // 0x28
};

// vtable 8212f86c
class FSkeletalMeshObjectGPUSkin final : public FSkeletalMeshObjectBase {
public:
    explicit FSkeletalMeshObjectGPUSkin(USkeletalMesh* mesh); // 8257f5f0
    void InitResources() override;                            // 8257f898
    void ReleaseResources() override;                         // 8257f8e8
    const FVertexFactory* GetVertexFactory(INT lodIndex, INT chunkIndex) const override { return &LODs(lodIndex).VertexFactories(chunkIndex); } // 8257fc50
    const FLocalShadowVertexFactory& GetShadowVertexFactory(INT lodIndex) const override { return LODs(lodIndex).ShadowVertices.VertexFactory; } // 8257fc70
    void UpdateDynamicData(FDynamicSkelMeshObjectData* data) override;                             // 8257fae0
    void GetTriangleDistances(FLOAT* distances, const FPlane& light, INT lodIndex) const override; // 82580108
    void CacheVertices(INT lodIndex, UBOOL bForce, UBOOL bUpdateShadowVertices) override;          // 82580248
    // port: skins a chunk for the pose in hand unless that is done (called before each draw of it, on the rendering thread)
    void PreSkinChunk(INT lodIndex, INT chunkIndex);
    static UBOOL IsPreSkinOn();

private:
    struct FLOD {
        FLOD(USkeletalMesh* mesh, INT lodIndex);
        void InitResources(FSkeletalMeshObjectGPUSkin* owner); // 8257fc88

        USkeletalMesh* SkeletalMesh;                           // 0x00
        INT LODIndex;                                          // 0x04
        FSkinShadowVertexBuffer ShadowVertices;                // 0x08
        TIndirectArray<FGPUSkinVertexFactory> VertexFactories; // 0xe8, one for each chunk
        // port: the cpu's vertices, the number of the pose in hand, the pose the buffers were turned for and each chunk's
        FPreSkinnedVertexBuffer PreSkinned;
        DWORD Pose = 1, TurnedFor = 0;
        TArray<DWORD> ChunkPose;
        FPreSkinnedVertexBuffer::FVertex* Writing = nullptr;
        // the chunks a helper thread has or is about to skin for the pose in hand, and the pose each was last drawn at
        TArray<struct FSkinJob*> Jobs;
        TArray<DWORD> DrawnPose;
        DWORD LastDrawn = 0; // the last pose any of them was drawn at
        ~FLOD() { SettleJobs(); }
        void TurnBuffers();
        void SettleJobs(); // no helper thread reads or writes for this lod after it
    };

    UBOOL UsesMorphs() const override { return 0; }

    TIndirectArray<FLOD> LODs;       // 0x10
    INT CachedShadowLOD = -1;        // 0x1c
    TArray<FVector> ShadowPositions; // 0x20
};

// vtable 8210d318
struct FSkeletalMeshSceneProxy final : FPrimitiveSceneProxy {
    explicit FSkeletalMeshSceneProxy(const USkeletalMeshComponent* component); // 82474a68
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override; // 82474fc8
    void DrawShadowVolumes(FShadowVolumeDrawInterface* svdi, const FSceneView* view, const FLightSceneInfo* light, BYTE depthPriorityGroup) override; // 82475330
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override; // 824759e8
    void PreRenderView(const FSceneView* view, UBOOL bFirstView) override
    {
        if (MeshObject)
            MeshObject->UpdateMinDesiredLODLevel(view, Bounds, bFirstView);
    } // 82474fa8
    void GetTransforms(const FSceneView*, FMatrix& localToWorld, FMatrix& worldToLocal) const override // 82475990
    {
        localToWorld = LocalToWorld;
        worldToLocal = WorldToLocal;
    }
    DWORD GetMemoryStatType() const override { return 0x3ef; } // 82478260
    DWORD GetMemoryFootprint() const override // 82478268
    {
        return sizeof(*this) + Owners.ArrayMax * sizeof(const AActor*) + LODSections.ArrayMax * sizeof(TArray<FSection>);
    }

private:
    struct FSection {
        UMaterialInstance* Material;
        DWORD LightingType; // for the view that colours meshes by what their light costs
    };

    void DrawBones(FPrimitiveDrawInterface* pdi, const TArray<FMatrix>& spaceBases, const FStaticLODModel& model, const FColor& color) const; // 82475aa8
    void DrawPhysicsAsset(FPrimitiveDrawInterface* pdi, const FSceneView* view) const; // 82476100
    void DrawBounds(FPrimitiveDrawInterface* pdi) const;                               // 82476308

    const AActor* Owner;                      // 0x28
    USkeletalMesh* SkeletalMesh;              // 0x2c
    FSkeletalMeshObjectBase* MeshObject;      // 0x30
    UPhysicsAsset* PhysicsAsset;              // 0x34
    FMatrix LocalToWorld;                     // 0x40
    FLOAT LocalToWorldDeterminant;            // 0x80
    FMatrix WorldToLocal;                     // 0x90
    FMatrix PreviousLocalToWorld;             // 0xd0
    FBoxSphereBounds Bounds;                  // 0x110
    FColor LevelColor{255, 255, 255, 255};    // 0x12c
    FColor PropertyColor{255, 255, 255, 255}; // 0x130
    // 0x134, in this order below the top three bits
    BITFIELD bCastShadow : 1;
    BITFIELD bSelected : 1;
    BITFIELD bCollides : 1;
    BITFIELD bDisplayBones : 1;
    BITFIELD bTranslucent : 1;
    BITFIELD bDistortion : 1;
    BITFIELD bUsesSceneColor : 1;
    BITFIELD bForceWireframe : 1;
    TArray<TArray<FSection>> LODSections;     // 0x138
};
