// the shadows over the scene: a projected shadow darkens what lies in its box, a shadow volume what the stencil has marked.
#include "UnScenePrivate.h"
#include "EngineXdk.h"
#include "UnShaderShadow.h"
#include "UnWorld.h"
#include "UnOutputDevices.h"
#include <algorithm>
#include <cstdlib>

template <class T>
static T* FindShader()
{
    return static_cast<T*>(GetGlobalShaderMap(SP_XBOXD3D)->FindRef(&T::StaticType).Reference);
}

// 82491600
FRHIVertexDeclaration* GetPositionVertexDeclaration()
{
    static FVertexDeclarationRHIRef declaration; // 82bc2954
    if (!declaration) {
        const FVertexElement elements[] = {{0, 0, VET_Float3, VEU_Position, 0}};
        declaration = RHICreateVertexDeclaration(elements, 1);
    }
    return declaration;
}
// 825b9bc0
void SetGlobalBoundShaderState(FCommandContextRHI* context, FBoundShaderStateRHIRef& state, FRHIVertexDeclaration* declaration, FRHIVertexShader* vertexShader,
                               FRHIPixelShader* pixelShader)
{
    if (!state) {
        const DWORD strides[MaxVertexElementCount] = {sizeof(FVector)};
        state = RHICreateBoundShaderState(declaration, strides, vertexShader, pixelShader);
    }
    RHISetBoundShaderState(context, state);
}

FRHIVertexDeclaration* GetFilterVertexDeclaration()
{
    static FVertexDeclarationRHIRef declaration; // 82bc26bc
    if (!declaration) {
        // 825b47c0
        const FVertexElement elements[] = {{0, 0x00, VET_Float4, VEU_Position, 0}, {0, 0x10, VET_Float2, VEU_TextureCoordinate, 0}};
        declaration = RHICreateVertexDeclaration(elements, 2);
    }
    return declaration;
}

// 825b6168
void DrawDenormalizedQuad(FCommandContextRHI* context, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV, DWORD targetSizeX,
                          DWORD targetSizeY, DWORD textureSizeX, DWORD textureSizeY)
{
    struct FQuadVertex {
        FLOAT Position[4];
        FLOAT TextureCoordinate[2];
        FLOAT Padding[2];
    } vertices[4];
    for (INT i = 0; i < 4; i++) {
        const FLOAT px = i & 1 ? x + sizeX : x, py = i & 2 ? y + sizeY : y;
        FQuadVertex& vertex = vertices[i];
        // the middle of a pixel of the console is at its corner
        vertex.Position[0] = (px - 0.5f) * 2.f / static_cast<FLOAT>(targetSizeX) - 1.f;
        vertex.Position[1] = 1.f - (py - 0.5f) * 2.f / static_cast<FLOAT>(targetSizeY);
        vertex.Position[2] = 0.f;
        vertex.Position[3] = 1.f;
        vertex.TextureCoordinate[0] = 1.f / static_cast<FLOAT>(textureSizeX) * (i & 1 ? u + sizeU : u);
        vertex.TextureCoordinate[1] = 1.f / static_cast<FLOAT>(textureSizeY) * (i & 2 ? v + sizeV : v);
        vertex.Padding[0] = vertex.Padding[1] = 0.f;
    }
    static const WORD indices[6] = {0, 1, 3, 0, 3, 2}; // 82bc6520
    RHIDrawIndexedPrimitiveUP(context, PT_TriangleList, 0, 4, 2, indices, sizeof(WORD), vertices, sizeof(FQuadVertex));
}

// 825c1448: the pixel shader with the soft edge, its values are set
static FRHIPixelShader* SetBranchingShadowPixelShader(FCommandContextRHI* context, const FSceneView& view, const FProjectedShadowInfo& shadow, BYTE technique)
{
    auto* const shader = static_cast<FBranchingShadowProjectionPixelShader*>(ChooseBranchingShadowShader(
        technique, FindShader<TBranchingShadowProjectionPixelShader<FLowShadowQuality>>(), FindShader<TBranchingShadowProjectionPixelShader<FMediumShadowQuality>>(),
        FindShader<TBranchingShadowProjectionPixelShader<FHighShadowQuality>>()));
    shader->SetParameters(context, view, shadow);
    return shader->GetPixelShader();
}

