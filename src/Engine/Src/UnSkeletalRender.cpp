// skins the vertices of skeletal meshes, on the cpu or with matrices for the vertex shader.
#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif
#include "UnSkeletalRender.h"

#include <algorithm>
#include <cstring>

#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnMatrix.h"
#include "UnRenderingThread.h"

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
    SetVertexShaderValue(context, vertexShader, BoneMatrices, &skin->BoneMatrices.GetData()->M[0][0], skin->BoneMatrices.Num() * 3);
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
static void UpdateReferenceToLocal(TArray<FMatrix>& referenceToLocal, const USkeletalMeshComponent* component, INT lodIndex)
{
    USkeletalMesh* mesh = component->SkeletalMesh;
    const TArray<FMatrix>& inverse = mesh->RefBasesInvMatrix;
    const USkeletalMeshComponent* parent = component->ParentAnimComponent;
    const UBOOL bUseParent = parent && component->ParentBoneMap.Num() == RefSkeleton(mesh).Num();
    const TArray<FMatrix>& bases = bUseParent ? parent->SpaceBases : component->SpaceBases;

    referenceToLocal.Empty();
    referenceToLocal.AddZeroed(inverse.Num());
    const TArray<WORD>& bones = LODModels(mesh)(lodIndex).ActiveBoneIndices;
    for (INT i = 0; i < bones.Num(); i++) {
        const INT bone = bones(i);
        const INT source = bUseParent ? component->ParentBoneMap(bone) : bone;
        referenceToLocal(bone) = bone < inverse.Num() && source >= 0 && source < bases.Num() ? inverse(bone) * bases(source) : MatrixIdentity;
    }
}

FDynamicSkelMeshObjectData::FDynamicSkelMeshObjectData(const USkeletalMeshComponent* component, INT lodIndex)
    : MeshSpaceBases(component->SpaceBases), LODIndex(lodIndex)
{
    UpdateReferenceToLocal(ReferenceToLocal, component, lodIndex);
}

class FUpdateSkelMeshDataCommand final : public FRenderCommand {
public:
    FUpdateSkelMeshDataCommand(FSkeletalMeshObjectBase* object, FDynamicSkelMeshObjectData* data) : Object(object), Data(data) {}
    // 8257fa90
    DWORD Execute() override
    {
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
void FSkeletalMeshObjectGPUSkin::FLOD::InitResources()
{
    const FStaticLODModel& model = LODModels(SkeletalMesh)(LODIndex);
    const FVertexBuffer& buffer = model.VertexBufferGPUSkin;
    constexpr INT stride = sizeof(FSoftSkinVertex);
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
        LODs(i).InitResources();
}
void FSkeletalMeshObjectGPUSkin::ReleaseResources()
{
    for (INT i = 0; i < LODs.Num(); i++) {
        for (INT f = 0; f < LODs(i).VertexFactories.Num(); f++)
            BeginReleaseResource(&LODs(i).VertexFactories(f));
        BeginReleaseResource(&LODs(i).ShadowVertices);
    }
}
void FSkeletalMeshObjectGPUSkin::UpdateDynamicData(FDynamicSkelMeshObjectData* data)
{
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
