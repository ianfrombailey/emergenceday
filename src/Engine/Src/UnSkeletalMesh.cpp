#include "UnSkeletalMesh.h"
#include "UnSkeletalRender.h"
#if defined(__vita__)
#include "UnBakeTour.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "UnCountMem.h"
#include "UnLinker.h"
#include "UnVertexFactory.h"

IMPLEMENT_CLASS(UShadowMap1D)

// (these run after FinishDestroy of every object that goes together: nothing draws from them any more)
FStaticLODModels::~FStaticLODModels() { reinterpret_cast<TIndirectArray<FStaticLODModel>*>(this)->Empty(); }
FModelElements::~FModelElements() { reinterpret_cast<TIndirectArray<FModelElement>*>(this)->Empty(); }
FMorphLODModels::~FMorphLODModels() { reinterpret_cast<TArray<FMorphTargetLODModel>*>(this)->Empty(); }
FKCachedConvexData_Mirror::~FKCachedConvexData_Mirror() { reinterpret_cast<FKCachedConvexData*>(this)->CachedConvexElements.Empty(); }

static FArchive& operator<<(FArchive& ar, FMeshEdge& e) { return ar << e.Vertices[0] << e.Vertices[1] << e.Faces[0] << e.Faces[1]; }

static FArchive& operator<<(FArchive& ar, FJointPos& pos) // 82477840
{
    ar << pos.Orientation << pos.Position;
    if (ar.ArVer < 0xe0)
        ar << pos.Length << pos.Size;
    return ar;
}
static FArchive& operator<<(FArchive& ar, FMeshBone& bone) // 82477798
{
    return ar << bone.Name << bone.Flags << bone.BonePos << bone.NumChildren << bone.ParentIndex;
}

static FArchive& operator<<(FArchive& ar, FSkelMeshSection& s) // 82477f68
{
    return ar << s.MaterialIndex << s.ChunkIndex << s.BaseIndex << s.NumTriangles;
}

static FArchive& operator<<(FArchive& ar, FRigidSkinVertex& v) // 82477b90
{
    return ar << v.Position << v.Tangents[0] << v.Tangents[1] << v.Tangents[2] << v.TexCoord << v.Bone;
}

static FArchive& operator<<(FArchive& ar, FSoftSkinVertex& v) // 82477de0
{
    ar << v.Position << v.Tangents[0] << v.Tangents[1] << v.Tangents[2] << v.TexCoord;
    if (ar.ArVer < 0x14d && ar.ArIsLoading) {
        for (INT i = 0; i < 4; i++)
            ar << v.InfluenceBones[i] << v.InfluenceWeights[i];
        return ar;
    }
    for (BYTE& bone : v.InfluenceBones)
        ar << bone;
    for (BYTE& weight : v.InfluenceWeights)
        ar << weight;
    return ar;
}

static FArchive& operator<<(FArchive& ar, FSkelMeshChunk& c) // 82477910
{
    ar << c.BaseVertexIndex << c.RigidVertices << c.SoftVertices << c.BoneMap;
    if (ar.ArVer < 0x14d && ar.ArIsLoading) {
        c.NumRigidVertices = c.RigidVertices.Num();
        c.NumSoftVertices = c.SoftVertices.Num();
    } else {
        ar << c.NumRigidVertices << c.NumSoftVertices;
    }
    if (ar.ArVer < 0x16a && ar.ArIsLoading)
        c.MaxBoneInfluences = 4;
    else
        ar << c.MaxBoneInfluences;
    return ar;
}

void FStaticLODModel::BuildVertexBuffer()
{
    TArray<FSoftSkinVertex>& vertices = VertexBufferGPUSkin.Vertices;
    if (vertices.Num() != NumVertices) {
        vertices.Empty();
        vertices.AddZeroed(NumVertices);
    }
    FSoftSkinVertex* out = vertices.GetData();
    for (INT c = 0; c < Chunks.Num(); c++) {
        const FSkelMeshChunk& chunk = Chunks(c);
        for (INT i = 0; i < chunk.RigidVertices.Num(); i++, out++) {
            const FRigidSkinVertex& in = chunk.RigidVertices(i);
            out->Position = in.Position;
            for (INT k = 0; k < 3; k++)
                out->Tangents[k] = in.Tangents[k];
            out->TexCoord = in.TexCoord;
            out->InfluenceBones[0] = in.Bone;
            out->InfluenceWeights[0] = 255;
        }
        for (INT i = 0; i < chunk.SoftVertices.Num(); i++)
            *out++ = chunk.SoftVertices(i);
    }
}
// port: with the bones done on the cpu the device reads a vertex's place and tangents from the skinned buffer, so its copy of
// the mesh's own vertices carries only the rest: 16 bytes of 40. EDAY_SKIN_PACK=0: all 40
UBOOL FSkeletalMeshVertexBuffer::IsPackingOn()
{
    static const UBOOL bOn = FSkeletalMeshObjectGPUSkin::IsPreSkinOn() && !(std::getenv("EDAY_SKIN_PACK") && std::atoi(std::getenv("EDAY_SKIN_PACK")) == 0);
    return bOn;
}

