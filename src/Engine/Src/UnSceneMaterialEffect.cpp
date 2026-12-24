// an effect that draws a material over the scene.
#include "UnScenePostProcess.h"
#include "UnTileRenderer.h"
#include "UnWorld.h"

namespace {
class FMaterialSceneProxy final : public FPostProcessSceneProxy {
public:
    FMaterialSceneProxy(const UMaterialEffect& effect, const FPostProcessSettings* settings); // 8252bff0
    UBOOL Render(FCommandContextRHI* context, DWORD depthPriorityGroup, FViewInfo& view, const FMatrix& canvasTransform) override; // 8252c198

private:
    const FMaterialInstance* MaterialInstance; // 0x08
};

// the color settings of the world go to the material when it is an instance with constants
FMaterialSceneProxy::FMaterialSceneProxy(const UMaterialEffect& effect, const FPostProcessSettings* settings)
    : FPostProcessSceneProxy(effect), MaterialInstance(effect.Material ? effect.Material->GetInstance(0) : GEngine->DefaultMaterial->GetInstance(0))
{
    UMaterialInstanceConstant* const material = settings ? Cast<UMaterialInstanceConstant>(effect.Material) : nullptr;
    if (!material)
        return;
    const auto toColor = [](const FVector& v) { return FLinearColor{v.X, v.Y, v.Z, 0.f}; };
    material->SetScalarParameterValue(NAME_Desaturation, settings->Scene_Desaturation);
    material->SetVectorParameterValue(NAME_HighLights, toColor(settings->Scene_HighLights));
    material->SetVectorParameterValue(NAME_MidTones, toColor(settings->Scene_MidTones));
    material->SetVectorParameterValue(NAME_Shadows, toColor(settings->Scene_Shadows));
}
UBOOL FMaterialSceneProxy::Render(FCommandContextRHI* context, DWORD, FViewInfo& view, const FMatrix&)
{
    if (MaterialInstance->GetMaterial()->IsDistorted())
        return 0;
    RHISetRenderTargets(context, GSceneColorSurface, GSceneDepthSurface);
    RHISetViewport(view.RenderTargetX, view.RenderTargetY, view.RenderTargetX + static_cast<INT>(view.SizeX), view.RenderTargetY + static_cast<INT>(view.SizeY));
    RHISetColorWriteMask(context, 7); // the alpha stays
    FTileRenderer().DrawTile(context, view, MaterialInstance);
    RHISetColorWriteMask(context, 0xf);
    FinishRenderingSceneColor();
    return 1;
}
} // namespace

// 8252c2c8
FPostProcessSceneProxy* UMaterialEffect::CreateSceneProxy(const FPostProcessSettings* settings)
{
    if (!Material || (settings && !settings->bEnableSceneEffect))
        return nullptr;
    return new FMaterialSceneProxy(*this, settings);
}
