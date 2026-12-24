// the shadows over the scene: a projected shadow darkens what lies in its box, a shadow volume what the stencil has marked.
#include "UnScenePrivate.h"
#include "UnShaderShadow.h"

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
