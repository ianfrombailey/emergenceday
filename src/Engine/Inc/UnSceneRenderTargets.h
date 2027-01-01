// surfaces the device draws to, the states and samplers that never change, and copies between surfaces and textures.
#pragma once

#include "UnShader.h"
#include "UnTextureResource.h"
#include "UnVertexFactory.h"

// the part that is copied, all of it when a side is negative
struct FResolveParams {
    DWORD CubeFace = 0; // 0x00
    INT X1 = -1;        // 0x04
    INT Y1 = -1;        // 0x08
    INT X2 = -1;        // 0x0c
    INT Y2 = -1;        // 0x10
};

extern DOUBLE GCurrentTime; // 82bf7a70

DWORD GetDeviceSurfaceFormat(BYTE format);     // 825a89e8
UBOOL IsDeviceDepthFormat(DWORD deviceFormat); // 825a8a80
// the usage gives the surface its place in the memory of the graphics chip
FSurfaceRHIRef RHICreateTargetableSurface(DWORD sizeX, DWORD sizeY, BYTE format, const FTexture2DRHIRef& resolveTarget, DWORD flags,
                                          const TCHAR* usage); // 825a8b00
void RHICopyToResolveTarget(const FSurfaceRHIRef& surface, UBOOL keepOriginalSurface, const FResolveParams& params); // 825a90d0
// the last point is part of it
void RHIReadSurfaceData(FSurfaceRHIRef& surface, DWORD minX, DWORD minY, DWORD maxX, DWORD maxY, TArray<BYTE>& data); // 825a8da0
void RHICopyFromResolveTargetFast(const FSurfaceRHIRef& surface); // 825a94c0
void RHICopyFromResolveTarget(const FSurfaceRHIRef& surface);     // 825a9818
// whether targets share memory as on the console, where drawing the light mask destroys the scene colour
UBOOL TargetsShareMemory();
// whether the frame is drawn in as few scenes as it can be: on a tile based gpu every change of target loads and stores whole
// pictures. the shadows' depths and the lights' attenuation are then drawn ahead of the lights
UBOOL DrawsInFewScenes();
// port (vita), the one scene frame: the scene's picture is the one shown, each pixel shader drawn into it ends with the final
// pass's curve (the backend's CurveFor) and that pass is a copy. no picture is blurred: no bloom, no depth of field.
// the backend says whether the package has the shaders for it, EDAY_ONE_SCENE=0 or 1 decides
UBOOL IsOneSceneFrame();
// the final pass's six registers of this frame, kept for the pixel shaders of the next one, and put into the registers they
// read them from (the last six)
void KeepSceneCurve(const FLOAT (*values)[4]);
void SetSceneCurve(struct FCommandContextRHI* context);
const FLOAT (*GetSceneCurve())[4];
// effects that cost a scene or more and are left out on a gpu where a scene is dear: "motionblur" (with the velocity pass),
// "distortion", "lightfunction". 1 when the effect stays. EDAY_KEEP_EFFECTS=name,name or all
UBOOL KeepsEffect(const char* name);
// port (vita): the cut effects' cheap forms for the moments that had them (bent picture, blurred pause). EDAY_MOMENT_FX=0: off
UBOOL IsMomentFxOn();
// port: the player's post process settings are overridden by the game (pause, bleed out, game over, tac-com)
void NoteMomentOverride(UBOOL bActive);
UBOOL IsMomentOverride();
// port (vita): a light drawn in the first draw of what it lights, where the console draws the mesh once more for the light.
// the scene renderer says which draws belong together, the device layer joins them (GfxDraw.cpp). EDAY_LIGHT_PASSES=1: off
namespace LightInFirstDraw {
UBOOL IsOn();
// a scene's frame starts: nothing is joined yet
void BeginFrame();
// the draws that follow are a light's of a primitive: they are kept and not drawn. bMore: on top of those kept already
void BeginCapture(const void* primitive, const void* light, UBOOL bMore = 0);
void EndCapture();
// a draw list is about to draw this element (the lists of placed meshes: a light's draws and the first draws go by it)
void SetElement(const FCommandContextRHI* context, const void* element);
// the draws that follow are first draws of elements: each takes a kept light's draw of the same element with it
void BeginElements();
void EndElements();
// the draws that follow are a light's pass over elements: those already joined are left out
void BeginLightElements(const void* light);
// the draws that follow are the primitive's own: each takes the kept draw of the same triangles with it. null ends it
void SetPrimitive(const void* primitive);
// the draws that follow are a light's pass over a primitive: those already joined are left out. nulls end it
void SetLightPass(const void* light, const void* primitive);
}
#if defined(__vita__)
// draws that a second thread records together with the rendering thread, in chunks: the chunks reach the gpu in their order, then what
// the rendering thread draws between Begin and End. EDAY_ONE_RECORDER=1: one thread draws all
namespace TwoRecorders {
// draws a chunk with the context given, which has the states of the pass and of the registers nothing. it can be asked for twice
using FDrawChunk = void (*)(void* of, INT chunk, FCommandContextRHI* context);
// 0 when there is no second thread: nothing was begun. the context is the one the rendering thread goes on with
UBOOL Begin(FCommandContextRHI* context, INT numChunks, FDrawChunk draw, void* of);
// between two of the rendering thread's own draws: hands in what is done
void Poll();
void End();
// the second thread draws only what was drawn with before. 1 when the chunk is given back, and nothing more of it need be drawn
UBOOL IsGivenBack(const FCommandContextRHI* context);
// gives the chunk back when a shader is not on the device yet. 1 when it did
UBOOL GiveBackUnready(const FCommandContextRHI* context, const class FShader* vertexShader, const class FShader* pixelShader);
}
#endif
// with EDAY_GATHER_EVERY_SECOND the small blurred picture of the scene is made every second frame and read from the last one in
// between. 1 when this frame makes it
UBOOL GathersThisFrame();
// how much nearer a mesh changes to its next level of detail than on the console: 1 as there, 2 at twice the size on screen.
// the screen is a quarter of the console's and held at arm's length. EDAY_LOD_BIAS=n
FLOAT GetDetailBias();
// whether this frame's first pass draws into the scene colour itself, whose texture is then made after the lights
UBOOL DrawsIntoSceneColor();
// a shader is about to read the scene colour texture
// (by this shader, from this sampler)
void NoteSceneColorRead(class FShader* shader, INT sampler);
void NoteSceneColorResolved();
// the texture is behind the picture until the last group is drawn, and whether something read it then in the last frames
void NoteSceneColorWaits(UBOOL bWaits);
UBOOL IsSceneColorReadBetween();
// port (vita): a translucent thing was drawn that has to have the scene as it is now, and whether one was in the last frames
void NoteTranslucentSceneRead(class FShader* shader);
UBOOL IsSceneReadByTranslucent();
void NoteLightsDone(); // whoever reads the picture from here on wants it as it is now

