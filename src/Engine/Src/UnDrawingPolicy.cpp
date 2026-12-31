#include "UnDrawingPolicy.h"

#include "UnParticleRender.h"

#if defined(__APPLE__)
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#endif

#if defined(__vita__)
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
constexpr DWORD Untouched = FCommandContextRHI::UntouchedRegister;
constexpr INT MostRegisters = 256;
constexpr size_t MostKeptBytes = 768 * 1024;
constexpr INT NumRecorders = 3; // FCommandContextRHI::Recorder
std::atomic<size_t> GKeptBytes{0};
// (by whom, so that no two threads write one number at every draw)
struct alignas(64) FKeptCounts {
    std::atomic<DWORD> Set{0}, Made{0};
} GKept[NumRecorders];
FCommandContextRHI& GetBlankContext(INT recorder)
{
    static FCommandContextRHI* blank[NumRecorders];
    if (!blank[recorder])
        blank[recorder] = new FCommandContextRHI;
    return *blank[recorder];
}
void ReadSky(const FPrimitiveSceneInfo* primitive, FLOAT (&sky)[8])
{
    if (!primitive) {
        std::memset(sky, 0, sizeof(sky));
        return;
    }
    std::memcpy(sky, &primitive->UpperSkyColor, 16);
    std::memcpy(sky + 4, &primitive->LowerSkyColor, 16);
}
}
FKeptMeshRegisters::~FKeptMeshRegisters()
{
    if (Registers) {
        GKeptBytes.fetch_sub(sizeof(FRegister) * static_cast<size_t>(NumVertex + NumPixel), std::memory_order_relaxed);
        delete[] Registers;
    }
}
bool FKeptMeshRegisters::IsFor(const FPrimitiveSceneInfo* primitive) const
{
    if (!Registers)
        return false;
    FLOAT sky[8];
    ReadSky(primitive, sky);
    return !std::memcmp(sky, Sky, sizeof(sky));
}
void FKeptMeshRegisters::Set(FCommandContextRHI* context) const
{
    const FRegister* at = Registers;
    for (INT i = 0; i < NumVertex; i++, at++) {
        context->TouchVertexRegisters(at->Place, 1);
        FCommandContextRHI::WriteRegisters(context->VertexShaderConstants, context->ChangedVertexConstants, at->Place, at->Value, 1);
    }
    for (INT i = 0; i < NumPixel; i++, at++)
        FCommandContextRHI::WriteRegisters(context->PixelShaderConstants, context->ChangedPixelConstants, at->Place, at->Value, 1);
    std::atomic<DWORD>& set = GKept[context->Recorder].Set;
    const DWORD now = set.load(std::memory_order_relaxed) + 1;
    set.store(now, std::memory_order_relaxed);
    if (now % 500000 == 0) {
        DWORD allSet = 0, allMade = 0;
        for (const FKeptCounts& counts : GKept) {
            allSet += counts.Set.load(std::memory_order_relaxed);
            allMade += counts.Made.load(std::memory_order_relaxed);
        }
        std::fprintf(stderr, "placed meshes: registers written as kept %u times, worked out %u times, %u KB kept\n", static_cast<unsigned>(allSet), static_cast<unsigned>(allMade),
                     static_cast<unsigned>(GKeptBytes.load(std::memory_order_relaxed) / 1024));
    }
}
FCommandContextRHI* FKeptMeshRegisters::Begin(INT recorder)
{
    static const bool off = std::getenv("EDAY_MESH_REGISTERS_NEW") != nullptr;
    if (off || (!Registers && GKeptBytes.load(std::memory_order_relaxed) >= MostKeptBytes))
        return nullptr;
    FCommandContextRHI& blank = GetBlankContext(recorder);
    blank.StillBonesAt = -1;
    for (FLOAT (*registers)[4] : {blank.VertexShaderConstants, blank.PixelShaderConstants})
        for (INT i = 0; i < MostRegisters * 4; i++)
            std::memcpy(&registers[i / 4][i % 4], &Untouched, sizeof(Untouched));
    return &blank;
}
void FKeptMeshRegisters::End(const FPrimitiveSceneInfo* primitive, INT recorder)
{
    *this = FKeptMeshRegisters();
    const FCommandContextRHI& blank = GetBlankContext(recorder);
    const auto isSet = [](const FLOAT* value) {
        DWORD words[4];
        std::memcpy(words, value, sizeof(words));
        return words[0] != Untouched || words[1] != Untouched || words[2] != Untouched || words[3] != Untouched;
    };
    static FRegister places[NumRecorders][MostRegisters * 2];
    FRegister* const found = places[recorder];
    INT count = 0;
    for (const bool pixel : {false, true})
        for (INT i = 0; i < MostRegisters; i++)
            if (const FLOAT* const value = pixel ? blank.PixelShaderConstants[i] : blank.VertexShaderConstants[i]; isSet(value)) {
                std::memcpy(found[count].Value, value, sizeof(found[count].Value));
                found[count++].Place = i;
                (pixel ? NumPixel : NumVertex)++;
            }
    Registers = new FRegister[static_cast<size_t>(count)];
    std::copy_n(found, count, Registers);
    ReadSky(primitive, Sky);
    GKeptBytes.fetch_add(sizeof(FRegister) * static_cast<size_t>(count), std::memory_order_relaxed);
    GKept[recorder].Made.fetch_add(1, std::memory_order_relaxed);
}
#endif

