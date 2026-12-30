// skins the vertices of skeletal meshes, on the cpu or with matrices for the vertex shader.
#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif
#include "PortStages.h"
#include "UnSkeletalRender.h"
#if defined(__vita__)
#include "UnBakeTour.h"
#endif

#include <algorithm>
#include <string>
#include <atomic>
#include <cstdlib>
#include <mutex>
#include <cstdio>
#include <cstring>
#include <vector>

#include "EngineXdk.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnRenderingThread.h"
#if defined(__vita__)
#include "PortThread.h"
#include <psp2/kernel/threadmgr.h>

namespace host {
void* SkinMemory(size_t bytes); // HostVita.h
}
#endif

FLOAT GetDetailBias(); // UnSceneRenderTargets.cpp

// 825dedc0
static UBOOL ShouldCacheSkinned(DWORD, const FMaterial* material, const FShaderType*)
{
    return material->IsUsedWithSkeletalMesh() || material->IsSpecialEngineMaterial();
}
// 825df4e8
static FVertexFactoryShaderParameters* ConstructSkinParameters() { return new FGPUSkinVertexFactoryShaderParameters; }
// 82ac0df8
FVertexFactoryType FGPUSkinVertexFactory::StaticType(TEXT("FGPUSkinVertexFactory"), TEXT("GpuSkinVertexFactory"), 1, 0, ConstructSkinParameters,
                                                     ShouldCacheSkinned, 0x16a);

void FGPUSkinVertexFactory::InitRHI()
{
    constexpr BYTE tangentUsages[] = {VEU_Tangent, VEU_Binormal, VEU_Normal};
    FVertexElementList elements;
    elements.Add(AccessStreamComponent(Data.Position, VEU_Position));
    for (INT i = 0; i < 3; i++)
        elements.Add(AccessStreamComponent(Data.TangentBasis[i], tangentUsages[i]));
    // the shader always reads four coordinates
    const INT numCoordinates = Data.NumTextureCoordinates;
    if (numCoordinates)
        for (INT i = 0; i < 4; i++)
            elements.Add(AccessStreamComponent(Data.TextureCoordinates[std::min(i, numCoordinates - 1)], VEU_TextureCoordinate, static_cast<BYTE>(i)));
    elements.Add(AccessStreamComponent(Data.BoneIndices, VEU_BlendIndices));
    elements.Add(AccessStreamComponent(Data.BoneWeights, VEU_BlendWeight));
    InitDeclarations(elements, 0, 0);
}

class FSetSkinDataCommand final : public FRenderCommand {
public:
    FSetSkinDataCommand(FGPUSkinVertexFactory* factory, const FGPUSkinVertexFactory::FDataType& data) : Factory(factory), Data(data) {}
    // 82580d20
    DWORD Execute() override
    {
        Factory->Data = Data;
        Factory->UpdateRHI();
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("TSetResourceDataCommand"); }

private:
    FGPUSkinVertexFactory* Factory;
    FGPUSkinVertexFactory::FDataType Data;
};
void SetVertexFactoryData(FGPUSkinVertexFactory* factory, const FGPUSkinVertexFactory::FDataType& data)
{
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FSetSkinDataCommand>(factory, data);
    else
        FSetSkinDataCommand(factory, data).Execute();
}

void FGPUSkinVertexFactoryShaderParameters::Bind(const FShaderParameterMap& map)
{
    LocalToWorld.Bind(map, TEXT("LocalToWorld"));
    WorldToLocal.Bind(map, TEXT("WorldToLocal"), 1);
    BoneMatrices.Bind(map, TEXT("BoneMatrices"));
    MaxBoneInfluences.Bind(map, TEXT("MaxBoneInfluences"), 1);
}
void FGPUSkinVertexFactoryShaderParameters::Serialize(FArchive& ar)
{
    ar << LocalToWorld << WorldToLocal << BoneMatrices;
    if (ar.ArVer > 0x169)
        ar << MaxBoneInfluences;
}
void FGPUSkinVertexFactoryShaderParameters::Set(FCommandContextRHI* context, FShader* vertexShader, const FVertexFactory* factory, const FSceneView*) const
{
    const auto* skin = static_cast<const FGPUSkinVertexFactory*>(factory);
    if (skin->PreSkinObject) {
        // the cpu has put the vertices where the bones take them: every bone the shader is given moves nothing. the short form
        // of the shader does not read them at all; the long one (where the pack has no short one) leaves the vertices as they are
        skin->PreSkinObject->PreSkinChunk(skin->PreSkinLOD, skin->PreSkinChunk);
        static const FGPUSkinVertexFactory::FSkinMatrix* const still = [] {
            auto* const bones = new FGPUSkinVertexFactory::FSkinMatrix[MaxGPUSkinBones]();
            for (INT b = 0; b < MaxGPUSkinBones; b++)
                bones[b].M[0][0] = bones[b].M[1][1] = bones[b].M[2][2] = 1.f;
            return bones;
        }();
        // (they stay in the registers from one character's draw to the next)
        static_assert(MaxGPUSkinBones * 3 == FCommandContextRHI::NumStillBones);
        static const UBOOL bAlways = std::getenv("EDAY_BONES_ALWAYS") != nullptr;
        if (BoneMatrices.IsBound() && (bAlways || context->StillBonesAt != static_cast<INT>(BoneMatrices.BaseIndex))) {
            SetVertexShaderValue(context, vertexShader, BoneMatrices, &still->M[0][0], MaxGPUSkinBones * 3);
            context->StillBonesAt = BoneMatrices.BaseIndex;
        }
    } else {
        SetVertexShaderValue(context, vertexShader, BoneMatrices, &skin->BoneMatrices.GetData()->M[0][0], skin->BoneMatrices.Num() * 3);
    }
    const FLOAT count = static_cast<FLOAT>(skin->MaxBoneInfluences);
    const FLOAT influences[4] = {count, count, count, count};
    SetVertexShaderValue(context, vertexShader, MaxBoneInfluences, influences);
}
void FGPUSkinVertexFactoryShaderParameters::SetLocalToWorld(FCommandContextRHI* context, FShader* vertexShader, const FMatrix& localToWorld,
                                                            const FMatrix& worldToLocal) const
{
    SetVertexShaderValue(context, vertexShader, LocalToWorld, &localToWorld.XPlane.X, 4);
    SetVertexShaderValue(context, vertexShader, WorldToLocal, &worldToLocal.XPlane.X, 3);
}

static FVertexStreamComponent Component(const FVertexBuffer& buffer, INT offset, INT stride, EVertexElementType type)
{
    FVertexStreamComponent component;
    component.VertexBuffer = &buffer;
    component.Offset = static_cast<BYTE>(offset);
    component.Stride = static_cast<BYTE>(stride);
    component.Type = static_cast<BYTE>(type);
    return component;
}

void FSkinShadowVertexBuffer::InitRHI() { SetBufferRHI(VertexBufferRHI, RHICreateVertexBuffer(NumVertices * sizeof(FVertex))); }
void FSkinShadowVertexBuffer::Init()
{
    FVertexBuffer::Init();
    VertexFactory.Data.Position = Component(*this, 0, sizeof(FVertex), VET_Float3);
    VertexFactory.Data.ShadowExtrusion = Component(*this, sizeof(FVector), sizeof(FVertex), VET_Float1);
    VertexFactory.UpdateRHI();
    VertexFactory.Init();
}
void FSkinShadowVertexBuffer::Release()
{
    VertexFactory.Release();
    FVertexBuffer::Release();
}
void FSkinShadowVertexBuffer::Update(const void* positions, INT count, INT stride)
{
    auto* buffer = static_cast<FRHIBuffer*>(VertexBufferRHI);
    auto* vertices = static_cast<FVertex*>(RHILockVertexBuffer(buffer, 0, count * 2 * sizeof(FVertex)));
    const BYTE* source = static_cast<const BYTE*>(positions);
    for (INT i = 0; i < count; i++, source += stride) {
        const FVector& position = *reinterpret_cast<const FVector*>(source);
        vertices[i] = {position, 0.f};
        vertices[count + i] = {position, 1.f};
    }
    RHIUnlockBuffer(buffer);
}