struct FViewportRHI {
    DWORD X, Y, Width, Height;
    FLOAT MinZ, MaxZ;
};
// the surfaces and the viewport as they are and as they are put back
struct FRenderTargetsRHI {
    TRefCountPtr<FRHISurface> RenderTarget; // 0x2f88
    TRefCountPtr<FRHISurface> DepthStencil; // 0x2f98
    FViewportRHI Viewport{};                // 0x3058
    FLOAT ViewportOffsetX = 0.f;            // in 0x288c, a part of a pixel. a new viewport clears it.
    FLOAT ViewportOffsetY = 0.f;            // in 0x2894
    INT ScissorRect[4]{};                   // 0x3070, left, top, right and bottom
    UBOOL bScissorEnabled = 0;              // 0x2d40
    DWORD Stamp = 1;                        // port: another number for every change
};
extern FRenderTargetsRHI GRenderTargets;
void RHISetRenderTarget(FRHISurface* surface); // 8222b068, sets the viewport to all of it
void RHISetDepthStencil(FRHISurface* surface); // 8222b398
// 8254ee20: both at once, with the direction of the depth. the textures of the last pass are taken off.
void RHISetRenderTargets(FCommandContextRHI* context, const FSurfaceRHIRef& color, const FSurfaceRHIRef& depth);
extern TRefCountPtr<FRHISurface> GBackBufferSurface; // 82becb9c
void RHISetScissorRect(FCommandContextRHI* context, UBOOL bEnable, INT minX, INT minY, INT maxX, INT maxY); // 8254e8c8
void RHISetViewport(const FViewportRHI& viewport); // 8222abf8
// the world is drawn with two samples for each pixel, into surfaces of its own
void RHIBeginMultiSampledDepthPass(DWORD sizeX, DWORD sizeY); // 8254f4c0
void RHIBeginMultiSampledRendering();                         // 8254f680
void RHIAddSampleOffset(); // moves the picture so that the first sample lies where the centre of the pixel was
// 8254f850: the mean of the samples is the colour and the first one the depth
void RHIEndMultiSampledRendering(const FTexture2DRHIRef& depthTexture, const FTexture2DRHIRef& colorTexture);
void RHIRestoreDepth(const FTexture2DRHIRef& depthTexture); // 8254f9e0, to the surface that is set, and clears its stencil
struct FDeviceRect {
    INT X1, Y1, X2, Y2;
};
enum EResolveFlags : DWORD {
    Resolve_RenderTarget0 = 0,
    Resolve_DepthStencil = 4,
    Resolve_Fragment0 = 0x10, // the first sample of each pixel
    Resolve_ClearRenderTarget = 0x100,
    Resolve_ClearDepthStencil = 0x200,
    Resolve_ExponentBiasShift = 26,
};
// 82235528: copies from the surface that is set now. a null rectangle is all of it.
void DeviceResolve(DWORD flags, const FDeviceRect* source, FRHITexture* texture, const FDeviceRect* dest, DWORD face);
// port: a surface's whole picture into the target that is drawn to (the one scene frame's picture into the one that is shown)
void DeviceCopyToTarget(struct FRHISurface* from);
// port: the surface is drawn from edge to edge next, what it held is not needed
void DeviceForget(struct FRHISurface* surface);
#if defined(__vita__)
// port: a pause's picture. the first takes all of the target that is drawn to into a texture of the screen's size, the second
// draws that texture over all of the target that is drawn to
void DeviceKeepPicture(struct FRHITexture* kept);
void DeviceDrawKeptPicture(struct FRHITexture* kept);
// port: a number that goes up with every final pass whose picture lacks something that may still come (a blur whose text or
// program is not ready): a pause's picture is kept only once it stands still
DWORD FinalPassOwedCount();
#endif

