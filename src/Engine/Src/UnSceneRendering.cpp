// a frame of the scene: the game thread hands a family of views over, the rendering thread draws them.
#include "UnCanvas.h"
#include "UnRenderingThread.h"
#include "UnScenePrivate.h"

#include <algorithm>
#include <new>

void FlushRenderingCommands(); // 824453f8

// writes what is drawn into the lists of a view, vtable 8212f32c
class FViewElementPDI final : public FPrimitiveDrawInterface {
public:
    FViewElementPDI(FViewInfo* view, FHitProxyConsumer* hitProxyConsumer) : ViewInfo(view), HitProxyConsumer(hitProxyConsumer) { View = view; }

    UBOOL IsHitTesting() const override { return HitProxyConsumer != nullptr; } // 82550178
    // 82550190
    void SetHitProxy(HHitProxy* hitProxy) override
    {
        HitProxy = hitProxy;
        if (HitProxyConsumer && hitProxy)
            HitProxyConsumer->AddHitProxy(hitProxy);
    }
    void RegisterDynamicResource(FDynamicPrimitiveResource* resource) override { ViewInfo->DynamicResources.AddItem(resource); } // 825501f8
    // 82550228
    void DrawSprite(const FVector& position, FLOAT sizeX, FLOAT sizeY, FTexture* texture, const FLinearColor& color, BYTE depthPriority) override
    {
        ViewInfo->BatchedElements[depthPriority].AddSprite(position, sizeX, sizeY, texture, color, GetHitProxyId());
    }
    // 82550268
    void DrawLine(const FVector& start, const FVector& end, const FLinearColor& color, BYTE depthPriority) override
    {
        ViewInfo->BatchedElements[depthPriority].AddLine(start, end, color, GetHitProxyId());
    }
    // 825502a8
    void DrawPoint(const FVector& position, const FLinearColor& color, FLOAT pointSize, BYTE depthPriority) override
    {
        ViewInfo->BatchedElements[depthPriority].AddPoint(position, pointSize, color, GetHitProxyId());
    }
    // 825502e8: the bits say what the last mesh of the group is
    void DrawMesh(const FMeshElement& mesh) override
    {
        const DWORD group = mesh.DepthPriorityGroup <= SDPG_UnrealEdForeground ? mesh.DepthPriorityGroup : DWORD(SDPG_World);
        const FMaterial* const material = mesh.MaterialInstance ? mesh.MaterialInstance->GetMaterial() : nullptr;
        ViewInfo->TranslucentMeshGroups = ViewInfo->TranslucentMeshGroups | DWORD(material && material->GetBlendMode() > BLEND_Masked) << group;
        ViewInfo->DistortionMeshGroups = ViewInfo->DistortionMeshGroups | DWORD(material && material->IsDistorted()) << group;

        auto* const element = new FViewMeshElement;
        static_cast<FMeshElement&>(*element) = mesh;
        element->HitProxyId = GetHitProxyId();
        ViewInfo->MeshElements[group].AddItem(element);
    }

private:
    FViewInfo* ViewInfo;                 // 0x08
    TRefCountPtr<HHitProxy> HitProxy;    // 0x0c
    FHitProxyConsumer* HitProxyConsumer; // 0x10

    INT GetHitProxyId() const { return HitProxy ? HitProxy->Id : -1; }
};

void DrawFrustum(FPrimitiveDrawInterface* pdi, const FMatrix& worldToFrustum, const FLinearColor& color); // 825a5ea0

// 825bc9f0, three circles
static void DrawWireSphere(FPrimitiveDrawInterface* pdi, const FPlane& sphere, BYTE depthPriority)
{
    const FVector x = MakeVector(1.f, 0.f, 0.f), y = MakeVector(0.f, 1.f, 0.f), z = MakeVector(0.f, 0.f, 1.f);
    constexpr FColor white{255, 255, 255, 255};
    DrawWireCircle(pdi, sphere, x, y, white, sphere.W, 64, depthPriority);
    DrawWireCircle(pdi, sphere, x, z, white, sphere.W, 64, depthPriority);
    DrawWireCircle(pdi, sphere, y, z, white, sphere.W, 64, depthPriority);
}
// in 825bcb18: the box of the shadow in the color of its light, and the sphere of the subject
void FSceneRenderer::DrawShadowFrustum(FViewInfo& view, const FProjectedShadowInfo& shadow, const FPlane& bounds) const
{
    FViewElementPDI pdi(&view, nullptr);
    const FPrimitiveSceneInfo* const subject = shadow.GetFirstDynamicSubject();
    const INT hue = (shadow.LightSceneInfo->Id + (subject ? subject->Id : 0)) * 31;
    DrawFrustum(&pdi, shadow.ReceiverMatrix, MakeColorFromHSV(static_cast<BYTE>(hue), 0, 255));
    DrawWireSphere(&pdi, bounds, SDPG_World);
}