// 825de928: from the pose of the reference to the current one, in the space of the mesh. a mesh that follows another one takes the
// bones from there.
static void UpdateReferenceToLocal(TArray<FMatrix>& referenceToLocal, USkeletalMesh* mesh, const TArray<FMatrix>& bases, const TArray<INT>* parentBoneMap, INT lodIndex)
{
    const TArray<FMatrix>& inverse = mesh->RefBasesInvMatrix;
    const UBOOL bUseParent = parentBoneMap != nullptr;

    referenceToLocal.Empty();
    referenceToLocal.AddZeroed(inverse.Num());
    const TArray<WORD>& bones = LODModels(mesh)(lodIndex).ActiveBoneIndices;
    for (INT i = 0; i < bones.Num(); i++) {
        const INT bone = bones(i);
        const INT source = bUseParent ? (*parentBoneMap)(bone) : bone;
        referenceToLocal(bone) = bone < inverse.Num() && source >= 0 && source < bases.Num() ? inverse(bone) * bases(source) : MatrixIdentity;
#ifdef EDAY_CENSUS
        static INT told;
        const FVector axis = MatrixRow(referenceToLocal(bone), 0), place = MatrixRow(referenceToLocal(bone), 3);
        if (told < 200 && (!(Dot(axis, axis) < 4.f) || !(Dot(place, place) < 2000.f * 2000.f))) {
            told++;
            std::string name;
            for (const TCHAR* c = *mesh->GetName(); *c; c++)
                name += static_cast<char>(*c);
            std::fprintf(stderr, "huge bone: %d of %s (from bone %d of %d, follows %d, level %d): axis %.2f, place %.0f %.0f %.0f\n", static_cast<int>(bone), name.c_str(),
                         static_cast<int>(source), static_cast<int>(bases.Num()), static_cast<int>(bUseParent), static_cast<int>(lodIndex), static_cast<double>(std::sqrt(Dot(axis, axis))),
                         static_cast<double>(place.X), static_cast<double>(place.Y), static_cast<double>(place.Z));
        }
#endif
    }
}

FDynamicSkelMeshObjectData::FDynamicSkelMeshObjectData(const USkeletalMeshComponent* component, INT lodIndex)
    : MeshSpaceBases(component->SpaceBases), LODIndex(lodIndex)
{
    USkeletalMesh* const mesh = component->SkeletalMesh;
    const USkeletalMeshComponent* const parent = component->ParentAnimComponent;
    const UBOOL bUseParent = parent && component->ParentBoneMap.Num() == RefSkeleton(mesh).Num();
#if defined(__vita__)
    // EDAY_BONES_ON_GAME_THREAD=1: the products are made here
    static const bool here = std::getenv("EDAY_BONES_ON_GAME_THREAD") != nullptr;
    if (!here && GIsThreadedRendering) {
        OwedMesh = mesh;
        if (bUseParent) {
            OwedParentBases = parent->SpaceBases;
            OwedParentMap = component->ParentBoneMap;
        }
        return;
    }
#endif
    UpdateReferenceToLocal(ReferenceToLocal, mesh, bUseParent ? parent->SpaceBases : component->SpaceBases, bUseParent ? &component->ParentBoneMap : nullptr, lodIndex);
}

void FDynamicSkelMeshObjectData::MakeReferenceToLocal()
{
    if (!OwedMesh)
        return;
    STAGE_SCOPE("render: bones' products for the skinning");
    const bool bUseParent = OwedParentMap.Num() > 0;
    UpdateReferenceToLocal(ReferenceToLocal, OwedMesh, bUseParent ? OwedParentBases : MeshSpaceBases, bUseParent ? &OwedParentMap : nullptr, LODIndex);
    OwedMesh = nullptr;
    OwedParentBases.Empty();
    OwedParentMap.Empty();
}

class FUpdateSkelMeshDataCommand final : public FRenderCommand {
public:
    FUpdateSkelMeshDataCommand(FSkeletalMeshObjectBase* object, FDynamicSkelMeshObjectData* data) : Object(object), Data(data) {}
    // 8257fa90
    DWORD Execute() override
    {
        Data->MakeReferenceToLocal();
        Object->UpdateDynamicData(Data);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("SkelMeshObjectUpdateDataCommand"); } // 8257fad0

private:
    FSkeletalMeshObjectBase* Object;
    FDynamicSkelMeshObjectData* Data;
};

// 8257de28, 8257f970
void FSkeletalMeshObjectBase::Update(INT lodIndex, USkeletalMeshComponent* component, const TArray<FActiveMorph>& activeMorphs)
{
    auto* data = new FDynamicSkelMeshObjectData(component, lodIndex);
    if (UsesMorphs())
        data->ActiveMorphs = activeMorphs;
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FUpdateSkelMeshDataCommand>(this, data);
    else
        UpdateDynamicData(data);
}

void FSkeletalMeshObjectBase::UpdateMinDesiredLODLevel(const FSceneView* view, const FBoxSphereBounds& bounds, UBOOL bFirstView)
{
    const FLOAT screenRadius = std::max(view->SizeX * view->ProjectionMatrix.XPlane.X * 0.5f, view->SizeY * view->ProjectionMatrix.YPlane.Y * 0.5f);
    const FLOAT distance = std::max(view->WorldToScreen(bounds.Origin).W, 1.f);
    // 1 is a radius of 320 pixels
    const FLOAT factor = bounds.SphereRadius / distance * screenRadius * (1.f / 320.f) / GetDetailBias();

    INT lodIndex = 0;
    for (INT i = 1; i < LODModels(SkeletalMesh).Num(); i++)
        if (SkeletalMesh->LODInfo(i).DisplayFactor > factor)
            lodIndex = i;
    lodIndex = std::min(lodIndex + ExtraLODLevels, LODModels(SkeletalMesh).Num() - 1);
    MaxDistanceFactor = bFirstView ? factor : std::max(MaxDistanceFactor, factor);
    MinDesiredLODLevel = bFirstView ? lodIndex : std::min(MinDesiredLODLevel, lodIndex);
}

static void GetDistances(FLOAT* distances, const FPlane& light, const FStaticLODModel& model, const BYTE* positions, INT stride)
{
    const auto position = [&](INT i) -> const FVector& { return *reinterpret_cast<const FVector*>(positions + model.ShadowIndices(i) * stride); };
    for (INT i = 0; i < model.ShadowIndices.Num() / 3; i++) {
        const FVector &v0 = position(i * 3), &v1 = position(i * 3 + 1), &v2 = position(i * 3 + 2);
        distances[i] = Dot(Cross(v1 - v2, v0 - v2), light - v0 * light.W);
    }
}

