// the surfaces and textures of the scene.
#include "UnScenePrivate.h"
#include "UnShaderShadow.h"

FTexture2DRHIRef GVelocityTexture, GFilterColorTexture;
FSurfaceRHIRef GFilterColorSurface;

constexpr DWORD ResolveTargetFlag = 2;
constexpr DWORD ShadowDepthTextureSize = 864;

// the pictures of the light attenuation. the one in use is in the two globals, its place here is empty meanwhile
static FTexture2DRHIRef GAttenuationTextures[NumLightAttenuations];
static FSurfaceRHIRef GAttenuationSurfaces[NumLightAttenuations];
static INT GSelectedAttenuation;

static void MakeTarget(FTexture2DRHIRef& texture, FSurfaceRHIRef& surface, DWORD sizeX, DWORD sizeY, BYTE format, DWORD surfaceFlags, const TCHAR* usage)
{
    texture = RHICreateTexture2D(sizeX, sizeY, format, 1, ResolveTargetFlag);
    surface = RHICreateTargetableSurface(sizeX, sizeY, format, texture, surfaceFlags, usage);
}

// 825b3bd8
void FSceneRenderTargets::InitRHI()
{
    if (BufferSizeX == 0 || BufferSizeY == 0)
        return;
    MakeTarget(GFilterColorTexture, GFilterColorSurface, FilterBufferSizeX, FilterBufferSizeY, PF_FloatRGBA_Full, 1, TEXT("FilterColor"));
    MakeTarget(GSceneDepthTexture, GSceneDepthSurface, BufferSizeX, BufferSizeY, PF_DepthStencil, 0, TEXT("DefaultDepth"));
    // on the console these two textures share their memory. here each has its own, the formats are not laid out the same way.
    MakeTarget(GSceneColorTexture, GSceneColorSurface, BufferSizeX, BufferSizeY, PF_FloatRGB, 1, TEXT("DefaultColor"));
    MakeTarget(GSceneColorRawTexture, GSceneColorRawSurface, BufferSizeX, BufferSizeY, PF_A2B10G10R10, 1, TEXT("DefaultColorRaw"));
    MakeTarget(GShadowDepthTexture, GShadowDepthSurface, ShadowDepthTextureSize, ShadowDepthTextureSize, PF_ShadowDepth, 1, TEXT("ShadowDepthZ"));
    MakeTarget(GLightAttenuationTexture, GLightAttenuationSurface, BufferSizeX, BufferSizeY, PF_A8R8G8B8, 0, TEXT("LightAttenuation"));
    MakeTarget(GVelocityTexture, GVelocitySurface, BufferSizeX, BufferSizeY, PF_G16R16, 0, TEXT("VelocityBuffer"));
}

void SelectLightAttenuation(INT index)
{
    if (index == GSelectedAttenuation || index < 0 || index >= NumLightAttenuations || !GLightAttenuationTexture)
        return;
    GAttenuationTextures[GSelectedAttenuation] = GLightAttenuationTexture;
    GAttenuationSurfaces[GSelectedAttenuation] = GLightAttenuationSurface;
    if (!GAttenuationTextures[index])
        MakeTarget(GAttenuationTextures[index], GAttenuationSurfaces[index], GLightAttenuationTexture->SizeX, GLightAttenuationTexture->SizeY, PF_A8R8G8B8, 0,
                   TEXT("LightAttenuation"));
    GLightAttenuationTexture = GAttenuationTextures[index];
    GLightAttenuationSurface = GAttenuationSurfaces[index];
    GAttenuationTextures[index] = nullptr;
    GAttenuationSurfaces[index] = FSurfaceRHIRef();
    GSelectedAttenuation = index;
}

// 825b4250
void FSceneRenderTargets::ReleaseRHI()
{
    for (INT i = 0; i < NumLightAttenuations; i++) {
        GAttenuationTextures[i] = nullptr;
        GAttenuationSurfaces[i] = FSurfaceRHIRef();
    }
    GSelectedAttenuation = 0;
    RHISetRenderTargets(GDirect3DDevice, FSurfaceRHIRef(), FSurfaceRHIRef());
    for (FTexture2DRHIRef* texture : {&GFilterColorTexture, &GSceneColorTexture, &GSceneColorRawTexture, &GSceneDepthTexture, &GShadowDepthTexture,
                                      &GLightAttenuationTexture, &GVelocityTexture})
        *texture = nullptr;
    for (FSurfaceRHIRef* surface : {&GFilterColorSurface, &GSceneColorSurface, &GSceneColorRawSurface, &GSceneDepthSurface, &GShadowDepthSurface,
                                    &GLightAttenuationSurface, &GVelocitySurface})
        *surface = FSurfaceRHIRef();
}

// 825b3990
void FinishRenderingSceneColor() { RHICopyToResolveTarget(GSceneColorSurface, 1, FResolveParams()); }