// 825c3c58
void FStaticMesh::LinkDrawList(FDrawListElementLink* link) { DrawListLinks.AddItem(link); }
// 825c3d10
void FStaticMesh::UnlinkDrawList(FDrawListElementLink* link)
{
    const TRefCountPtr<FDrawListElementLink> keep(link);
    for (INT i = 0; i < DrawListLinks.Num(); i++)
        if (DrawListLinks(i) == link)
            DrawListLinks.Remove(i--);
}

// 825c3e90
FMeshDrawingPolicy::FMeshDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance)
    : VertexFactory(factory), MaterialInstance(materialInstance), bIsTwoSided(materialInstance->GetMaterial()->IsTwoSided())
{
}
// 825c3ef8, the state is set by 8257bd98
void FMeshDrawingPolicy::SetMeshRenderState(FCommandContextRHI* context, const FMeshElement& mesh, UBOOL bBackFace) const
{
    FRasterizerStateInitializerRHI initializer;
    initializer.FillMode = mesh.bWireframe ? FM_Wireframe : FM_Solid;
    initializer.CullMode = (mesh.ReverseCulling != 0) != (bBackFace != 0) ? CM_CCW : CM_CW;
    initializer.DepthBias = mesh.DepthBias;
    initializer.SlopeScaleDepthBias = mesh.SlopeScaleDepthBias;
    RHISetRasterizerStateImmediate(context, initializer);
}
#if defined(__APPLE__)
namespace port::gfx {
extern const char* DrawnMaterial; // for the draw log, in MetalGfx.mm
}
namespace {
// dev aid: EDAY_HIDE_EACH=n,s leaves the meshes of one material out for s seconds, then those of the next, from n seconds after
// the start on, with a line for each. two pictures then name the material of any place in them
UBOOL HideForTest(const FMaterialInstance* instance)
{
    static const char* const setting = std::getenv("EDAY_HIDE_EACH");
    if (!setting)
        return 0;
    static FLOAT first = 60.f, each = 1.f;
    static const INT read = std::sscanf(setting, "%f,%f", &first, &each);
    static const auto start = std::chrono::steady_clock::now();
    static std::vector<std::string> names;
    static INT shown = -1;
    static std::string drawn;
    drawn.clear();
    const FString name = instance->GetMaterial()->GetFriendlyName();
    for (const TCHAR* at = *name; *at; at++)
        drawn += static_cast<char>(*at);
    port::gfx::DrawnMaterial = drawn.c_str();
    INT place = static_cast<INT>(std::find(names.begin(), names.end(), drawn) - names.begin());
    const FLOAT since = std::chrono::duration<FLOAT>(std::chrono::steady_clock::now() - start).count() - first;
    if (read < 1 || since < 0.f)
        return 0;
    if (place == static_cast<INT>(names.size()))
        names.push_back(drawn);
    const INT now = static_cast<INT>(since / each);
    if (now != shown && now < static_cast<INT>(names.size()))
        std::fprintf(stderr, "hidden material %d of %d: %s\n", now, static_cast<INT>(names.size()), names[now].c_str());
    shown = now;
    return place == now;
}
}
#endif
// 825c3f88
void FMeshDrawingPolicy::DrawMesh(FCommandContextRHI* context, const FMeshElement& mesh) const
{
#if defined(__APPLE__)
    if (HideForTest(MaterialInstance))
        return;
#endif
    const EPrimitiveType type = static_cast<EPrimitiveType>(mesh.Type);
    if (!mesh.UseDynamicData) {
        if (mesh.IndexBuffer)
            RHIDrawIndexedPrimitive(context, mesh.IndexBuffer, type, mesh.FirstIndex, mesh.NumPrimitives);
        else
            RHIDrawPrimitive(context, type, mesh.FirstIndex, mesh.NumPrimitives);
        return;
    }
    const auto* order = static_cast<const TArray<FParticleOrder>*>(mesh.DynamicIndexData);
    switch (mesh.ParticleType) {
    case PARTICLE_None:
        if (mesh.DynamicIndexData)
            RHIDrawIndexedPrimitiveUP(context, type, mesh.MinVertexIndex, mesh.MaxVertexIndex - mesh.MinVertexIndex + 1, mesh.NumPrimitives, mesh.DynamicIndexData,
                                      mesh.DynamicIndexStride, mesh.DynamicVertexData, mesh.DynamicVertexStride);
        else
            RHIDrawPrimitiveUP(context, type, mesh.NumPrimitives, mesh.DynamicVertexData, mesh.DynamicVertexStride);
        break;
    case PARTICLE_Sprite: RHIDrawSprites(context, *static_cast<const FDynamicSpriteEmitterData*>(mesh.DynamicVertexData), order); break;
    case PARTICLE_SubUV: RHIDrawSprites(context, *static_cast<const FDynamicSubUVEmitterData*>(mesh.DynamicVertexData), order); break;
    }
}
const FShaderMap& FMeshDrawingPolicy::GetShaders() const
{
    return MaterialInstance->GetMaterial()->ShaderMap->GetMeshShaderMap(VertexFactory->GetType())->Shaders;
}
FBoundShaderStateRHIRef FMeshDrawingPolicy::CreateState(FShader* vertexShader, FShader* pixelShader, DWORD dynamicStride) const
{
    DWORD strides[MaxVertexElementCount];
    VertexFactory->GetStreamStrides(strides);
    if (dynamicStride)
        strides[0] = dynamicStride;
    FRHIPixelShader* pixel = pixelShader->GetPixelShader();
    return RHICreateBoundShaderState(VertexFactory->Declaration, strides, vertexShader->GetVertexShader(), pixel);
}
void FMeshDrawingPolicy::SetMeshShaders(FCommandContextRHI* context, FMeshVertexShader* vertexShader, FMeshPixelShader* pixelShader, const FMeshElement& mesh,
                                        UBOOL bBackFace) const
{
    if (const FVertexFactoryShaderParameters* parameters = vertexShader->VertexFactoryParameters.Parameters)
        parameters->SetLocalToWorld(context, vertexShader, mesh.LocalToWorld, mesh.WorldToLocal);
    pixelShader->MaterialParameters.SetLocalToWorld(context, pixelShader, mesh.MaterialInstance, mesh.LocalToWorld, bBackFace);
    SetMeshRenderState(context, mesh, bBackFace);
}