FSkeletalMeshObjectCPUSkin::FLOD::FLOD(USkeletalMesh* mesh, INT lodIndex)
    : Vertices(mesh, lodIndex), ShadowVertices(0.f, LODModels(mesh)(lodIndex).NumVertices)
{
}
void FSkeletalMeshObjectCPUSkin::FLOD::InitResources()
{
    BeginInitResource(&Vertices);
    constexpr INT stride = sizeof(FFinalVertex);
    FLocalVertexFactory::FDataType data;
    data.Position = Component(Vertices, 0, stride, VET_Float3);
    for (INT i = 0; i < 3; i++)
        data.TangentBasis[i] = Component(Vertices, 0xc + i * 4, stride, VET_PackedNormal);
    data.TextureCoordinates[data.NumTextureCoordinates++] = Component(Vertices, 0x18, stride, VET_Float2);
    SetVertexFactoryData(&VertexFactory, data);
    BeginInitResource(&VertexFactory);
    if (NeedsShadowVolumes())
        BeginInitResource(&ShadowVertices);
}
// the pose of the reference until the first update
void FSkeletalMeshObjectCPUSkin::FSkinVertexBuffer::InitRHI()
{
#if defined(__vita__)
    if (IsTourUndrawn())
        return;
#endif
    const FStaticLODModel& model = LODModels(SkeletalMesh)(LODIndex);
    SetBufferRHI(VertexBufferRHI, RHICreateVertexBuffer(model.NumVertices * sizeof(FFinalVertex)));
    auto* buffer = static_cast<FRHIBuffer*>(VertexBufferRHI);
    auto* vertices = static_cast<FFinalVertex*>(RHILockVertexBuffer(buffer, 0, buffer->Size));
    static_assert(sizeof(FFinalVertex) == offsetof(FSoftSkinVertex, InfluenceBones));
    for (INT i = 0; i < model.NumVertices; i++)
        std::memcpy(static_cast<void*>(&vertices[i]), &model.VertexBufferGPUSkin.Vertices(i), sizeof(FFinalVertex));
    RHIUnlockBuffer(buffer);
}

FSkeletalMeshObjectCPUSkin::FSkeletalMeshObjectCPUSkin(USkeletalMesh* mesh) : FSkeletalMeshObjectBase(mesh)
{
    for (INT i = 0; i < LODModels(mesh).Num(); i++)
        LODs.Items.AddItem(new FLOD(mesh, i));
    InitResources();
}
void FSkeletalMeshObjectCPUSkin::InitResources()
{
    for (INT i = 0; i < LODs.Num(); i++)
        LODs(i).InitResources();
}
void FSkeletalMeshObjectCPUSkin::ReleaseResources()
{
    for (INT i = 0; i < LODs.Num(); i++) {
        BeginReleaseResource(&LODs(i).VertexFactory);
        BeginReleaseResource(&LODs(i).Vertices);
        BeginReleaseResource(&LODs(i).ShadowVertices);
    }
}
void FSkeletalMeshObjectCPUSkin::UpdateDynamicData(FDynamicSkelMeshObjectData* data)
{
    delete DynamicData;
    DynamicData = data;
    CacheVertices(data->LODIndex, 1, 0);
}
void FSkeletalMeshObjectCPUSkin::GetTriangleDistances(FLOAT* distances, const FPlane& light, INT lodIndex) const
{
    GetDistances(distances, light, LODModels(SkeletalMesh)(lodIndex), reinterpret_cast<const BYTE*>(FinalVertices.GetData()), sizeof(FFinalVertex));
}

// a place in the vertices of every morph target, -1 for those without an effect. returns how many have one.
INT FSkeletalMeshObjectCPUSkin::StartMorphs(TArray<INT>& cursors) const
{
    constexpr FLOAT minWeight = 0.01f, maxWeight = 5.f;
    INT count = 0;
    const TArray<FActiveMorph>& morphs = DynamicData->ActiveMorphs;
    const INT lodIndex = DynamicData->LODIndex;
    for (INT i = 0; i < morphs.Num(); i++) {
        const FActiveMorph& morph = morphs(i);
        const UBOOL bActive = morph.Target && morph.Weight >= minWeight && morph.Weight <= maxWeight && lodIndex >= 0
            && lodIndex < MorphLODModels(morph.Target).Num() && MorphLODModels(morph.Target)(lodIndex).Vertices.Num();
        cursors.AddItem(bActive ? 0 : -1);
        count += bActive;
    }
    return count;
}

// the vertices of a target are in the order of those of the mesh
static void ApplyMorphs(FSoftSkinVertex& vertex, INT vertexIndex, const FDynamicSkelMeshObjectData& data, TArray<INT>& cursors)
{
    for (INT i = 0; i < cursors.Num(); i++) {
        const FActiveMorph& morph = data.ActiveMorphs(i);
        INT& cursor = cursors(i);
        const TArray<FMorphTargetVertex>* deltas = cursor >= 0 ? &MorphLODModels(morph.Target)(data.LODIndex).Vertices : nullptr;
        if (!deltas || cursor >= deltas->Num() || (*deltas)(cursor).SourceIdx != vertexIndex)
            continue;
        const FMorphTargetVertex& delta = (*deltas)(cursor);
        vertex.Position = vertex.Position + delta.PositionDelta * morph.Weight;
        auto& normal = reinterpret_cast<FPackedNormal&>(vertex.Tangents[2]);
        normal = FPackedNormal(normal.Unpack() + reinterpret_cast<const FPackedNormal&>(delta.TangentZDelta).Unpack() * morph.Weight);
        cursor++;
    }
}

// the last byte is what the device makes of a w of 0
static FPackedNormal PackSkinned(const FVector& v)
{
    const auto pack = [](FLOAT f) { return static_cast<BYTE>(std::clamp(f * 127.5f + 127.5f, 0.f, 255.f)); };
    FPackedNormal normal;
    normal.X = pack(v.X);
    normal.Y = pack(v.Y);
    normal.Z = pack(v.Z);
    return normal;
}

#if defined(__ARM_NEON)
// the matrices of a vertex over its place and its three tangents, four numbers at a time: the sums in the order of the plain code, so
// the results are the same
static void SkinVertex(const FMatrix* const* bones, const FLOAT* weights, INT count, const FVector& from, const FVector (&tangents)[3], FVector& position,
                       FVector (&skinned)[3])
{
    float32x4_t place = vdupq_n_f32(0.f), sums[3] = {place, place, place};
    for (INT b = 0; b < count; b++) {
        const FMatrix& bone = *bones[b];
        const float32x4_t x = vld1q_f32(&bone.XPlane.X), y = vld1q_f32(&bone.YPlane.X), z = vld1q_f32(&bone.ZPlane.X), w = vld1q_f32(&bone.WPlane.X);
        const auto turn = [&](const FVector& v) { return vaddq_f32(vaddq_f32(vmulq_n_f32(x, v.X), vmulq_n_f32(y, v.Y)), vmulq_n_f32(z, v.Z)); };
        place = vaddq_f32(place, vmulq_n_f32(vaddq_f32(turn(from), w), weights[b]));
        for (INT t = 0; t < 3; t++)
            sums[t] = vaddq_f32(sums[t], vmulq_n_f32(turn(tangents[t]), weights[b]));
    }
    const auto store = [](FVector& to, float32x4_t v) {
        vst1_f32(&to.X, vget_low_f32(v));
        to.Z = vgetq_lane_f32(v, 2);
    };
    store(position, place);
    for (INT t = 0; t < 3; t++)
        store(skinned[t], sums[t]);
}
#endif