// port (vita): a shadow put over the scene in one draw. the disc marks the pixels of its box in the stencil first (both sides of the
// box, for no colour) and then reads the depth picture up to 17 times a pixel at an edge. here the box's far side is drawn where the
// scene stands before it, the shader itself finds what is in the box, and four neighbours blended by the place between them are
// the edge. the registers are those of the disc's shader for the same light, with the box in the place of its sample offsets.
// the picture holds the rasterizer's own depth (GetShadowDepthPixelShader), so the place is brought to that before the two are compared.
// each texel is scaled by a register (the box's depth, above 0) and compared by itself: of four in a vector the compiler makes half floats.
// EDAY_SHADOWS_AS_DISC=1: the disc's
#define SHADOW_HEAD(Count, First)                                                         \
    "#define c pixelConstants\n"                                                          \
    "uniform float4 c[" #Count "];\n"                                                     \
    "uniform float4 tv0;\n"                                                               \
    "uniform sampler2D t0 : TEXUNIT0;\n"                                                  \
    "uniform sampler2D t1 : TEXUNIT1;\n"                                                  \
    "void main(\n"                                                                        \
    "    float4 v0 : TEXCOORD0,\n"                                                        \
    "    float4 out outColor : COLOR)\n"                                                  \
    "{\n"                                                                                 \
    "    float2 screen = v0.xy / v0.w;\n"                                                 \
    "    float depth = 1.0 / (tex2D(t0, min((screen * c[0].xy + c[0].wz) * tv0.xy, tv0.zw)).x * c[1].z - c[1].w);\n" \
    "    float3 at = float3(screen * depth, depth);\n"                                    \
    "    float4 place = at.x * c[" #First "] + at.y * c[" #First " + 1] + at.z * c[" #First " + 2] + c[" #First " + 3];\n" \
    "    float4 box = c[" #First " + 4];\n"                                               \
    "    float4 ray = c[" #First " + 5];\n"                                               \
    "    float2 uv = place.xy / place.w;\n"                                               \
    "    float2 off = abs(uv - box.xy);\n"                                                \
    "    float inside = (max(off.x, off.y) < box.z && place.z < box.w && place.w > 0.0) ? 1.0 : 0.0;\n" \
    "    float2 texel = uv * 864.0 - 0.5;\n"                                              \
    "    float2 first = floor(texel);\n"                                                  \
    "    float2 part = texel - first;\n"                                                  \
    "    float2 a = (first + 0.5) / 864.0, b = a + 1.0 / 864.0;\n"                        \
    "    float along = min(place.z, 0.999) - ray.x;\n"                                    \
    "    float deep = along * ray.y / (ray.z + along * ray.w);\n"                         \
    "    float d0 = tex2D(t1, a).x * box.w - deep * box.w;\n"                             \
    "    float d1 = tex2D(t1, float2(b.x, a.y)).x * box.w - deep * box.w;\n"              \
    "    float d2 = tex2D(t1, float2(a.x, b.y)).x * box.w - deep * box.w;\n"              \
    "    float d3 = tex2D(t1, b).x * box.w - deep * box.w;\n"                             \
    "    float4 clear = float4(d0 < 0.0 ? 0.0 : 1.0, d1 < 0.0 ? 0.0 : 1.0, d2 < 0.0 ? 0.0 : 1.0, d3 < 0.0 ? 0.0 : 1.0);\n" \
    "    float2 rows = lerp(clear.xz, clear.yw, part.x);\n"                               \
    "    float lit = lerp(1.0, lerp(rows.x, rows.y, part.y), inside);\n"                  \
    "    lit = lit * lit * lit;\n"
#define SHADOW_FADE                                                                       \
    "    float3 to = (c[3].xyz - (at.x * c[4].xyz + at.y * c[5].xyz + at.z * c[6].xyz + c[7].xyz)) * c[3].w;\n" \
    "    float square = dot(to, to);\n"                                                   \
    "    float fade = pow(max(saturate(1.0 - square), 1.0e-30), c[8].x);\n"
#define SHADOW_TAIL                                                                       \
    "    float4 dark = (c[2] - 1.0) * fade + 1.0;\n"                                      \
    "    outColor = lerp(dark, float4(1.0, 1.0, 1.0, 1.0), lit);\n"                       \
    "}\n"