// 82551948
FSceneRenderer::FSceneRenderer(const FSceneViewFamily* family, FHitProxyConsumer* hitProxyConsumer, const FMatrix& canvasTransform)
    : Scene(static_cast<FScene*>(family->Scene)), ViewFamily(*family), CanvasTransform(canvasTransform), bGatherDynamicShadowStats(family->DynamicShadowStats != nullptr)
{
    // the family points into this array, it must not grow later
    Views.Empty(family->Views.Num());
    for (INT i = 0; i < family->Views.Num(); i++) {
        FViewInfo& view = *new (&Views(Views.AddZeroed())) FViewInfo(*family->Views(i));
        ViewFamily.Views(i) = &view;
        view.Family = &ViewFamily;
        if (view.Drawer) {
            FViewElementPDI pdi(&view, hitProxyConsumer);
            view.Drawer->Draw(&view, &pdi);
        }
    }
    if (hitProxyConsumer)
        ViewFamily.ShowFlags |= SHOW_HitProxies;

    // the views are moved so that the family starts in the corner of the targets
    FLOAT minX = 0.f, minY = 0.f, maxX = 0.f, maxY = 0.f;
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        const FLOAT endX = view.X + view.SizeX, endY = view.Y + view.SizeY;
        minX = i ? std::min(minX, view.X) : view.X;
        minY = i ? std::min(minY, view.Y) : view.Y;
        maxX = i ? std::max(maxX, endX) : endX;
        maxY = i ? std::max(maxY, endY) : endY;
    }
    FamilySizeX = static_cast<DWORD>(static_cast<INT>(maxX - minX));
    FamilySizeY = static_cast<DWORD>(static_cast<INT>(maxY - minY));
    for (INT i = 0; i < Views.Num(); i++) {
        FViewInfo& view = Views(i);
        view.RenderTargetX = static_cast<INT>(view.X - minX);
        view.RenderTargetY = static_cast<INT>(view.Y - minY);
    }
}
// 8250b228
FSceneRenderer::~FSceneRenderer()
{
    for (INT i = 0; i < ProjectedShadows.Num(); i++)
        delete ProjectedShadows(i);
}

// 825550a8, vtable 8212f3a4
struct FDrawSceneCommand final : FRenderCommand {
    FSceneRenderer* Renderer; // 0x04

    explicit FDrawSceneCommand(FSceneRenderer* renderer) : Renderer(renderer) {}
    DWORD Execute() override
    {
        Renderer->Context = GDirect3DDevice;
        // the console build cannot draw what was hit
        if (!(Renderer->ViewFamily.ShowFlags & SHOW_HitProxies))
            Renderer->Render();
        delete Renderer;
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("FDrawSceneCommand"); } // 82555110
};

// 82554f90
void BeginRenderingViewFamily(FCanvas* canvas, FSceneViewFamily* family)
{
    canvas->Flush();
    auto* const renderer = new FSceneRenderer(family, canvas->HitProxyConsumer, canvas->TransformStack(canvas->TransformStack.Num() - 1));
    if (GIsThreadedRendering) {
        EnqueueRenderCommand<FDrawSceneCommand>(renderer);
    } else {
        FDrawSceneCommand command(renderer);
        command.Execute();
    }
    // the table is filled by the rendering thread
    if (family->DynamicShadowStats)
        FlushRenderingCommands();
}

#if defined(__vita__)
// port: a pause's picture (UnGameViewportDraw.cpp): the world's finished picture as the target holds it before the huds and
// menus are drawn, kept in a texture of the target's size. made and let go by the rendering thread
static TRefCountPtr<FRHITexture2D> GPausePicture;

struct FKeepPausePictureCommand final : FRenderCommand {
    const FRenderTarget* Target;

    explicit FKeepPausePictureCommand(const FRenderTarget* target) : Target(target) {}
    DWORD Execute() override
    {
        if (!GPausePicture) {
            GPausePicture = RHICreateTexture2D(Target->GetSizeX(), Target->GetSizeY(), PF_A8R8G8B8, 1, TexCreate_ResolveTargetable);
            GPausePicture->DeviceFormat = GFrontBufferTexture->DeviceFormat;
        }
        RHISetRenderTargets(GDirect3DDevice, Target->RenderTargetSurfaceRHI, FSurfaceRHIRef());
        DeviceKeepPicture(GPausePicture);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("FKeepPausePictureCommand"); }
};

struct FDrawPausePictureCommand final : FRenderCommand {
    const FRenderTarget* Target;

    explicit FDrawPausePictureCommand(const FRenderTarget* target) : Target(target) {}
    DWORD Execute() override
    {
        RHISetRenderTargets(GDirect3DDevice, Target->RenderTargetSurfaceRHI, FSurfaceRHIRef());
        DeviceDrawKeptPicture(GPausePicture);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("FDrawPausePictureCommand"); }
};

struct FLetGoPausePictureCommand final : FRenderCommand {
    DWORD Execute() override
    {
        GPausePicture = nullptr;
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("FLetGoPausePictureCommand"); }
};

template <class T, class... A>
static void RunPausePictureCommand(A... arguments)
{
    if (GIsThreadedRendering) {
        EnqueueRenderCommand<T>(arguments...);
    } else {
        T command(arguments...);
        command.Execute();
    }
}

// the target's picture as the world's frame left it: called right after that frame was handed over
void KeepPausePicture(const FRenderTarget* target) { RunPausePictureCommand<FKeepPausePictureCommand>(target); }
// the kept picture in place of a frame of the world. what the canvas holds is drawn first, as before a frame of the world
void DrawPausePicture(FCanvas* canvas, const FRenderTarget* target)
{
    canvas->Flush();
    RunPausePictureCommand<FDrawPausePictureCommand>(target);
}
void FreePausePicture() { RunPausePictureCommand<FLetGoPausePictureCommand>(); }
#endif