void FSkeletalMeshObjectCPUSkin::CacheVertices(INT lodIndex, UBOOL bForce, UBOOL bUpdateShadowVertices)
{
    FLOD& lod = LODs(lodIndex);
    const FStaticLODModel& model = LODModels(SkeletalMesh)(lodIndex);
    if ((lodIndex != CachedVertexLOD || bForce) && DynamicData && lod.Vertices.VertexBufferRHI) {
        FinalVertices.Empty();
        FinalVertices.AddZeroed(model.NumVertices);
        TArray<INT> cursors;
        const UBOOL bMorph = StartMorphs(cursors) != 0;

        FFinalVertex* out = FinalVertices.GetData();
        INT vertexIndex = 0;
        for (INT c = 0; c < model.Chunks.Num(); c++) {
            const FSkelMeshChunk& chunk = model.Chunks(c);
            const FSoftSkinVertex* source = model.VertexBufferGPUSkin.Vertices.GetData() + chunk.BaseVertexIndex;
            const INT count = chunk.NumRigidVertices + chunk.NumSoftVertices;
            for (INT i = 0; i < count; i++, source++, out++, vertexIndex++) {
                FSoftSkinVertex vertex = *source;
                if (bMorph)
                    ApplyMorphs(vertex, vertexIndex, *DynamicData, cursors);
                FVector tangents[3];
                for (INT t = 0; t < 3; t++)
                    tangents[t] = reinterpret_cast<const FPackedNormal&>(vertex.Tangents[t]).Unpack();

                FVector position{}, skinned[3]{};
                const INT numInfluences = i < chunk.NumRigidVertices ? 1 : 4;
#if defined(__ARM_NEON)
                const FMatrix* bones[4];
                FLOAT weights[4] = {1.f};
                for (INT b = 0; b < numInfluences; b++) {
                    bones[b] = &DynamicData->ReferenceToLocal(chunk.BoneMap(vertex.InfluenceBones[b]));
                    if (numInfluences > 1)
                        weights[b] = vertex.InfluenceWeights[b] * (1.f / 255.f);
                }
                SkinVertex(bones, weights, numInfluences, vertex.Position, tangents, position, skinned);
#else
                for (INT b = 0; b < numInfluences; b++) {
                    const FMatrix& bone = DynamicData->ReferenceToLocal(chunk.BoneMap(vertex.InfluenceBones[b]));
                    const FLOAT weight = numInfluences == 1 ? 1.f : vertex.InfluenceWeights[b] * (1.f / 255.f);
                    position = position + TransformPoint(bone, vertex.Position) * weight;
                    for (INT t = 0; t < 3; t++)
                        skinned[t] = skinned[t] + TransformNormal(bone, tangents[t]) * weight;
                }
#endif
                out->Position = position;
                for (INT t = 0; t < 3; t++)
                    out->Tangents[t] = PackSkinned(skinned[t]);
                out->TexCoord = vertex.TexCoord;
            }
        }
        CachedVertexLOD = lodIndex;
        CachedShadowLOD = -1;
        auto* buffer = static_cast<FRHIBuffer*>(lod.Vertices.VertexBufferRHI);
        const DWORD size = FinalVertices.Num() * sizeof(FFinalVertex);
        std::memcpy(RHILockVertexBuffer(buffer, 0, size), FinalVertices.GetData(), size);
        RHIUnlockBuffer(buffer);
    }
    if (bUpdateShadowVertices && CachedShadowLOD != lodIndex) {
        lod.ShadowVertices.Update(FinalVertices.GetData(), model.NumVertices, sizeof(FFinalVertex));
        CachedShadowLOD = lodIndex;
    }
}

FSkeletalMeshObjectGPUSkin::FLOD::FLOD(USkeletalMesh* mesh, INT lodIndex)
    : SkeletalMesh(mesh), LODIndex(lodIndex), ShadowVertices(1.f, LODModels(mesh)(lodIndex).NumVertices)
{
}
// ---- port: skinning on the cpu, once a pose, for every pass that draws the mesh ----
// the gpu pays for a vertex program by its length, and a skinned one is 500 to 1,200 instructions against 30 to 60: a skinned
// index costs it eight times a static one, in every pass (the mesh's own colour, each light, each shadow). here the cpu skins a
// chunk once for a pose, the first time a pass is about to draw it, and all passes draw the result with a program that has no
// bone work left. EDAY_GPU_SKIN=1: the console's way
UBOOL FSkeletalMeshObjectGPUSkin::IsPreSkinOn()
{
#if defined(__ARM_NEON)
    static const UBOOL bOff = std::getenv("EDAY_GPU_SKIN") != nullptr;
    return !bOff;
#else
    return 0;
#endif
}

void FPreSkinnedVertexBuffer::InitRHI()
{
#if defined(__vita__)
    if (IsTourUndrawn())
        return;
#endif
    bReady = true;
}
void SettleSkinJobs(TArray<FSkinJob*>& jobs);
void FPreSkinnedVertexBuffer::ReleaseRHI()
{
    if (Jobs)
        SettleSkinJobs(*Jobs);
    GiveBack();
    FVertexBuffer::ReleaseRHI();
    for (FBufferRHIRef& buffer : Buffers)
        buffer = nullptr;
    bReady = bDrawn = false;
}

#if defined(__vita__)
// the skinned vertices of all meshes in one block of uncached memory. a pose takes a buffer the gpu is done with, and the one before
// it goes back with the frame that drew it last. with buffers of its own for every mesh and level of
// detail the block fills with ones nobody draws, and cached memory is no place for the rest: the gpu may read it before the cache has
// reached it, and draws a body from two poses. only the rendering thread comes here. EDAY_SKIN_RING=1: three buffers a mesh
struct FSkinBufferPool {
    struct FSpare {
        FBufferRHIRef Buffer;
        DWORD Frame; // the last one that drew it
    };
    std::vector<FSpare> Spares;
    std::vector<FPreSkinnedVertexBuffer*> Holders;
    struct {
        DWORD Turns, Made, TakenBack, Copied, Short;
    } Counts{};

    static bool IsOn()
    {
        static const bool off = std::getenv("EDAY_SKIN_RING") != nullptr;
        return !off;
    }
    // a buffer goes to another mesh only when the frames after its last one are done too: the end of a frame's scenes is told before
    // everything has read its vertices, and the thing drawn from it stood there in the other mesh's. EDAY_SKIN_REST=n: so many (2).
    // with no room left one frame has to do: the pose would be copied into each of its draws otherwise
    bool bShort = false;
    bool IsRested(DWORD frame) const
    {
        static const DWORD rest = std::getenv("EDAY_SKIN_REST") ? static_cast<DWORD>(std::clamp(std::atoi(std::getenv("EDAY_SKIN_REST")), 0, 8)) : 2;
        return Xdk::IsDeviceFrameDone(frame + (bShort ? std::min<DWORD>(rest, 1) : rest));
    }
    // (the last word holds the number of the pose's writing, for the device's check: VitaSubmit.cpp)
    static DWORD SizeFor(INT numVertices) { return (static_cast<DWORD>(numVertices) * sizeof(FPreSkinnedVertexBuffer::FVertex) + 4 + 0xfff) & ~0xfffu; }

