// says where the parts of a vertex lie in the vertex buffers, for the shaders of one kind of mesh.
#include "UnVertexFactory.h"
#include "EngineXdk.h"
#include "UnModel.h"
#include "UnRenderingThread.h"
#include "UnTerrainRender.h"
#include <atomic>
#include <cstring>

#if defined(__vita__)
namespace host {
// HostVita.h
bool FreeSkinMemory(void* memory);
extern bool GWritesBack;
void CopyByEngine(const void* from, size_t bytes);
}
#endif

UBOOL GAllowShadowVolumes = 1;

template <class Factory>
class TSetDataCommand final : public FRenderCommand {
public:
    TSetDataCommand(Factory* factory, const typename Factory::FDataType& data) : Resource(factory), Data(data) {}
    DWORD Execute() override
    {
        Resource->Data = Data;
        Resource->UpdateRHI();
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("TSetResourceDataCommand"); }

private:
    Factory* Resource;
    typename Factory::FDataType Data;
};
template <class Factory>
static void SetData(Factory* factory, const typename Factory::FDataType& data)
{
    if (GIsThreadedRendering)
        EnqueueRenderCommand<TSetDataCommand<Factory>>(factory, data);
    else
        TSetDataCommand<Factory>(factory, data).Execute();
}
void SetVertexFactoryData(FLocalVertexFactory* factory, const FLocalVertexFactory::FDataType& data) { SetData(factory, data); }
void SetVertexFactoryData(FLocalShadowVertexFactory* factory, const FLocalShadowVertexFactory::FDataType& data) { SetData(factory, data); }
void SetVertexFactoryData(FTerrainVertexFactory* factory, const FTerrainVertexFactory::FDataType& data) { SetData(factory, data); }

// 825916e8
static UBOOL ShouldCacheShadowVolume(DWORD, const FMaterial*, const FShaderType* shaderType)
{
    return !appStricmp(shaderType->Name, TEXT("FShadowVolumeVertexShader"));
}
// 823e2388
static UBOOL ShouldCacheAll(DWORD, const FMaterial*, const FShaderType*) { return 1; }
// 82591688
static FVertexFactoryShaderParameters* ConstructLocalParameters() { return new FLocalVertexFactoryShaderParameters; }

// 82abdf90, 82abdfc8
FVertexFactoryType FLocalVertexFactory::StaticType(TEXT("FLocalVertexFactory"), TEXT("LocalVertexFactory"), 1, 1, ConstructLocalParameters,
                                                   ShouldCacheAll, 0x153);
FVertexFactoryType FLocalShadowVertexFactory::StaticType(TEXT("FLocalShadowVertexFactory"), TEXT("LocalVertexFactory"), 0, 0,
                                                         ConstructLocalParameters, ShouldCacheShadowVolume, 0x153);

// 825915d8
void FLocalVertexFactoryShaderParameters::Bind(const FShaderParameterMap& map)
{
    LocalToWorld.Bind(map, TEXT("LocalToWorld"));
    WorldToLocal.Bind(map, TEXT("WorldToLocal"), 1);
}
// 82591638
void FLocalVertexFactoryShaderParameters::Serialize(FArchive& ar) { ar << LocalToWorld << WorldToLocal; }
// 825df3f8: the shader needs only the rotation of the way back
void FLocalVertexFactoryShaderParameters::SetLocalToWorld(FCommandContextRHI* context, FShader* vertexShader, const FMatrix& localToWorld,
                                                          const FMatrix& worldToLocal) const
{
    SetVertexShaderValue(context, vertexShader, LocalToWorld, &localToWorld.XPlane.X, 4);
    SetVertexShaderValue(context, vertexShader, WorldToLocal, &worldToLocal.XPlane.X, 3);
}