// (a light's kind, as the light says it: UnSceneVisibility.cpp)
enum { LIGHTTYPE_Point = 2, LIGHTTYPE_Spot = 3 };
enum EOwnShadow { SHADOW_Light, SHADOW_Sun, SHADOW_Point, SHADOW_Spot, SHADOW_Count };
static const char* const GOwnShadowTexts[SHADOW_Count] = {
    SHADOW_HEAD(8, 2) "    outColor = lit.xxxx;\n}\n",
    SHADOW_HEAD(9, 3) "    float fade = 1.0;\n" SHADOW_TAIL,
    SHADOW_HEAD(15, 9) SHADOW_FADE SHADOW_TAIL,
    SHADOW_HEAD(17, 11) SHADOW_FADE
        "    float cone = saturate((dot(to, -c[9].xyz) / sqrt(max(square, 1.0e-30)) - c[10].x) * c[10].y);\n"
        "    fade *= cone * cone;\n" SHADOW_TAIL,
};
#undef SHADOW_HEAD
#undef SHADOW_FADE
#undef SHADOW_TAIL
static constexpr INT GOwnShadowRegisters[SHADOW_Count] = {8, 9, 15, 17};

static EOwnShadow GetOwnShadowKind(const FLightSceneInfo* light)
{
    if (light->LightShadowMode != LightShadow_Modulate)
        return SHADOW_Light;
    return light->LightType == LIGHTTYPE_Point ? SHADOW_Point : light->LightType == LIGHTTYPE_Spot ? SHADOW_Spot : SHADOW_Sun;
}
// null when the shadow is put over the scene by the disc's shader
static FRHIPixelShader* GetOwnShadowShader(const FProjectedShadowInfo& shadow)
{
    static const bool asDisc = std::getenv("EDAY_SHADOWS_AS_DISC") != nullptr;
    if (asDisc || shadow.bPreShadow)
        return nullptr;
    // (all kinds are asked for at the first shadow: one that the package lacks is then listed whatever lights the level has)
    static const bool asked = [] {
        for (INT kind = 0; kind < SHADOW_Count; kind++)
            Xdk::GetOwnPixelShader(GOwnShadowTexts[kind], GOwnShadowRegisters[kind], 3, 1);
        return true;
    }();
    (void)asked;
    const EOwnShadow kind = GetOwnShadowKind(shadow.LightSceneInfo);
    return Xdk::GetOwnPixelShader(GOwnShadowTexts[kind], GOwnShadowRegisters[kind], 3, 1);
}
// what casts an own shadow is drawn with no depth of a pixel shader's: the disc's writes an even depth with the bias in it, and the
// gpu has to shade every pixel before it knows which is in front. null: the disc's. a masked material casts as a solid one
FRHIPixelShader* GetShadowDepthPixelShader(const FProjectedShadowInfo& shadow)
{
    static const char* const text =
        "void main(\n"
        "    float4 v0 : TEXCOORD0,\n"
        "    float4 v7 : TEXCOORD7,\n"
        "    float4 out outColor : COLOR)\n"
        "{\n"
        "    outColor = float4(0.0, 0.0, 0.0, 1.0);\n"
        "}\n";
    // (the slots the disc's reads: the vertex shaders stay the ones there are)
    constexpr DWORD slots = 1u << 0 | 1u << 7;
    return GetOwnShadowShader(shadow) ? Xdk::GetOwnPixelShader(text, 0, 0, slots) : nullptr;
}
// from the even depth in the picture's box (0 to 1) to the rasterizer's: the bias, then how w goes with it. w is the distance from a
// point light and 1 for the sun, so it is a line over the depth
static void GetShadowDepthRay(const FProjectedShadowInfo& shadow, FLOAT (&out)[4])
{
    const FMatrix& m = shadow.SubjectAndReceiverMatrix;
    const FLOAT square = m.XPlane.Z * m.XPlane.Z + m.YPlane.Z * m.YPlane.Z + m.ZPlane.Z * m.ZPlane.Z;
    const FLOAT slope = square > 0.f ? (m.XPlane.W * m.XPlane.Z + m.YPlane.W * m.YPlane.Z + m.ZPlane.W * m.ZPlane.Z) / square : 0.f;
    out[0] = GEngine->DepthBias + (ShouldUseBranchingShadows(shadow.LightSceneInfo->ShadowTechnique) ? 0.005f : 0.f);
    out[1] = shadow.MaxSubjectDepth;
    out[2] = m.WPlane.W - slope * m.WPlane.Z;
    out[3] = slope * shadow.MaxSubjectDepth;
}