    FBufferRHIRef Make(DWORD size)
    {
        void* const memory = host::SkinMemory(size);
        if (!memory)
            return nullptr;
        FBufferRHIRef buffer = RHICreateVertexBuffer(size, memory);
        static_cast<FRHIBuffer*>(buffer)->bPreSkinned = true;
        Counts.Made++;
        return buffer;
    }
    FBufferRHIRef Take(DWORD size)
    {
        Counts.Turns++;
        FBufferRHIRef buffer = Find(size);
        if (!buffer) {
            bShort = true;
            buffer = Find(size);
            bShort = false;
            Counts.Short += buffer != nullptr;
        }
        return buffer;
    }
    FBufferRHIRef Find(DWORD size)
    {
        size_t best = Spares.size();
        for (size_t i = 0; i < Spares.size(); i++) {
            const DWORD has = static_cast<FRHIBuffer*>(Spares[i].Buffer)->Size;
            if (has >= size && has <= size * 2 && (best == Spares.size() || has < static_cast<FRHIBuffer*>(Spares[best].Buffer)->Size) &&
                IsRested(Spares[i].Frame))
                best = i;
        }
        if (best != Spares.size()) {
            FBufferRHIRef buffer = Spares[best].Buffer;
            std::swap(Spares[best], Spares.back());
            Spares.pop_back();
            return buffer;
        }
        if (FBufferRHIRef buffer = Make(size))
            return buffer;
        // the spares of other sizes, then what meshes hold that the last frames did not draw
        if (DropSpares())
            if (FBufferRHIRef buffer = Make(size))
                return buffer;
        for (;;) {
            FPreSkinnedVertexBuffer* oldest = nullptr;
            for (FPreSkinnedVertexBuffer* const holder : Holders)
                if ((!oldest || holder->TurnedAt < oldest->TurnedAt) && !static_cast<FRHIBuffer*>(holder->Buffer)->bCopiedToDraw)
                    oldest = holder;
            if (!oldest || !IsRested(oldest->TurnedAt))
                return nullptr;
            oldest->GiveBack();
            Counts.TakenBack++;
            DropSpares();
            if (FBufferRHIRef buffer = Make(size))
                return buffer;
        }
    }
    bool DropSpares()
    {
        bool any = false;
        for (size_t i = Spares.size(); i-- > 0;)
            if (IsRested(Spares[i].Frame)) {
                std::swap(Spares[i], Spares.back());
                Spares.pop_back();
                any = true;
            }
        return any;
    }
    void Report()
    {
        DWORD held = 0, spare = 0;
        for (const FPreSkinnedVertexBuffer* const holder : Holders)
            held += static_cast<FRHIBuffer*>(holder->Buffer)->Size / 1024;
        for (const FSpare& s : Spares)
            spare += static_cast<FRHIBuffer*>(s.Buffer)->Size / 1024;
        std::fprintf(stderr, "skinned buffers: %u meshes hold %u KB, %u spare with %u KB; of %u turns %u made one, %u took one back from a mesh not drawn, %u took one that rested a single frame, %u found no "
                             "room (their draws take copies)\n", static_cast<unsigned>(Holders.size()), static_cast<unsigned>(held), static_cast<unsigned>(Spares.size()),
                     static_cast<unsigned>(spare), static_cast<unsigned>(Counts.Turns), static_cast<unsigned>(Counts.Made), static_cast<unsigned>(Counts.TakenBack), static_cast<unsigned>(Counts.Short),
                     static_cast<unsigned>(Counts.Copied));
        Counts = {};
    }
};
static FSkinBufferPool& SkinPool()
{
    static FSkinBufferPool& pool = *new FSkinBufferPool;
    return pool;
}
#endif

// the buffer goes to the next pose that asks, once the gpu is past its draws
void FPreSkinnedVertexBuffer::GiveBack()
{
    if (!Buffer)
        return;
#if defined(__vita__)
    if (FSkinBufferPool::IsOn()) {
        if (Jobs)
            SettleSkinJobs(*Jobs);
        FSkinBufferPool& pool = SkinPool();
        if (!static_cast<FRHIBuffer*>(Buffer)->bCopiedToDraw)
            pool.Spares.push_back({Buffer, TurnedAt});
        pool.Holders.erase(std::remove(pool.Holders.begin(), pool.Holders.end(), this), pool.Holders.end());
        SetBufferRHI(VertexBufferRHI, nullptr);
    }
#endif
    Buffer = nullptr;
}
void FPreSkinnedVertexBuffer::NoteDrawn()
{
    bDrawn = true;
#if defined(__vita__)
    // (the draw itself follows, inside the same frame. a write waits for the end of the last draw on its own all the same)
    TurnedAt = Xdk::GetDeviceFrame();
#endif
}
FPreSkinnedVertexBuffer::FVertex* FPreSkinnedVertexBuffer::Turn()
{
    if (!bReady)
        return nullptr;
#if defined(__vita__)
    if (FSkinBufferPool::IsOn()) {
        FSkinBufferPool& pool = SkinPool();
        GiveBack();
        const DWORD size = FSkinBufferPool::SizeFor(NumVertices);
        Buffer = pool.Take(size);
        if (!Buffer) {
            Buffer = RHICreateVertexBuffer(size);
            static_cast<FRHIBuffer*>(Buffer)->bPreSkinned = static_cast<FRHIBuffer*>(Buffer)->bCopiedToDraw = true;
            pool.Counts.Copied++;
        }
        pool.Holders.push_back(this);
        TurnedAt = Xdk::GetDeviceFrame();
        bDrawn = false;
        FRHIBuffer* const buffer = Buffer;
        SetBufferRHI(VertexBufferRHI, buffer);
        auto* const vertices = static_cast<FVertex*>(RHILockVertexBuffer(buffer, 0, 0));
        *reinterpret_cast<DWORD*>(buffer->Data + buffer->Size - 4) = buffer->Generation;
        return vertices;
    }
#endif
    if (!Buffers[0]) {
        const DWORD size = static_cast<DWORD>(NumVertices) * sizeof(FVertex);
        for (FBufferRHIRef& buffer : Buffers) {
#if defined(__vita__)
            buffer = RHICreateVertexBuffer(size, host::SkinMemory(size));
#else
            buffer = RHICreateVertexBuffer(size);
#endif
            static_cast<FRHIBuffer*>(buffer)->bPreSkinned = true;
            // (a chunk that is drawn before its first pose shows nothing)
            std::memset(static_cast<FRHIBuffer*>(buffer)->Data, 0, size);
        }
    }
    bDrawn = false;
    Current = (Current + 1) % NumBuffers;
    Buffer = Buffers[Current];
    FRHIBuffer* const buffer = Buffer;
    SetBufferRHI(VertexBufferRHI, buffer);
    // (waits only when the gpu has not read what was drawn from it three poses ago)
    return static_cast<FVertex*>(RHILockVertexBuffer(buffer, 0, 0));
}

