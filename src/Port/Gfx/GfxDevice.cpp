// the device itself: clears, copies out of the surfaces, the screen, the occlusion queries, and the movies it cannot decode.
#include "GfxPrivate.h"

#include "UnScenePrivate.h"

#include <algorithm>

namespace gfx = port::gfx;

namespace Xdk {

// 8223a840
FCommandContextRHI* CreateDevice()
{
    static FCommandContextRHI context;
    return &context;
}

// movies in the format of windows media have no decoder here, the caller goes on without a picture
void* CreateMovieFromFile(void*, DWORD, DWORD) { return nullptr; }
void* CreateMovieFromMemory(const void*, DWORD) { return nullptr; }
void GetMovieInfo(void*, FMovieInfo& info) { info = {}; }
void GetMovieStatus(void*, FMovieStatus& status) { status = {}; }
void ReleaseMovie(void*) {}

}

// 8222cc48: the part of the targets inside the viewport and the scissor rectangle
void RHIClear(FCommandContextRHI*, DWORD flags, DWORD stencil, FLOAT depth, const FLinearColor& color)
{
    const FRenderTargetsRHI& targets = GRenderTargets;
    gfx::DrawState state = {};
    state.Targets[0] = GetDeviceTexture(targets.RenderTarget);
    state.DepthTarget = GetDeviceTexture(targets.DepthStencil);
    enum : uint32_t { Backend_Depth = 1, Backend_Stencil = 2, Backend_Color = 4 };
    uint32_t parts = 0;
    if (flags & Clear_Color && state.Targets[0])
        parts |= Backend_Color;
    if (flags & Clear_Depth && state.DepthTarget)
        parts |= Backend_Depth;
    if (flags & Clear_Stencil && state.DepthTarget)
        parts |= Backend_Stencil;
    if (!parts)
        return;
    const FViewportRHI& viewport = targets.Viewport;
    int32_t rect[4] = {static_cast<int32_t>(viewport.X), static_cast<int32_t>(viewport.Y), static_cast<int32_t>(viewport.X + viewport.Width),
                       static_cast<int32_t>(viewport.Y + viewport.Height)};
    if (targets.bScissorEnabled) {
        rect[0] = std::max(rect[0], targets.ScissorRect[0]);
        rect[1] = std::max(rect[1], targets.ScissorRect[1]);
        rect[2] = std::min(rect[2], targets.ScissorRect[2]);
        rect[3] = std::min(rect[3], targets.ScissorRect[3]);
    }
    const float values[4] = {color.R, color.G, color.B, color.A};
    gfx::Clear(state, parts, rect, values, depth, stencil);
}

// 82235528
void DeviceResolve(DWORD flags, const FDeviceRect* source, FRHITexture* texture, const FDeviceRect* dest, DWORD face)
{
    FRHISurface* const surface = flags & Resolve_DepthStencil ? GRenderTargets.DepthStencil : GRenderTargets.RenderTarget;
    if (!surface || !texture)
        return;
    // the exponent is a number of 6 bits with a sign
    const INT exponent = static_cast<INT>(flags) >> Resolve_ExponentBiasShift;
    int32_t rect[4];
    if (source)
        std::copy_n(&source->X1, 4, rect);
    gfx::Resolve(GetDeviceTexture(surface), source ? rect : nullptr, GetDeviceTexture(texture), face, dest ? dest->X1 : 0, dest ? dest->Y1 : 0,
                 __builtin_ldexpf(1.f, exponent));
}

void DeviceForget([[maybe_unused]] FRHISurface* surface)
{
#if defined(__vita__)
    if (surface)
        gfx::Forget(GetDeviceTexture(surface));
#endif
}

void DeviceCopyToTarget(FRHISurface* from)
{
    if (FRHISurface* const to = GRenderTargets.RenderTarget; from && to && from != to)
        gfx::Resolve(GetDeviceTexture(from), nullptr, GetDeviceTexture(to), 0, 0, 0, 1.f);
}

#if defined(__vita__)
void DeviceKeepPicture(FRHITexture* kept)
{
    if (FRHISurface* const from = GRenderTargets.RenderTarget; from && kept)
        gfx::KeepPicture(GetDeviceTexture(from), GetDeviceTexture(kept));
}

void DeviceDrawKeptPicture(FRHITexture* kept)
{
    FRHISurface* const to = GRenderTargets.RenderTarget;
    if (!to || !kept)
        return;
    // (the picture covers the target: what a swapped copy owes it is not brought back first)
    gfx::Forget(GetDeviceTexture(to));
    gfx::Resolve(GetDeviceTexture(kept), nullptr, GetDeviceTexture(to), 0, 0, 0, 1.f);
    gfx::KeptPictureFrame();
}
#endif

// 824a5170
void RHIPresent(UBOOL)
{
    DeviceResolve(Resolve_RenderTarget0, nullptr, GFrontBufferTexture, nullptr, 0);
    CountShownFrame();
    gfx::Present(GetDeviceTexture(GFrontBufferTexture.Reference), GFrontBufferTexture->SizeX, GFrontBufferTexture->SizeY);
}

namespace {

struct FRHIOcclusionQuery final : FRHIResource {
    gfx::Query Query = gfx::CreateQuery();

    ~FRHIOcclusionQuery() override { gfx::DestroyQuery(Query); }
};
gfx::Query GetDeviceQuery(FRHIResource* query) { return static_cast<FRHIOcclusionQuery*>(query)->Query; }

}

// 822301f8
FOcclusionQueryRHIRef RHICreateOcclusionQuery() { return new FRHIOcclusionQuery; }
void RHIBeginOcclusionQuery(FCommandContextRHI*, FRHIResource* query) { gfx::BeginQuery(GetDeviceQuery(query)); }
void RHIEndOcclusionQuery(FCommandContextRHI*, FRHIResource* query) { gfx::EndQuery(GetDeviceQuery(query)); }
// 825a4300
DWORD RHIGetOcclusionQueryResult(FRHIResource* query)
{
    uint32_t pixels = 0;
    gfx::QueryResult(GetDeviceQuery(query), &pixels, true);
    return pixels;
}