// what of the box the shader tests: the middle and half the size of its place in the depth picture, and how deep it goes
static void GetShadowBounds(const FProjectedShadowInfo& shadow, const FVector (&corners)[8], FLOAT (&out)[4])
{
    constexpr FLOAT texel = 1.f / FProjectedShadowInfo::DepthTextureSize;
    out[2] = static_cast<FLOAT>(shadow.Resolution) * 0.5f * texel;
    out[0] = (static_cast<FLOAT>(shadow.X + FProjectedShadowInfo::Border) + 0.5f) * texel + out[2];
    out[1] = (static_cast<FLOAT>(shadow.Y + FProjectedShadowInfo::Border) + 0.5f) * texel + out[2];
    out[3] = 0.f;
    for (const FVector& corner : corners)
        out[3] = std::max(out[3], TransformPoint(shadow.SubjectAndReceiverMatrix, corner).Z / shadow.MaxSubjectDepth);
}
// whether a face of the box turns its back to the outside, as the triangles of a mesh are wound
static bool IsBoxInsideOut(const FVector (&corners)[8])
{
    const FVector a = corners[2] - corners[0], b = corners[3] - corners[0], out = corners[0] - corners[4];
    return (a.Y * b.Z - a.Z * b.Y) * out.X + (a.Z * b.X - a.X * b.Z) * out.Y + (a.X * b.Y - a.Y * b.X) * out.Z > 0.f;
}

static const WORD GShadowBoxIndices[36] = {0, 2, 3, 0, 3, 1, 4, 5, 7, 4, 7, 6, 0, 1, 5, 0, 5, 4, 2, 6, 7, 2, 7, 3, 0, 4, 6, 0, 6, 2, 1, 3, 7, 1, 7, 5}; // 82083ed0
static void DrawShadowBox(FCommandContextRHI* context, const FVector (&corners)[8])
{
    RHIDrawIndexedPrimitiveUP(context, PT_TriangleList, 0, 8, 12, GShadowBoxIndices, sizeof(WORD), corners, sizeof(FVector));
}

using FShadowModulateBlendState = TStaticBlendState<BO_Add, BF_DestColor, BF_Zero, BO_Add, BF_One, BF_Zero>; // 825bebf8