// 82591cd0
void FVertexFactory::ReleaseRHI()
{
    Declaration = nullptr;
    VertexShadowDeclaration = nullptr;
    DirectionalVertexLightDeclaration = nullptr;
    NumStreams = 0;
}
// 82591a48
void FVertexFactory::Set(FCommandContextRHI* context) const
{
    for (INT i = 0; i < NumStreams; i++)
        RHISetStreamSource(context, i, Streams[i].VertexBuffer, Streams[i].Stride);
}
// 82591af0
void FVertexFactory::SetVertexShadow(FCommandContextRHI* context, const FVertexBuffer* shadowBuffer) const
{
    Set(context);
    RHISetStreamSource(context, NumStreams, shadowBuffer, sizeof(FLOAT));
}
// 82591be0
void FVertexFactory::SetVertexLight(FCommandContextRHI* context, const FVertexBuffer* lightBuffer) const
{
    Set(context);
    RHISetStreamSource(context, NumStreams, lightBuffer, 3 * sizeof(FColor));
}
// 82591d48
void FVertexFactory::GetStreamStrides(DWORD (&strides)[MaxVertexElementCount]) const
{
    for (INT i = 0; i < MaxVertexElementCount; i++)
        strides[i] = i < NumStreams ? Streams[i].Stride : 0;
}
FVertexElement FVertexFactory::AccessStreamComponent(const FVertexStreamComponent& component, BYTE usage, BYTE usageIndex)
{
    INT stream = 0;
    while (stream < NumStreams && (Streams[stream].VertexBuffer != component.VertexBuffer || Streams[stream].Stride != component.Stride))
        stream++;
    if (stream == NumStreams)
        Streams[NumStreams++] = {component.VertexBuffer, component.Stride};
    return {static_cast<BYTE>(stream), component.Offset, component.Type, usage, usageIndex};
}
// 82591e50: the declarations for baked light have one stream more
void FVertexFactory::InitDeclarations(const FVertexElementList& elements, UBOOL vertexShadow, UBOOL vertexLight)
{
    Declaration = RHICreateVertexDeclaration(elements.Elements, elements.Num);
    const BYTE extraStream = static_cast<BYTE>(NumStreams);
    if (vertexShadow) {
        FVertexElementList list = elements;
        list.Add({extraStream, 0, VET_Float1, VEU_BlendWeight, 0});
        VertexShadowDeclaration = RHICreateVertexDeclaration(list.Elements, list.Num);
    }
    if (vertexLight) {
        FVertexElementList list = elements;
        for (BYTE i = 0; i < 3; i++)
            list.Add({extraStream, static_cast<BYTE>(i * sizeof(FColor)), VET_Color, VEU_TextureCoordinate, static_cast<BYTE>(5 + i)});
        DirectionalVertexLightDeclaration = RHICreateVertexDeclaration(list.Elements, list.Num);
    }
}

// 82591328: the shader always reads four texture coordinates, the last one is repeated. without a coordinate for the light map
// the first one is used.
void FLocalVertexFactory::InitRHI()
{
    constexpr BYTE tangentUsages[] = {VEU_Tangent, VEU_Binormal, VEU_Normal};
    FVertexElementList elements;
    elements.Add(AccessStreamComponent(Data.Position, VEU_Position));
    for (INT i = 0; i < 3; i++)
        if (Data.TangentBasis[i].VertexBuffer)
            elements.Add(AccessStreamComponent(Data.TangentBasis[i], tangentUsages[i]));
    const INT numCoordinates = Data.NumTextureCoordinates;
    if (numCoordinates)
        for (INT i = 0; i < 4; i++)
            elements.Add(AccessStreamComponent(Data.TextureCoordinates[i < numCoordinates ? i : numCoordinates - 1], VEU_TextureCoordinate, static_cast<BYTE>(i)));
    if (Data.LightMapCoordinate.VertexBuffer)
        elements.Add(AccessStreamComponent(Data.LightMapCoordinate, VEU_Color));
    else if (numCoordinates)
        elements.Add(AccessStreamComponent(Data.TextureCoordinates[0], VEU_Color));
    InitDeclarations(elements, 1, 1);
}
// 82457bb8
void FLocalShadowVertexFactory::InitRHI()
{
    FVertexElementList elements;
    elements.Add(AccessStreamComponent(Data.Position, VEU_Position));
    elements.Add(AccessStreamComponent(Data.ShadowExtrusion, VEU_TextureCoordinate));
    InitDeclarations(elements, 1, 1);
}

FRHIBuffer::FRHIBuffer(DWORD size, DWORD stride, void* externalData)
    : Data(static_cast<BYTE*>(externalData)), Size(size), Stride(stride), bExternalData(externalData != nullptr)
{
    static std::atomic<QWORD> lastId;
    Id = ++lastId;
    if (!Data)
        Data = static_cast<BYTE*>(GMalloc->PhysicalAlloc((size + 3) & ~3u, 1));
#if defined(__vita__)
    // (what comes filled is never locked: the gpu has to find it in memory too)
    if (bExternalData && host::GWritesBack)
        host::CopyByEngine(Data, size);
#endif
}
FRHIBuffer::~FRHIBuffer()
{
#if defined(__vita__)
    if (!bExternalData && Xdk::FreeBufferLater(*this, bPreSkinned ? [](void* memory) { if (!host::FreeSkinMemory(memory)) GMalloc->PhysicalFree(memory); }
                                                                  : [](void* memory) { GMalloc->PhysicalFree(memory); }))
        return;
#endif
    Xdk::ReleaseBuffer(*this);
#if defined(__vita__)
    if (bPreSkinned && host::FreeSkinMemory(Data))
        return;
#endif
    if (!bExternalData)
        GMalloc->PhysicalFree(Data);
}
FBufferRHIRef RHICreateVertexBuffer(DWORD size, void* externalData) { return new FRHIBuffer(size, 0, externalData); }
FBufferRHIRef RHICreateIndexBuffer(DWORD stride, DWORD size, void* externalData) { return new FRHIBuffer(size, stride, externalData); }
// 825912b8: always from the start, the offset is not used
void* RHILockVertexBuffer(FRHIBuffer* buffer, DWORD, DWORD)
{
    Xdk::PrepareBufferWrite(*buffer);
    buffer->Generation++;
    return buffer->Data;
}
// 8259cbd8: no size means all of it, from the start
void* RHILockIndexBuffer(FRHIBuffer* buffer, DWORD offset, DWORD size)
{
    Xdk::PrepareBufferWrite(*buffer);
    buffer->Generation++;
    return buffer->Data + (size ? offset : 0);
}
void RHIUnlockBuffer([[maybe_unused]] FRHIBuffer* buffer)
{
#if defined(__vita__)
    if (host::GWritesBack && buffer && !buffer->bPreSkinned)
        host::CopyByEngine(buffer->Data, buffer->Size);
#endif
}
void SetBufferRHI(void*& member, FRHIBuffer* buffer)
{
    auto* old = static_cast<FRHIBuffer*>(member);
    member = buffer;
    if (buffer)
        buffer->AddRef();
    if (old)
        old->Release();
}