// 825191e0, 825195c8, 82519ad0 and the same for the other lights
template <class LightPolicy, class ShadowPolicy>
TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>::TMeshLightingDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance,
                                                                                  const FLightSceneInfo* light, const FLightInteraction& interaction)
    : FMeshDrawingPolicy(factory, materialInstance), Light(light)
{
    if constexpr (ShadowPolicy::bBaked)
        Shadow = ShadowPolicy::bTexture ? static_cast<const void*>(interaction.ShadowTexture) : interaction.ShadowVertexBuffer;
    const FShaderMap& shaders = GetShaders();
    VertexShader = static_cast<FVertexShaderType*>(shaders.FindRef(&FVertexShaderType::StaticType).Reference);
    PixelShader = static_cast<FPixelShaderType*>(shaders.FindRef(&FPixelShaderType::StaticType).Reference);
}
// 82519318, 82519750, 82519b88 and the same for the other lights. 825148f0 sets the shadow texture.
template <class LightPolicy, class ShadowPolicy>
void TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>::DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const
{
    if constexpr (ShadowPolicy::bTexture)
        SetTextureParameter(context, PixelShader->GetPixelShader(), PixelShader->ShadowTexture, static_cast<const UTexture2D*>(Shadow)->Resource);
    VertexShader->SetParameters(context, VertexFactory, view);
    // port: after the parameters, which skin a character's vertices for its pose and turn to the buffer they are in
    if constexpr (ShadowPolicy::bBaked && !ShadowPolicy::bTexture)
        VertexFactory->SetVertexShadow(context, static_cast<const FVertexBuffer*>(Shadow));
    else
        VertexFactory->Set(context);
    VertexShader->SetLight(context, Light);
    PixelShader->SetParameters(context, MaterialInstance, view);
    PixelShader->SetLight(context, Light);
    RHISetBoundShaderState(context, state);
}
// 82519290, 82519680 with 82514990, 82533c20
template <class LightPolicy, class ShadowPolicy>
void TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>::SetMeshRenderState(FCommandContextRHI* context, const FSceneView&, const FPrimitiveSceneInfo*, const FMeshElement& mesh,
                                                                               UBOOL bBackFace, const ElementDataType& elementData) const
{
    if constexpr (ShadowPolicy::bTexture) {
        const FLOAT scaleBias[4] = {elementData.ShadowCoordinateScale.X, elementData.ShadowCoordinateScale.Y, elementData.ShadowCoordinateBias.Y,
                                    elementData.ShadowCoordinateBias.X};
        SetVertexShaderValue(context, VertexShader, VertexShader->ShadowCoordinateScaleBias, scaleBias);
    }
    SetMeshShaders(context, VertexShader, PixelShader, mesh, bBackFace);
}
// 825d1988, 82519c50 with 82514a70: the shadow is a stream of one float after those of the vertices
template <class LightPolicy, class ShadowPolicy>
FBoundShaderStateRHIRef TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>::CreateBoundShaderState(DWORD dynamicStride) const
{
    if constexpr (ShadowPolicy::bTexture || !ShadowPolicy::bBaked) {
        return CreateState(VertexShader, PixelShader, dynamicStride);
    } else {
        DWORD strides[MaxVertexElementCount]{};
        for (INT i = 0; i < VertexFactory->NumStreams; i++)
            strides[i] = VertexFactory->Streams[i].Stride;
        strides[VertexFactory->NumStreams] = sizeof(FLOAT);
        if (dynamicStride)
            strides[0] = dynamicStride;
        FRHIPixelShader* pixel = PixelShader->GetPixelShader();
        return RHICreateBoundShaderState(VertexFactory->VertexShadowDeclaration, strides, VertexShader->GetVertexShader(), pixel);
    }
}
template <class LightPolicy, class ShadowPolicy>
INT TMeshLightingDrawingPolicy<LightPolicy, ShadowPolicy>::Compare(const TMeshLightingDrawingPolicy& a, const TMeshLightingDrawingPolicy& b)
{
    if (const INT order = ComparePolicies(a, b))
        return order;
    return CompareAddresses(a.Shadow, b.Shadow);
}