extern FCommandContextRHI* GDirect3DDevice; // 82becba0
// what the scene is drawn into
extern FSurfaceRHIRef GSceneColorSurface; // 82c0de54
extern FSurfaceRHIRef GSceneDepthSurface; // 82c0de9c
extern FSurfaceRHIRef GVelocitySurface;   // 82c0df50
extern FSurfaceRHIRef GShadowDepthSurface;      // 82c0dec0
extern FSurfaceRHIRef GSceneColorRawSurface;    // 82c0de78, the same memory as the scene color, copied without a change
extern FSurfaceRHIRef GLightAttenuationSurface; // 82c0df2c, what the shadows leave of a light
extern INT GCurrentColorExpBias; // 82bfa54c, of the target that is drawn to
void RHISetViewport(DWORD minX, DWORD minY, DWORD maxX, DWORD maxY); // 8254e848, with all of the depth
enum EClearFlags : DWORD { Clear_Color = 0xf, Clear_Depth = 0x10, Clear_Stencil = 0x20 };
void RHIClear(FCommandContextRHI* context, DWORD flags, DWORD stencil, FLOAT depth, const FLinearColor& color); // 8222cc48
// 8254f3d0: 1 is far for the depth
void RHIClear(FCommandContextRHI* context, UBOOL bClearColor, const FLinearColor& color, UBOOL bClearDepth, FLOAT depth, UBOOL bClearStencil, DWORD stencil);
void RHISetColorWriteEnable(FCommandContextRHI* context, UBOOL bEnable);
void RHISetColorWriteMask(FCommandContextRHI* context, DWORD mask); // a bit for red, green, blue and alpha
void RHIPresent(UBOOL bLockToVsync); // 824a5170
FRHISurface* RHICreateBackBufferSurface(DWORD sizeX, DWORD sizeY, DWORD deviceFormat);
// 824a4d48: makes the device and what waits for it. the narrow screen gets a smaller picture.
void RHIInit(UBOOL isHighDefinition);
void RHIReadSettings(); // a part of 8245d248
extern TRefCountPtr<FRHITexture2D> GFrontBufferTexture; // 82becb98
extern INT GScreenWidth;  // 82bb6fec
extern INT GScreenHeight; // 82bb6ff0

void RHISetBlendState(FCommandContextRHI* context, const FRHIBlendState* state);           // 8254ed40
void RHISetDepthState(FCommandContextRHI* context, const FRHIDepthState* state);           // 8254eb30
void RHISetStencilState(FCommandContextRHI* context, const FRHIStencilState* state);       // 8254ebc8
void RHIBeginHiStencilRecord(FCommandContextRHI* context); // 8254efd8, empties it
void RHIBeginHiStencilPlayback(FCommandContextRHI* context);
void RHIEndHiStencil(FCommandContextRHI* context);
void RHISetRasterizerState(FCommandContextRHI* context, const FRHIRasterizerState* state); // 8254e7a0
void RHISetSamplerState(FCommandContextRHI* context, FRHIPixelShader* shader, INT index, const FRHISamplerState* state, const FRHITexture* texture); // 8254e9e0
void RHISetBoundShaderState(FCommandContextRHI* context, const FBoundShaderStateRHIRef& state); // 8254e948
// draws vertices the device copies, nothing when they are too many for its buffer
void RHIDrawPrimitiveUP(FCommandContextRHI* context, EPrimitiveType type, INT numPrimitives, const void* vertices, INT stride); // 8254f168
// the vertices are left out when they or the indices do not fit the buffer
void RHIDrawIndexedPrimitiveUP(FCommandContextRHI* context, EPrimitiveType type, INT minVertex, INT numVertices, INT numPrimitives, const void* indices,
                               INT indexStride, const void* vertices, INT vertexStride); // 8254f2b0