static void CreateIndexBuffer(void*& member, const void* indices, INT count, DWORD stride)
{
    const DWORD size = count * stride;
    if (!size)
        return;
    SetBufferRHI(member, RHICreateIndexBuffer(stride, size));
    auto* buffer = static_cast<FRHIBuffer*>(member);
    std::memcpy(RHILockIndexBuffer(buffer, 0, size), indices, size);
    RHIUnlockBuffer(buffer);
}
void FRawIndexBuffer::InitRHI() { CreateIndexBuffer(IndexBufferRHI, Indices.GetData(), Indices.Num(), sizeof(WORD)); }
// 825921e0. the console copies them, here the device reads them where they are: they do not change any more
void FRawIndexBuffer32::InitRHI()
{
#if defined(__vita__)
    if (!NarrowIndices.Num() && Indices.Num() && Parts.Num() && !Parts(0).FirstIndex) {
        UBOOL bFits = 1;
        NarrowIndices.AddZeroed(Indices.Num());
        for (INT p = 0; p < Parts.Num() && bFits; p++) {
            const INT end = p + 1 < Parts.Num() ? Parts(p + 1).FirstIndex : Indices.Num();
            for (INT i = Parts(p).FirstIndex; i < end && bFits; i++) {
                const DWORD index = static_cast<DWORD>(Indices(i) - Parts(p).BaseVertex);
                bFits = index <= 0xffff;
                NarrowIndices(i) = static_cast<WORD>(index);
            }
        }
        if (bFits)
            Indices.Empty();
        else
            NarrowIndices.Empty();
    }
    if (NarrowIndices.Num()) {
        SetBufferRHI(IndexBufferRHI, RHICreateIndexBuffer(sizeof(WORD), NarrowIndices.Num() * sizeof(WORD), NarrowIndices.GetData()));
        return;
    }
#endif
    if (Indices.Num())
        SetBufferRHI(IndexBufferRHI, RHICreateIndexBuffer(sizeof(INT), Indices.Num() * sizeof(INT), Indices.GetData()));
}
#if defined(__vita__)
INT FRawIndexBuffer32::GetBaseVertex(INT firstIndex) const
{
    if (!NarrowIndices.Num())
        return 0;
    // the last part that starts at or before it
    INT low = 0, high = Parts.Num() - 1;
    while (low < high) {
        const INT middle = (low + high + 1) / 2;
        if (Parts(middle).FirstIndex <= firstIndex)
            low = middle;
        else
            high = middle - 1;
    }
    return Parts(low).BaseVertex;
}
#endif

// 825e1688
static UBOOL ShouldCacheTerrain(DWORD, const FMaterial* material, const FShaderType*)
{
    return material->IsTerrainMaterial() || material->IsSpecialEngineMaterial();
}
// 825e0cb8
void FTerrainVertexFactory::InitRHI()
{
    FVertexElementList elements;
    elements.Add(AccessStreamComponent(Data.Position, VEU_Position));
    elements.Add(AccessStreamComponent(Data.Displacement, VEU_BlendWeight));
    elements.Add(AccessStreamComponent(Data.Gradient, VEU_Tangent));
    InitDeclarations(elements, 0, 0);
}
// 825e15a8
static UBOOL ShouldCacheTerrainDecal(DWORD, const FMaterial* material, const FShaderType*)
{
    return material->IsDecalMaterial() || material->IsSpecialEngineMaterial();
}
FVertexFactoryShaderParameters* ConstructTerrainParameters(); // 825e12e8
FVertexFactoryShaderParameters* ConstructTerrainDecalParameters(); // 825e1610
// 82ac10f0, 82ac1128
FVertexFactoryType FTerrainVertexFactory::StaticType(TEXT("FTerrainVertexFactory"), TEXT("TerrainVertexFactory"), 1, 1,
                                                     ConstructTerrainParameters, ShouldCacheTerrain, 0x172);
FVertexFactoryType FTerrainDecalVertexFactory::StaticType(TEXT("FTerrainDecalVertexFactory"), TEXT("TerrainDecalVertexFactory"), 1, 1,
                                                          ConstructTerrainDecalParameters, ShouldCacheTerrainDecal, 0x172);