// 82518490
template <class LightPolicy>
UBOOL TLightSceneDPGInfo<LightPolicy>::DrawStaticMeshes(FCommandContextRHI* context, const FSceneView& view, const FBitArray& visibilityMap) const
{
    UBOOL drawn = NoStaticShadowingDrawList.DrawVisible(context, view, visibilityMap);
    drawn |= ShadowTextureDrawList.DrawVisible(context, view, visibilityMap);
    drawn |= ShadowVertexBufferDrawList.DrawVisible(context, view, visibilityMap);
    return drawn;
}
// 825184f8
template <class LightPolicy>
INT TLightSceneDPGInfo<LightPolicy>::AttachStaticMesh(const FLightSceneInfo* light, FStaticMesh* mesh)
{
    FLightInteraction interaction;
    if (mesh->LightCacheInterface)
        interaction = mesh->LightCacheInterface->GetInteraction(light);
    switch (interaction.Type) {
    case LIT_CachedShadowMap1D:
        ShadowVertexBufferDrawList.AddMesh(mesh, {}, {mesh->VertexFactory, mesh->MaterialInstance, light, interaction});
        break;
    case LIT_CachedShadowMap2D:
        ShadowTextureDrawList.AddMesh(mesh, {interaction.ShadowCoordinateScale, interaction.ShadowCoordinateBias},
                                      {mesh->VertexFactory, mesh->MaterialInstance, light, interaction});
        break;
    case LIT_Uncached:
        NoStaticShadowingDrawList.AddMesh(mesh, {}, {mesh->VertexFactory, mesh->MaterialInstance, light, interaction});
        break;
    }
    return interaction.Type;
}
template <class Policy>
static UBOOL DrawWithPolicy(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light, const FMeshElement& mesh, UBOOL bBackFace,
                            const FPrimitiveSceneInfo* primitive, const FLightInteraction& interaction)
{
    const Policy policy(mesh.VertexFactory, mesh.MaterialInstance, light, interaction);
    policy.DrawShared(context, view, policy.CreateBoundShaderState(GetDynamicStride(mesh)));
    policy.SetMeshRenderState(context, view, primitive, mesh, bBackFace, {interaction.ShadowCoordinateScale, interaction.ShadowCoordinateBias});
    policy.DrawMesh(context, mesh);
    return 1;
}
// 82518660
template <class LightPolicy>
UBOOL TLightSceneDPGInfo<LightPolicy>::DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light, const FMeshElement& mesh,
                                                       UBOOL bBackFace, UBOOL, const FPrimitiveSceneInfo* primitive) const
{
    FLightInteraction interaction;
    if (mesh.LightCacheInterface)
        interaction = mesh.LightCacheInterface->GetInteraction(light);
    switch (interaction.Type) {
    case LIT_CachedShadowMap1D: return DrawWithPolicy<TPolicy<FShadowVertexBufferPolicy>>(context, view, light, mesh, bBackFace, primitive, interaction);
    case LIT_CachedShadowMap2D: return DrawWithPolicy<TPolicy<FShadowTexturePolicy>>(context, view, light, mesh, bBackFace, primitive, interaction);
    case LIT_Uncached: return DrawWithPolicy<TPolicy<FNoStaticShadowingPolicy>>(context, view, light, mesh, bBackFace, primitive, interaction);
    default: return 0;
    }
}
template struct TLightSceneDPGInfo<FDirectionalLightPolicy>;
template struct TLightSceneDPGInfo<FPointLightPolicy>;
template struct TLightSceneDPGInfo<FSpotLightPolicy>;