void RHISetRasterizerStateImmediate(FCommandContextRHI* context, const FRasterizerStateInitializerRHI& initializer); // 8257bd98
// from the streams that are set
void RHIDrawPrimitive(FCommandContextRHI* context, EPrimitiveType type, INT firstVertex, INT numPrimitives);
void RHIDrawIndexedPrimitive(FCommandContextRHI* context, const class FIndexBuffer* indices, EPrimitiveType type, INT firstIndex, INT numPrimitives);
// four vertices for each particle, written into the command buffer
void RHIDrawSprites(FCommandContextRHI* context, const struct FDynamicSpriteEmitterData& data, const TArray<struct FParticleOrder>* order);
void RHIDrawSprites(FCommandContextRHI* context, const struct FDynamicSubUVEmitterData& data, const TArray<struct FParticleOrder>* order);
// the value in all four parts of the register
void SetPixelShaderValue(FCommandContextRHI* context, const FShaderParameter& parameter, FLOAT value);
// also says that the texture was used now
void SetTextureParameter(FCommandContextRHI* context, FRHIPixelShader* shader, const FShaderParameter& parameter, FTexture* texture);

// 825b3940: a restored picture comes from the texture it was resolved to
void BeginRenderingSceneColor(UBOOL bRestore);
void FinishRenderingSceneColor(); // 825b3990, to the texture
void BeginRenderingLightAttenuation();
void FinishRenderingLightAttenuation(); // 825b3b88
// the light attenuation has this many pictures, so that the attenuation of several lights can be drawn before the lights. the
// chosen one is what GLightAttenuationTexture and GLightAttenuationSurface name. 0 is the one every other pass uses.
constexpr INT NumLightAttenuations = 2;
void SelectLightAttenuation(INT index);

// a state that is made once for all who name the same values
template<class RefType, auto Create, auto... Values>
class TStaticStateRHI {
public:
    static decltype(RefType().Reference) GetRHI()
    {
        static FStateResource resource;
        return resource.State.Reference;
    }

private:
    struct FStateResource final : FRenderResource {
        RefType State; // 0x14

        FStateResource() { Init(); }
        ~FStateResource() override { Release(); }
        void InitRHI() override { State = Create({Values...}); }
        void ReleaseRHI() override { State = nullptr; }
    };
};
template<ESamplerFilter Filter = SF_Point, ESamplerAddressMode U = AM_Clamp, ESamplerAddressMode V = AM_Clamp, ESamplerAddressMode W = AM_Clamp>
using TStaticSamplerState = TStaticStateRHI<FSamplerStateRHIRef, RHICreateSamplerState, Filter, U, V, W>;
template<ERasterizerFillMode Fill = FM_Solid, ERasterizerCullMode Cull = CM_None>
using TStaticRasterizerState = TStaticStateRHI<FRasterizerStateRHIRef, RHICreateRasterizerState, Fill, Cull>;
template<UBOOL Write = 1, ECompareFunction Test = CF_LessEqual>
using TStaticDepthState = TStaticStateRHI<FDepthStateRHIRef, RHICreateDepthState, Write, Test>;
template<UBOOL Front = 0, ECompareFunction FrontTest = CF_Always, EStencilOp FrontFail = SO_Keep, EStencilOp FrontDepthFail = SO_Keep, EStencilOp FrontPass = SO_Keep,
         UBOOL Back = 0, ECompareFunction BackTest = CF_Always, EStencilOp BackFail = SO_Keep, EStencilOp BackDepthFail = SO_Keep, EStencilOp BackPass = SO_Keep,
         DWORD ReadMask = 0xffffffff, DWORD WriteMask = 0xffffffff, DWORD Ref = 0>
using TStaticStencilState = TStaticStateRHI<FStencilStateRHIRef, RHICreateStencilState, Front, FrontTest, FrontFail, FrontDepthFail, FrontPass, Back, BackTest, BackFail,
                                            BackDepthFail, BackPass, ReadMask, WriteMask, Ref>;
template<EBlendOperation ColorOp = BO_Add, EBlendFactor ColorSource = BF_One, EBlendFactor ColorDest = BF_Zero, EBlendOperation AlphaOp = BO_Add,
         EBlendFactor AlphaSource = BF_One, EBlendFactor AlphaDest = BF_Zero, ECompareFunction AlphaTest = CF_Always, BYTE AlphaRef = 255>
using TStaticBlendState =
    TStaticStateRHI<FBlendStateRHIRef, RHICreateBlendState, ColorOp, ColorSource, ColorDest, AlphaOp, AlphaSource, AlphaDest, AlphaTest, AlphaRef>;