#if defined(__ARM_NEON)
namespace {

// a chunk's vertices at the pose: the bones of a vertex summed by their weights, then its place and its three tangents through
// the sum. a tangent keeps its fourth byte (the side its basis is on)
void SkinChunk(const FSoftSkinVertex* source, INT count, const FMatrix* bones, const WORD* boneMap, FPreSkinnedVertexBuffer::FVertex* out)
{
    const float32x4_t none = vdupq_n_f32(0.f);
    // a tangent's number is a byte b for (2 b - 255) / 255. turned by rows with 14 bits behind the point it is a sum with 14 bits
    // too many, half of it plus 127.5 is the byte again
    const int16x8_t middle = vdupq_n_s16(255);
    const int32x4_t bias = vdupq_n_s32(255 << 14);
    const uint8x8_t side = vreinterpret_u8_u32(vdup_n_u32(0xff000000u));
    int16x4_t turnX = vdup_n_s16(0), turnY = turnX, turnZ = turnX;
    DWORD lastBones = 0, lastWeights = 0;
    bool any = false;
    float32x4_t x = none, y = none, z = none, w = none;
    for (INT i = 0; i < count; i++, source++, out++) {
        __builtin_prefetch(source + 4);
        __builtin_prefetch(out + 6, 1);
        // (every vertex goes by its weights, the ones with a single bone too: the four bone bytes lie last first in the
        // buffer, so "the first bone" is not at a fixed place, and a bone and its weight keep the same place either way)
        // (vertices beside each other mostly hang on the same bones by the same weights: the sum is kept from one to the next)
        DWORD theseBones, theseWeights;
        std::memcpy(&theseBones, source->InfluenceBones, 4);
        std::memcpy(&theseWeights, source->InfluenceWeights, 4);
        if (!any || theseBones != lastBones || theseWeights != lastWeights) {
            any = true;
            lastBones = theseBones;
            lastWeights = theseWeights;
            x = y = z = w = none;
            for (INT b = 0; b < 4; b++) {
                const BYTE byte = source->InfluenceWeights[b];
                if (!byte)
                    continue;
                const FLOAT* const m = &bones[boneMap[source->InfluenceBones[b]]].XPlane.X;
                if (byte == 255) {
                    x = vld1q_f32(m);
                    y = vld1q_f32(m + 4);
                    z = vld1q_f32(m + 8);
                    w = vld1q_f32(m + 12);
                    break;
                }
                const FLOAT weight = static_cast<FLOAT>(byte) * (1.f / 255.f);
                x = vmlaq_n_f32(x, vld1q_f32(m), weight);
                y = vmlaq_n_f32(y, vld1q_f32(m + 4), weight);
                z = vmlaq_n_f32(z, vld1q_f32(m + 8), weight);
                w = vmlaq_n_f32(w, vld1q_f32(m + 12), weight);
            }
            turnX = vqmovn_s32(vcvtq_n_s32_f32(x, 14));
            turnY = vqmovn_s32(vcvtq_n_s32_f32(y, 14));
            turnZ = vqmovn_s32(vcvtq_n_s32_f32(z, 14));
        }
        const float32x4_t place =
            vaddq_f32(vmlaq_n_f32(vmlaq_n_f32(vmulq_n_f32(x, source->Position.X), y, source->Position.Y), z, source->Position.Z), w);
        // (the fourth number lands on the first tangent, which is written next)
        vst1q_f32(&out->Position.X, place);
        // (nothing goes from the vector unit back to the core here: each such move stalls it for some twenty cycles)
        const uint8x8_t packed = vreinterpret_u8_u32(vld1_u32(reinterpret_cast<const uint32_t*>(source->Tangents)));
        const uint8x8_t packedLast = vreinterpret_u8_u32(vld1_dup_u32(reinterpret_cast<const uint32_t*>(source->Tangents + 2)));
        const auto numbers = [&](uint8x8_t bytes) { return vsubq_s16(vreinterpretq_s16_u16(vshll_n_u8(bytes, 1)), middle); };
        const auto turn = [&](int16x4_t v) {
            const int32x4_t sum = vmlal_lane_s16(vmlal_lane_s16(vmlal_lane_s16(bias, turnX, v, 0), turnY, v, 1), turnZ, v, 2);
            return vqshrun_n_s32(sum, 15);
        };
        const int16x8_t two = numbers(packed);
        const uint8x8_t turned = vqmovn_u16(vcombine_u16(turn(vget_low_s16(two)), turn(vget_high_s16(two))));
        const uint16x4_t last = turn(vget_low_s16(numbers(packedLast)));
        const uint8x8_t turnedLast = vqmovn_u16(vcombine_u16(last, last));
        vst1_u32(reinterpret_cast<uint32_t*>(out->Tangents), vreinterpret_u32_u8(vbsl_u8(side, packed, turned)));
        vst1_lane_u32(reinterpret_cast<uint32_t*>(out->Tangents + 2), vreinterpret_u32_u8(vbsl_u8(side, packedLast, turnedLast)), 0);
    }
}

// how much the cpu skins, every 600 poses turned: vertices and the time for them
struct {
    DWORD Turns, Chunks, Vertices, Micros;
    DWORD Again; // poses that took the last one's buffer, which nothing had been drawn from
    DWORD OtherLOD; // draws of another level of detail than the bones in hand are for
    DWORD Ready, Taken, Waited, WaitMicros; // chunks a helper had done in time, not begun yet, and in the middle of
} GPreSkinCounts;

}