void FSkeletalMeshVertexBuffer::InitRHI()
{
    if (!Vertices.Num())
        return;
    if (IsPackingOn()) {
        const DWORD size = Vertices.Num() * sizeof(FPackedVertex);
        SetBufferRHI(VertexBufferRHI, RHICreateVertexBuffer(size));
        FPackedVertex* to = reinterpret_cast<FPackedVertex*>(static_cast<FRHIBuffer*>(VertexBufferRHI)->Data);
        for (INT i = 0; i < Vertices.Num(); i++, to++) {
            const FSoftSkinVertex& from = Vertices(i);
            to->TexCoord = from.TexCoord;
            std::memcpy(to->InfluenceBones, from.InfluenceBones, sizeof(to->InfluenceBones));
            std::memcpy(to->InfluenceWeights, from.InfluenceWeights, sizeof(to->InfluenceWeights));
        }
        static DWORD meshes, vertices;
        meshes++;
        vertices += static_cast<DWORD>(Vertices.Num());
        if (meshes % 16 == 0)
            std::fprintf(stderr, "skinned vertex packing: %u buffers, %u vertices, %u KB on the device where they took %u\n", static_cast<unsigned>(meshes),
                         static_cast<unsigned>(vertices), static_cast<unsigned>(vertices * sizeof(FPackedVertex) / 1024),
                         static_cast<unsigned>(vertices * sizeof(FSoftSkinVertex) / 1024));
        return;
    }
    SetBufferRHI(VertexBufferRHI, RHICreateVertexBuffer(Vertices.Num() * sizeof(FSoftSkinVertex), Vertices.GetData()));
}

void FStaticLODModel::Serialize(FArchive& ar, UObject* owner)
{
    ar << Sections << IndexBuffer.Indices;
    if (ar.ArVer < 0x129) {
        INT unused = 0;
        ar << unused;
    }
    // three of these are for shadow volumes alone
    const UBOOL bSkipShadows = ar.ArIsLoading && !NeedsShadowVolumes();
    if (bSkipShadows)
        SkipArray(ar, sizeof(WORD));
    else
        ar << ShadowIndices;
    ar << ActiveBoneIndices;
    if (bSkipShadows)
        SkipArray(ar, sizeof(BYTE));
    else
        ar << ShadowTriangleDoubleSided;
    ar << Chunks << Size << NumVertices;
    if (bSkipShadows)
        SkipArray(ar, sizeof(FMeshEdge));
    else
        ar << Edges;
    ar << RequiredBones;
    if (ar.ArVer < 0x10a)
        RawPointIndices.SerializeLazyArray(ar, owner);
    else
        RawPointIndices.Serialize(ar, owner);
    if (ar.ArVer < 0x14d && ar.ArIsLoading)
        BuildVertexBuffer();
    else
        ar << VertexBufferGPUSkin.Vertices; // 8257f510
#if defined(__vita__)
    if (ar.ArIsLoading && IsTourUndrawn()) {
        VertexBufferGPUSkin.Vertices.Empty();
        IndexBuffer.Indices.Empty();
        for (INT i = 0; i < Chunks.Num(); i++) {
            Chunks(i).RigidVertices.Empty();
            Chunks(i).SoftVertices.Empty();
        }
    }
#endif
}

// 82476ad0
static void SerializeLODModels(FArchive& ar, TIndirectArray<FStaticLODModel>& models, UObject* owner)
{
    ar.CountBytes(models.Items.ArrayNum * sizeof(void*), models.Items.ArrayMax * sizeof(void*));
    INT count = models.Num();
    ar << count;
    if (ar.ArIsLoading) {
        models.Empty(count);
        for (INT i = 0; i < count; i++)
            models.Add();
    }
    for (INT i = 0; i < models.Num(); i++)
        models(i).Serialize(ar, owner);
}

// 824736c0
void USkeletalMesh::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << Bounds << Materials << Origin << RotOrigin << ::RefSkeleton(this) << SkeletalDepth;
    SerializeLODModels(ar, ::LODModels(this), this);
    if (!ar.ArIsLoading && !ar.ArIsSaving) {
        INT count = RefBasesInvMatrix.Num();
        ar.CountBytes(RefBasesInvMatrix.ArrayNum * sizeof(FMatrix), RefBasesInvMatrix.ArrayMax * sizeof(FMatrix));
        ar << count;
        for (INT i = 0; i < count; i++)
            for (INT k = 0; k < 16; k++) // 82478008
                ar << reinterpret_cast<FLOAT*>(&RefBasesInvMatrix(i))[k];
        ar.CountBytes(SkelMirrorTable.ArrayNum * sizeof(FBoneMirrorInfo), SkelMirrorTable.ArrayMax * sizeof(FBoneMirrorInfo));
        ar << Sockets;
        ar.CountBytes(LODInfo.ArrayNum * sizeof(FSkeletalMeshLODInfo), LODInfo.ArrayMax * sizeof(FSkeletalMeshLODInfo)); // 82476cc8
        count = LODInfo.Num();
        ar << count;
        for (INT i = 0; i < count; i++)
            ar << LODInfo(i).LODMaterialMap;
    }
    if (ar.ArVer > 0x127)
        ar << BoneIndexMap(this); // 82476518
}