// 825bbfd8
void FProjectedShadowInfo::RenderProjection(FCommandContextRHI* context, const FViewInfo& view) const
{
    FPrimitiveSceneProxy* const subject = SubjectSceneInfo->Proxy;
    if (!subject->GetViewRelevance(&view).IsRelevant())
        return;
    const BYTE depthPriorityGroup = static_cast<BYTE>(subject->GetDepthPriorityGroup(&view));
    const UBOOL bModulate = LightSceneInfo->LightShadowMode == LightShadow_Modulate;

    FVector corners[8];
    const FMatrix& m = InvReceiverMatrix;
    for (INT i = 0; i < 8; i++) {
        const FLOAT x = i & 4 ? -1.f : 1.f, y = i & 2 ? -1.f : 1.f, z = i & 1 ? 0.f : 1.f;
        const FLOAT inverseW = 1.f / (x * m.XPlane.W + y * m.YPlane.W + z * m.ZPlane.W + m.WPlane.W);
        const FVector corner = TransformPoint(m, {x, y, z});
        corners[i] = {corner.X * inverseW, corner.Y * inverseW, corner.Z * inverseW};
    }

    auto* const vertexShader = FindShader<FShadowProjectionVertexShader>(); // 82c0e028
    const EOwnShadow kind = GetOwnShadowKind(LightSceneInfo);
    if (FRHIPixelShader* const own = GetShadowDepthPixelShader(*this) ? GetOwnShadowShader(*this) : nullptr) {
        // the foreground takes it wherever the box is
        if (depthPriorityGroup == SDPG_Foreground && bModulate)
            RHISetDepthState(context, TStaticDepthState<0, CF_Always>::GetRHI());
        else
            RHISetDepthState(context, TStaticDepthState<0, CF_GreaterEqual>::GetRHI());
        RHISetColorWriteEnable(context, 1);
        if (IsBoxInsideOut(corners))
            RHISetRasterizerState(context, TStaticRasterizerState<FM_Solid, CM_CW>::GetRHI());
        else
            RHISetRasterizerState(context, TStaticRasterizerState<FM_Solid, CM_CCW>::GetRHI());
        RHISetStencilState(context, TStaticStencilState<>::GetRHI());
        RHISetBlendState(context, FShadowModulateBlendState::GetRHI());
        // (the disc's shader puts the light, the matrices and the textures where this one reads them)
        FShadowProjectionVertexShader* const boxShader = bModulate ? FindShader<FModShadowProjectionVertexShader>() : vertexShader;
        boxShader->SetParameters(context, view);
        if (!bModulate)
            FindShader<FShadowProjectionPixelShader>()->SetParameters(context, view, *this);
        else
            LightSceneInfo->GetModShadowProjectionPixelShader()->SetParameters(context, view, *this);
        FLOAT bounds[4], ray[4];
        GetShadowBounds(*this, corners, bounds);
        GetShadowDepthRay(*this, ray);
        static INT told;
        if (GLog && told++ % 900 == 0 && told < 40000)
            GLog->Logf(TEXT("real shadow: at %d %d in the picture, size %d, bias %g, deepest %g, w from %g to %g, box ends at %g"), static_cast<INT>(X), static_cast<INT>(Y),
                       static_cast<INT>(Resolution), DOUBLE(ray[0]), DOUBLE(ray[1]), DOUBLE(ray[2]), DOUBLE(ray[2] + ray[3]), DOUBLE(bounds[3]));
        const INT last = GOwnShadowRegisters[kind] - 1;
        FCommandContextRHI::WriteRegisters(context->PixelShaderConstants, context->ChangedPixelConstants, last - 1, bounds, 1);
        FCommandContextRHI::WriteRegisters(context->PixelShaderConstants, context->ChangedPixelConstants, last, ray, 1);
        context->DirtyPixelConstants |= 0x8000000000000000ull >> ((last - 1) >> 2) | 0x8000000000000000ull >> (last >> 2);
        static FBoundShaderStateRHIRef states[SHADOW_Count];
        SetGlobalBoundShaderState(context, states[kind], GetPositionVertexDeclaration(), boxShader->GetVertexShader(), own);
        DrawShadowBox(context, corners);
        return;
    }
    if (depthPriorityGroup == SDPG_Foreground && bModulate) {
        // the foreground takes it wherever the box is
        RHISetDepthState(context, TStaticDepthState<0, CF_Always>::GetRHI());
        RHISetColorWriteEnable(context, 1);
        RHISetRasterizerState(context, TStaticRasterizerState<FM_Solid, CM_CW>::GetRHI());
    } else {
        // first the pixels are marked in the stencil that can be in the shadow
        RHISetDepthState(context, TStaticDepthState<0, CF_LessEqual>::GetRHI());
        RHISetColorWriteEnable(context, 0);
        RHIBeginHiStencilRecord(context);
        if (!bPreShadow) {
            // those between the front and the back of the box
            RHISetRasterizerState(context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
            RHISetStencilState(context, TStaticStencilState<1, CF_Always, SO_Keep, SO_Increment, SO_Keep, 1, CF_Always, SO_Keep, SO_Decrement>::GetRHI()); // 825bea68
            static FBoundShaderStateRHIRef maskState; // 82c0e130
            if (!maskState) {
                const DWORD strides[MaxVertexElementCount] = {sizeof(FVector)};
                maskState = RHICreateBoundShaderState(GetPositionVertexDeclaration(), strides, vertexShader->GetVertexShader(), nullptr);
            }
            vertexShader->SetParameters(context, view);
            RHISetBoundShaderState(context, maskState);
            DrawShadowBox(context, corners);
        } else {
            // those of the primitives that take it
            RHISetStencilState(context, TStaticStencilState<1, CF_Always, SO_Keep, SO_Keep, SO_Replace, 0, CF_Always, SO_Keep, SO_Keep, SO_Keep, 0xff, 0xff, 1>::GetRHI()); // 825be9a0
            TDynamicPrimitiveDrawer<FDepthDrawingPolicyFactory> drawer(context, view, depthPriorityGroup, {}, 1); // 82555c90
            for (INT i = 0; i < ReceiverPrimitives.Num(); i++) {
                const FPrimitiveSceneInfo* const receiver = ReceiverPrimitives(i);
                drawer.SetPrimitive(receiver);
                receiver->Proxy->DrawDynamicElements(&drawer, &view, depthPriorityGroup);
            }
        }
        RHISetDepthState(context, TStaticDepthState<0, CF_Always>::GetRHI());
        RHISetColorWriteEnable(context, 1);
        RHISetRasterizerState(context, TStaticRasterizerState<FM_Solid, CM_CW>::GetRHI());
        // the marks are taken away again with the draw
        RHISetStencilState(context, TStaticStencilState<1, CF_NotEqual, SO_Keep, SO_Keep, SO_Replace, 0, CF_Always, SO_Keep, SO_Keep, SO_Keep, 0xff, 0xff, 0>::GetRHI()); // 825beb30
        RHIBeginHiStencilPlayback(context);
    }

    RHISetBlendState(context, FShadowModulateBlendState::GetRHI());
    const BYTE technique = LightSceneInfo->ShadowTechnique;
    if (bModulate) {
        auto* const modVertexShader = FindShader<FModShadowProjectionVertexShader>(); // 82518928
        if (ShouldUseBranchingShadows(technique)) {
            FBranchingShadowProjectionPixelShader* const pixelShader = LightSceneInfo->GetBranchingModShadowProjectionPixelShader();
            modVertexShader->SetParameters(context, view);
            pixelShader->SetParameters(context, view, *this);
            SetGlobalBoundShaderState(context, LightSceneInfo->GetBranchingModShadowProjectionBoundShaderState(), GetPositionVertexDeclaration(),
                                      modVertexShader->GetVertexShader(), pixelShader->GetPixelShader());
        } else {
            FShadowProjectionPixelShader* const pixelShader = LightSceneInfo->GetModShadowProjectionPixelShader();
            modVertexShader->SetParameters(context, view);
            pixelShader->SetParameters(context, view, *this);
            RHISetBoundShaderState(context, LightSceneInfo->GetModShadowProjectionBoundShaderState());
        }
    } else {
        vertexShader->SetParameters(context, view);
        if (ShouldUseBranchingShadows(technique)) {
            static FBoundShaderStateRHIRef states[3]; // 82c0e140, 82c0e148, 82c0e150
            FRHIPixelShader* const pixelShader = SetBranchingShadowPixelShader(context, view, *this, technique);
            SetGlobalBoundShaderState(context, states[GetBranchingShadowQuality(technique)], GetPositionVertexDeclaration(), vertexShader->GetVertexShader(), pixelShader);
        } else {
            static FBoundShaderStateRHIRef state; // 82c0e138
            auto* const pixelShader = FindShader<FShadowProjectionPixelShader>(); // 82c0e080
            pixelShader->SetParameters(context, view, *this);
            SetGlobalBoundShaderState(context, state, GetPositionVertexDeclaration(), vertexShader->GetVertexShader(), pixelShader->GetPixelShader());
        }
    }
    DrawShadowBox(context, corners);
    RHIEndHiStencil(context);
    RHISetStencilState(context, TStaticStencilState<>::GetRHI());
}

// 825c0a68
UBOOL FSceneRenderer::ModulateShadowVolumes(const FLightSceneInfo* light)
{
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        SetViewport(view);
        light->SetScissorRect(Context, view);
        RHISetStencilState(Context, TStaticStencilState<1, CF_NotEqual>::GetRHI());
        RHISetRasterizerState(Context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
        RHISetBlendState(Context, FShadowModulateBlendState::GetRHI());
        RHISetDepthState(Context, TStaticDepthState<0, CF_Always>::GetRHI());

        auto* const vertexShader = FindShader<FModShadowVolumeVertexShader>(); // 82c0e1b8
        SetVertexShaderValue(Context, vertexShader, vertexShader->ViewProjectionMatrix, &MatrixIdentity.XPlane.X, 4);
        light->GetModShadowVolumePixelShader()->SetParameters(Context, view, light);
        RHISetBoundShaderState(Context, light->GetModShadowVolumeBoundShaderState());
        const DWORD sizeX = static_cast<DWORD>(view.SizeX), sizeY = static_cast<DWORD>(view.SizeY);
        DrawDenormalizedQuad(Context, 0.f, 0.f, view.SizeX, view.SizeY, static_cast<FLOAT>(view.RenderTargetX), static_cast<FLOAT>(view.RenderTargetY), view.SizeX,
                             view.SizeY, sizeX, sizeY, GSceneRenderTargets.BufferSizeX, GSceneRenderTargets.BufferSizeY);

        RHISetScissorRect(Context, 0, 0, 0, 0, 0);
        RHISetStencilState(Context, TStaticStencilState<>::GetRHI());
    }
    return 1;
}