// a chunk for a helper thread. queued: whoever comes first takes it, a helper or the rendering thread that is about to draw it
struct FSkinJob {
    enum EState : int { Free, Queued, Running, Done, Claimed };
    std::atomic<int> State{Free};
    const FSoftSkinVertex* Source;
    INT Count;
    const FMatrix* Bones;
    const WORD* BoneMap;
    FPreSkinnedVertexBuffer::FVertex* Out;
};
#if defined(__vita__)
namespace {
// the skinning a frame needs begins when the poses come in and runs on the cores that have room, while the rendering thread
// does the frame's visibility and its other draws. the slots are never freed. EDAY_SKIN_THREADS=n helpers (2), 0 for none
constexpr DWORD MostJobs = 512;
FSkinJob GSkinJobs[MostJobs];
// the jobs not taken yet, under the lock. helpers take the newest: the rendering thread comes for the oldest first, and both at the
// same end meant that it found the next one not begun or half done
WORD GSkinWaiting[MostJobs];
DWORD GSkinNumWaiting;
std::mutex GSkinLock;
SceUID GSkinWake = -1;

int SkinThread(SceSize, void*)
{
    for (;;) {
        // (a wait the kernel refuses is a look every half millisecond)
        if (sceKernelWaitSema(GSkinWake, 1, nullptr) < 0)
            sceKernelDelayThread(500);
        FSkinJob* job;
        {
            const std::lock_guard<std::mutex> guard(GSkinLock);
            if (!GSkinNumWaiting)
                continue;
            job = &GSkinJobs[GSkinWaiting[--GSkinNumWaiting]];
        }
        int expected = FSkinJob::Queued;
        if (!job->State.compare_exchange_strong(expected, FSkinJob::Running)) {
            // (the rendering thread did this one itself)
            job->State.store(FSkinJob::Free, std::memory_order_release);
            continue;
        }
        SkinChunk(job->Source, job->Count, job->Bones, job->BoneMap, job->Out);
        job->State.store(FSkinJob::Done, std::memory_order_release);
    }
    return 0;
}
bool HasSkinThreads()
{
    static int threads = -1;
    if (threads < 0) {
        threads = 0;
        const int wanted = std::getenv("EDAY_SKIN_THREADS") ? std::clamp(std::atoi(std::getenv("EDAY_SKIN_THREADS")), 0, 3) : 2;
        GSkinWake = wanted ? sceKernelCreateSema("skinning", 0, 0, MostJobs * 2, nullptr) : -1;
        for (int i = 0; i < wanted && GSkinWake >= 0; i++) {
            const SceUID thread = sceKernelCreateThread("skinning", SkinThread, port::RenderPriority + 1, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
            threads += thread >= 0 && sceKernelStartThread(thread, 0, nullptr) >= 0;
        }
        std::fprintf(stderr, "cpu skinning: %d helper threads\n", threads);
    }
    return threads > 0;
}
// null when every slot is taken
FSkinJob* QueueSkinning(const FSoftSkinVertex* source, INT count, const FMatrix* bones, const WORD* boneMap, FPreSkinnedVertexBuffer::FVertex* out)
{
    static DWORD next;
    for (DWORD tries = 0; tries < 32; tries++) {
        const DWORD slot = next++ % MostJobs;
        FSkinJob& job = GSkinJobs[slot];
        if (job.State.load(std::memory_order_acquire) != FSkinJob::Free)
            continue;
        job.Source = source;
        job.Count = count;
        job.Bones = bones;
        job.BoneMap = boneMap;
        job.Out = out;
        job.State.store(FSkinJob::Queued, std::memory_order_release);
        {
            const std::lock_guard<std::mutex> guard(GSkinLock);
            GSkinWaiting[GSkinNumWaiting++] = static_cast<WORD>(slot);
        }
        sceKernelSignalSema(GSkinWake, 1);
        return &job;
    }
    return nullptr;
}
// the job is over for its owner: true when a helper did it, false when the owner has to. waits only for one in the middle
bool SettleSkinning(FSkinJob* job)
{
    int expected = FSkinJob::Queued;
    if (job->State.compare_exchange_strong(expected, FSkinJob::Claimed)) {
        GPreSkinCounts.Taken++;
        return false;
    }
    if (job->State.load(std::memory_order_acquire) == FSkinJob::Done) {
        GPreSkinCounts.Ready++;
    } else {
        const DOUBLE start = appSeconds();
        while (job->State.load(std::memory_order_acquire) != FSkinJob::Done)
            sceKernelDelayThread(50);
        GPreSkinCounts.Waited++;
        GPreSkinCounts.WaitMicros += static_cast<DWORD>((appSeconds() - start) * 1.e6);
    }
    job->State.store(FSkinJob::Free, std::memory_order_release);
    return true;
}
}
#else
namespace {
bool HasSkinThreads() { return false; }
FSkinJob* QueueSkinning(const FSoftSkinVertex*, INT, const FMatrix*, const WORD*, FPreSkinnedVertexBuffer::FVertex*) { return nullptr; }
bool SettleSkinning(FSkinJob*) { return false; }
}
#endif
#endif

void SettleSkinJobs(TArray<FSkinJob*>& jobs)
{
#if defined(__ARM_NEON)
    for (INT i = 0; i < jobs.Num(); i++)
        if (jobs(i)) {
            SettleSkinning(jobs(i));
            jobs(i) = nullptr;
        }
#endif
}
void FSkeletalMeshObjectGPUSkin::FLOD::SettleJobs() { SettleSkinJobs(Jobs); }
// the next of the skinned buffers for the pose in hand
void FSkeletalMeshObjectGPUSkin::FLOD::TurnBuffers()
{
#if defined(__ARM_NEON)
    if (PreSkinned.Holds()) {
        if (TurnedFor == Pose)
            return;
        // (a pose that another one followed before anything was drawn: the gpu was given nothing of its buffer)
        if (Writing && TurnedFor && !PreSkinned.bDrawn) {
            TurnedFor = Pose;
            GPreSkinCounts.Again++;
            return;
        }
    } else {
        // (nothing of any pose is left when the buffer was taken away)
        for (INT c = 0; c < ChunkPose.Num(); c++)
            ChunkPose(c) = 0;
    }
    Writing = PreSkinned.Turn();
    TurnedFor = Pose;
    if (++GPreSkinCounts.Turns >= 600) {
        std::fprintf(stderr, "cpu skinning in 600 poses: %u chunks, %u vertices, %.2f ms a pose in the rendering thread (%.0f ns a vertex); %u chunks ready from the "
                             "helpers, %u not begun, %u waited for (%.2f ms a pose); %u poses made anew before they were drawn\n", static_cast<unsigned>(GPreSkinCounts.Chunks),
                     static_cast<unsigned>(GPreSkinCounts.Vertices), GPreSkinCounts.Micros / 1000. / GPreSkinCounts.Turns,
                     GPreSkinCounts.Vertices ? GPreSkinCounts.Micros * 1000. / GPreSkinCounts.Vertices : 0., static_cast<unsigned>(GPreSkinCounts.Ready),
                     static_cast<unsigned>(GPreSkinCounts.Taken), static_cast<unsigned>(GPreSkinCounts.Waited), GPreSkinCounts.WaitMicros / 1000. / GPreSkinCounts.Turns,
                     static_cast<unsigned>(GPreSkinCounts.Again));
        if (GPreSkinCounts.OtherLOD)
            std::fprintf(stderr, "cpu skinning: %u draws of a level of detail that is not the pose's, with the vertices of an older one\n",
                         static_cast<unsigned>(GPreSkinCounts.OtherLOD));
        GPreSkinCounts = {};
#if defined(__vita__)
        if (FSkinBufferPool::IsOn())
            SkinPool().Report();
#endif
    }
#endif
}

void FSkeletalMeshObjectGPUSkin::PreSkinChunk(INT lodIndex, INT chunkIndex)
{
#if defined(__ARM_NEON)
    FLOD& lod = LODs(lodIndex);
    // (the bones in hand are those of the lod they were made for: another lod keeps what it had)
    if (!DynamicData || DynamicData->LODIndex != lodIndex || chunkIndex >= lod.ChunkPose.Num()) {
        GPreSkinCounts.OtherLOD += DynamicData && DynamicData->LODIndex != lodIndex;
        lod.PreSkinned.NoteDrawn();
        return;
    }
    lod.TurnBuffers();
    lod.PreSkinned.NoteDrawn();
    lod.DrawnPose(chunkIndex) = lod.LastDrawn = lod.Pose;
    if (!lod.Writing || lod.ChunkPose(chunkIndex) == lod.Pose)
        return;
    STAGE_SCOPE("render: skinning not done by the helpers");
    lod.ChunkPose(chunkIndex) = lod.Pose;
    if (FSkinJob* const job = lod.Jobs(chunkIndex)) {
        lod.Jobs(chunkIndex) = nullptr;
        if (SettleSkinning(job))
            return;
    }
    const FStaticLODModel& model = LODModels(SkeletalMesh)(lodIndex);
    const FSkelMeshChunk& chunk = model.Chunks(chunkIndex);
    const INT count = chunk.NumRigidVertices + chunk.NumSoftVertices;
    if (count <= 0 || chunk.BaseVertexIndex + count > model.VertexBufferGPUSkin.Vertices.Num() || chunk.BaseVertexIndex + count > lod.PreSkinned.NumVertices)
        return;
    const DOUBLE start = appSeconds();
    SkinChunk(model.VertexBufferGPUSkin.Vertices.GetData() + chunk.BaseVertexIndex, count, DynamicData->ReferenceToLocal.GetData(),
              chunk.BoneMap.GetData(), lod.Writing + chunk.BaseVertexIndex);
    GPreSkinCounts.Micros += static_cast<DWORD>((appSeconds() - start) * 1.e6);
    GPreSkinCounts.Chunks++;
    GPreSkinCounts.Vertices += static_cast<DWORD>(count);
#endif
}

void FSkeletalMeshObjectGPUSkin::FLOD::InitResources(FSkeletalMeshObjectGPUSkin* owner)
{
    const FStaticLODModel& model = LODModels(SkeletalMesh)(LODIndex);
    const FVertexBuffer& buffer = model.VertexBufferGPUSkin;
    constexpr INT stride = sizeof(FSoftSkinVertex);
    const UBOOL bPreSkin = IsPreSkinOn() && model.NumVertices > 0;
    // (a packed buffer has no places: it is drawn only together with the skinned one)
    const UBOOL bPacked = bPreSkin && FSkeletalMeshVertexBuffer::IsPackingOn();
    if (bPreSkin) {
        PreSkinned.NumVertices = model.NumVertices;
        PreSkinned.Jobs = &Jobs;
        ChunkPose.Empty();
        ChunkPose.AddZeroed(model.Chunks.Num());
        SettleJobs();
        Jobs.Empty();
        Jobs.AddZeroed(model.Chunks.Num());
        DrawnPose.Empty();
        DrawnPose.AddZeroed(model.Chunks.Num());
        TurnedFor = LastDrawn = 0;
        Writing = nullptr;
        BeginInitResource(&PreSkinned);
    }
    VertexFactories.Empty();
    for (INT i = 0; i < model.Chunks.Num(); i++) {
        auto* factory = new FGPUSkinVertexFactory;
        VertexFactories.Items.AddItem(factory);
        factory->BoneMatrices.AddZeroed(MaxGPUSkinBones);
        FGPUSkinVertexFactory::FDataType data;
        data.Position = Component(buffer, 0, stride, VET_Float3);
        for (INT t = 0; t < 3; t++)
            data.TangentBasis[t] = Component(buffer, 0xc + t * 4, stride, VET_PackedNormal);
        data.TextureCoordinates[data.NumTextureCoordinates++] = Component(buffer, 0x18, stride, VET_Float2);
        data.BoneIndices = Component(buffer, 0x20, stride, VET_UByte4);
        data.BoneWeights = Component(buffer, 0x24, stride, VET_UByte4N);
        if (bPacked) {
            constexpr INT packed = sizeof(FSkeletalMeshVertexBuffer::FPackedVertex);
            data.NumTextureCoordinates = 0;
            data.TextureCoordinates[data.NumTextureCoordinates++] = Component(buffer, 0, packed, VET_Float2);
            data.BoneIndices = Component(buffer, 8, packed, VET_UByte4);
            data.BoneWeights = Component(buffer, 12, packed, VET_UByte4N);
        }
        if (bPreSkin) {
            constexpr INT skinned = sizeof(FPreSkinnedVertexBuffer::FVertex);
            data.Position = Component(PreSkinned, 0, skinned, VET_Float3);
            for (INT t = 0; t < 3; t++)
                data.TangentBasis[t] = Component(PreSkinned, 0xc + t * 4, skinned, VET_PackedNormal);
            factory->PreSkinObject = owner;
            factory->PreSkinLOD = LODIndex;
            factory->PreSkinChunk = i;
        }
        SetVertexFactoryData(factory, data);
        BeginInitResource(factory);
    }
    if (NeedsShadowVolumes())
        BeginInitResource(&ShadowVertices);
}

FSkeletalMeshObjectGPUSkin::FSkeletalMeshObjectGPUSkin(USkeletalMesh* mesh) : FSkeletalMeshObjectBase(mesh)
{
    for (INT i = 0; i < LODModels(mesh).Num(); i++)
        LODs.Items.AddItem(new FLOD(mesh, i));
    InitResources();
}
void FSkeletalMeshObjectGPUSkin::InitResources()
{
    for (INT i = 0; i < LODs.Num(); i++)
        LODs(i).InitResources(this);
}
void FSkeletalMeshObjectGPUSkin::ReleaseResources()
{
    for (INT i = 0; i < LODs.Num(); i++) {
        for (INT f = 0; f < LODs(i).VertexFactories.Num(); f++)
            BeginReleaseResource(&LODs(i).VertexFactories(f));
        if (LODs(i).PreSkinned.NumVertices)
            BeginReleaseResource(&LODs(i).PreSkinned);
        BeginReleaseResource(&LODs(i).ShadowVertices);
    }
}
void FSkeletalMeshObjectGPUSkin::UpdateDynamicData(FDynamicSkelMeshObjectData* data)
{
    // (the helpers read the bones that go)
    for (INT i = 0; i < LODs.Num(); i++)
        LODs(i).SettleJobs();
    delete DynamicData;
    DynamicData = data;
    const FStaticLODModel& model = LODModels(SkeletalMesh)(data->LODIndex);
    for (INT c = 0; c < model.Chunks.Num(); c++) {
        const FSkelMeshChunk& chunk = model.Chunks(c);
        FGPUSkinVertexFactory& factory = LODs(data->LODIndex).VertexFactories(c);
        for (INT b = 0; b < chunk.BoneMap.Num(); b++) {
            const FPlane* rows = &data->ReferenceToLocal(chunk.BoneMap(b)).XPlane;
            for (INT r = 0; r < 4; r++) {
                factory.BoneMatrices(b).M[0][r] = rows[r].X;
                factory.BoneMatrices(b).M[1][r] = rows[r].Y;
                factory.BoneMatrices(b).M[2][r] = rows[r].Z;
            }
        }
        factory.MaxBoneInfluences = std::min(chunk.MaxBoneInfluences, 4);
    }
    FLOD& lod = LODs(data->LODIndex);
    lod.Pose++;
#if defined(__ARM_NEON)
    // what was drawn at the last pose that was drawn will be at this one: the helpers begin on it now. (a thing a scene moves gets
    // two poses before each draw, one as it is moved and one with its animation)
    constexpr DWORD mostUndrawn = 4;
    bool begins = false;
    for (INT c = 0; c < lod.DrawnPose.Num() && c < model.Chunks.Num() && lod.PreSkinned.bReady && IsPreSkinOn(); c++) {
        if (!lod.LastDrawn || lod.DrawnPose(c) != lod.LastDrawn || lod.Pose - lod.LastDrawn > mostUndrawn || !HasSkinThreads())
            continue;
        const FSkelMeshChunk& chunk = model.Chunks(c);
        const INT count = chunk.NumRigidVertices + chunk.NumSoftVertices;
        if (count <= 0 || chunk.BaseVertexIndex + count > model.VertexBufferGPUSkin.Vertices.Num() || chunk.BaseVertexIndex + count > lod.PreSkinned.NumVertices)
            continue;
        if (!begins) {
            begins = true;
            lod.TurnBuffers();
        }
        if (lod.Writing)
            lod.Jobs(c) = QueueSkinning(model.VertexBufferGPUSkin.Vertices.GetData() + chunk.BaseVertexIndex, count, data->ReferenceToLocal.GetData(),
                                        chunk.BoneMap.GetData(), lod.Writing + chunk.BaseVertexIndex);
    }
#endif
    CachedShadowLOD = -1;
}
void FSkeletalMeshObjectGPUSkin::GetTriangleDistances(FLOAT* distances, const FPlane& light, INT lodIndex) const
{
    GetDistances(distances, light, LODModels(SkeletalMesh)(lodIndex), reinterpret_cast<const BYTE*>(ShadowPositions.GetData()), sizeof(FVector));
}
// the shadow volume needs the positions on the cpu as well
void FSkeletalMeshObjectGPUSkin::CacheVertices(INT lodIndex, UBOOL bForce, UBOOL bUpdateShadowVertices)
{
    FLOD& lod = LODs(lodIndex);
    if ((lodIndex == CachedShadowLOD && !bForce) || !bUpdateShadowVertices || !DynamicData || !lod.ShadowVertices.VertexBufferRHI)
        return;
    const FStaticLODModel& model = LODModels(SkeletalMesh)(lodIndex);
    ShadowPositions.Empty();
    ShadowPositions.AddZeroed(model.NumVertices);
    FVector* out = ShadowPositions.GetData();
    for (INT c = 0; c < model.Chunks.Num(); c++) {
        const FSkelMeshChunk& chunk = model.Chunks(c);
        const FSoftSkinVertex* vertex = model.VertexBufferGPUSkin.Vertices.GetData() + chunk.BaseVertexIndex;
        const auto bone = [&](INT b) -> const FMatrix& { return DynamicData->ReferenceToLocal(chunk.BoneMap(vertex->InfluenceBones[b])); };
        for (INT i = 0; i < chunk.NumRigidVertices; i++, vertex++)
            *out++ = TransformPoint(bone(0), vertex->Position);
        for (INT i = 0; i < chunk.NumSoftVertices; i++, vertex++) {
            FVector position{};
            for (INT b = 0; b < 4; b++)
                position = position + TransformPoint(bone(b), vertex->Position) * (vertex->InfluenceWeights[b] * (1.f / 255.f));
            *out++ = position;
        }
    }
    lod.ShadowVertices.Update(ShadowPositions.GetData(), model.NumVertices, sizeof(FVector));
    CachedShadowLOD = lodIndex;
}

FSkeletalMeshObject* CreateSkeletalMeshObject(USkeletalMeshComponent* component, UBOOL bCPUSkinned)
{
    if (bCPUSkinned)
        return new FSkeletalMeshObjectCPUSkin(component->SkeletalMesh);
    return new FSkeletalMeshObjectGPUSkin(component->SkeletalMesh);
}