// 82473540
void USkeletalMesh::ReleaseResources()
{
    TIndirectArray<FStaticLODModel>& models = ::LODModels(this);
    for (INT i = 0; i < models.Num(); i++) {
        BeginReleaseResource(&models(i).IndexBuffer);
        BeginReleaseResource(&models(i).VertexBufferGPUSkin);
    }
    BeginFence(ReleaseResourcesFence);
}

// 82473678
void USkeletalMesh::BeginDestroy()
{
    Super::BeginDestroy();
    ReleaseResources();
}

INT USkeletalMesh::GetResourceSize() { return static_cast<INT>(FArchiveCountMem(this).GetNum()); }

void USkeletalMesh::PreEditChange(UProperty* property)
{
    Super::PreEditChange(property);
    ReleaseResources();
    WaitForFence(ReleaseResourcesFence);
}
void USkeletalMesh::PostEditChange(UProperty* property)
{
    TIndirectArray<FStaticLODModel>& models = ::LODModels(this);
    for (INT i = 0; i < models.Num(); i++)
        models(i).BuildVertexBuffer();
    InitResources();
    Super::PostEditChange(property);
}

void USkeletalMesh::ClearClothMeshCache()
{
    for (INT i = 0; i < ClothMesh.Num(); i++)
        GPendingKillClothMeshes.AddItem(static_cast<NxClothMesh*>(ClothMesh(i)));
    ClothMesh.Empty();
    ClothMeshScale.Empty();
}
void USkeletalMesh::FinishDestroy()
{
    ClearClothMeshCache();
    Super::FinishDestroy();
}

// the device has its own copy of the vertices
void USkeletalMesh::StripData()
{
    TIndirectArray<FStaticLODModel>& models = ::LODModels(this);
    for (INT i = 0; i < models.Num(); i++)
        for (INT c = 0; c < models(i).Chunks.Num(); c++) {
            models(i).Chunks(c).RigidVertices.Empty();
            models(i).Chunks(c).SoftVertices.Empty();
        }
}
FString USkeletalMesh::GetDesc()
{
    const FStaticLODModel& model = ::LODModels(this)(0);
    INT triangles = 0;
    for (INT i = 0; i < model.Sections.Num(); i++)
        triangles += model.Sections(i).NumTriangles;
    return Printf(TEXT("%d Triangles, %d Bones"), triangles, RefSkeleton.Num());
}

static FArchive& operator<<(FArchive& ar, FMorphTargetVertex& v) { return ar << v.PositionDelta << v.TangentZDelta << v.SourceIdx; } // in 825b1808
static FArchive& operator<<(FArchive& ar, FMorphTargetLODModel& m) { return ar << m.Vertices << m.NumBaseMeshVerts; }

// 825b15d0
void UMorphTarget::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << ::MorphLODModels(this); // 825b1618
}

static FArchive& operator<<(FArchive& ar, FModelElement& e) // 8252fd00
{
    if (ar.ArVer < 0x14c) {
        UObject* unused = nullptr;
        ar << unused;
    } else {
        ar << e.LightMap;
    }
    ar << e.Component;
    SerializeObject(ar, e.Material);
    return ar << e.Nodes << e.ShadowMaps << e.IrrelevantLights;
}

// 8252f858
void UModelComponent::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << Model << ZoneIndex;
    TIndirectArray<FModelElement>& elements = ModelElements(this); // 8252f968
    ar.CountBytes(elements.Items.ArrayNum * sizeof(void*), elements.Items.ArrayMax * sizeof(void*));
    INT count = elements.Num();
    ar << count;
    if (ar.ArIsLoading) {
        elements.Empty(count);
        for (INT i = 0; i < count; i++)
            elements.Add();
    }
    for (INT i = 0; i < elements.Num(); i++)
        ar << elements(i);
    WORD index = ComponentIndex; // a word in the original
    ar << index;
    ComponentIndex = index;
    static_assert(sizeof(TArray<WORD>) == sizeof(TArray<void*>));
    ar << reinterpret_cast<TArray<WORD>&>(Nodes);
}

void UShadowMap1D::PostLoad()
{
    Super::PostLoad();
    if (!(ObjectFlags & RF_ClassDefaultObject))
        BeginInitResource(this);
}

void UShadowMap1D::BeginDestroy()
{
    Super::BeginDestroy();
    BeginReleaseResource(this);
    BeginFence(ReleaseResourcesFence);
}

void UShadowMap1D::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << Samples << LightGuid; // 82538ea0
}
