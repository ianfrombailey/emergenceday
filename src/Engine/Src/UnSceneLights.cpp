// the four kinds of lights as the rendering thread knows them.
#include "UnDrawingPolicy.h"
#include "UnScenePrivate.h"
#include "UnShaderShadow.h"
#include <algorithm>
#include <cmath>

template <class T>
static T* FindShader()
{
    return static_cast<T*>(GetGlobalShaderMap(SP_XBOXD3D)->FindRef(&T::StaticType).Reference);
}
static const FBoundShaderStateRHIRef& MakeBoundState(FBoundShaderStateRHIRef& state, FRHIVertexDeclaration* declaration, DWORD stride, FShader* vertexShader,
                                                     FShader* pixelShader)
{
    if (!state) {
        const DWORD strides[MaxVertexElementCount] = {stride};
        state = RHICreateBoundShaderState(declaration, strides, vertexShader->GetVertexShader(), pixelShader ? pixelShader->GetPixelShader() : nullptr);
    }
    return state;
}
FBoundShaderStateRHIRef& FLightSceneInfo::GetBranchingModShadowProjectionBoundShaderState() const
{
    return BranchingModShadowProjectionBoundShaderStates[GetBranchingShadowQuality(ShadowTechnique)];
}

template <class LightPolicy, class Base, class Component>
class TLightScene final : public Base {
public:
    explicit TLightScene(const Component* component) : Base(component) {}
    FLightSceneDPGInfoInterface* GetDPGInfo(DWORD depthPriorityGroup) override { return &DPGInfos[depthPriorityGroup]; } // 82514fe8, 8253bf00
    // 82514ff8, 82531d78
    FShadowProjectionPixelShader* GetModShadowProjectionPixelShader() const override { return FindShader<TModShadowProjectionPixelShader<LightPolicy>>(); }
    // 82515038, 82531db8
    FBranchingShadowProjectionPixelShader* GetBranchingModShadowProjectionPixelShader() const override
    {
        return static_cast<FBranchingShadowProjectionPixelShader*>(
            ChooseBranchingShadowShader(this->ShadowTechnique, FindShader<TBranchingModShadowProjectionPixelShader<LightPolicy, FLowShadowQuality>>(),
                                        FindShader<TBranchingModShadowProjectionPixelShader<LightPolicy, FMediumShadowQuality>>(),
                                        FindShader<TBranchingModShadowProjectionPixelShader<LightPolicy, FHighShadowQuality>>()));
    }
    // 825150e8, 82531e68
    FModShadowVolumePixelShader* GetModShadowVolumePixelShader() const override { return FindShader<TModShadowVolumePixelShader<LightPolicy>>(); }
    // 82515128, 82531ea8
    const FBoundShaderStateRHIRef& GetModShadowProjectionBoundShaderState() const override
    {
        return MakeBoundState(this->ModShadowProjectionBoundShaderState, GetPositionVertexDeclaration(), sizeof(FVector), FindShader<FModShadowProjectionVertexShader>(),
                              GetModShadowProjectionPixelShader());
    }
    // 82515238, 82531fb8
    const FBoundShaderStateRHIRef& GetModShadowVolumeBoundShaderState() const override
    {
        return MakeBoundState(this->ModShadowVolumeBoundShaderState, GetSimpleElementVertexDeclaration(), 0x30, FindShader<FModShadowVolumeVertexShader>(),
                              GetModShadowVolumePixelShader());
    }

private:
    TLightSceneDPGInfo<LightPolicy> DPGInfos[SDPG_UnrealEdForeground + 1];
};

// a sky light is not drawn by itself, the primitives take its colors
class FSkyLightScene final : public FLightSceneInfo {
public:
    // 82539818
    explicit FSkyLightScene(const USkyLightComponent* component) : FLightSceneInfo(component)
    {
        const FLinearColor color = MakeLinearColor(component->LowerColor);
        const FLOAT brightness = component->LowerBrightness;
        LowerColor = {color.R * brightness, color.G * brightness, color.B * brightness, color.A * brightness};
    }
    // 825394e0
    void AttachPrimitive(FPrimitiveSceneInfo* primitive) override
    {
        AddColor(primitive->UpperSkyColor, Color, 1.f);
        AddColor(primitive->LowerSkyColor, LowerColor, 1.f);
    }
    // 82539570
    void DetachPrimitive(FPrimitiveSceneInfo* primitive) override
    {
        AddColor(primitive->UpperSkyColor, Color, -1.f);
        AddColor(primitive->LowerSkyColor, LowerColor, -1.f);
    }
    FLightSceneDPGInfoInterface* GetDPGInfo(DWORD) override { return &DPGInfo; } // 82539600
    // nothing is multiplied with a shadow of the sky
    // 82539618
    const FBoundShaderStateRHIRef& GetModShadowProjectionBoundShaderState() const override
    {
        return MakeBoundState(ModShadowProjectionBoundShaderState, GetPositionVertexDeclaration(), sizeof(FVector), FindShader<FModShadowProjectionVertexShader>(), nullptr);
    }
    // 825396f0
    const FBoundShaderStateRHIRef& GetModShadowVolumeBoundShaderState() const override
    {
        return MakeBoundState(ModShadowVolumeBoundShaderState, GetSimpleElementVertexDeclaration(), 0x30, FindShader<FModShadowVolumeVertexShader>(), nullptr);
    }

private:
    struct FNothingToDraw final : FLightSceneDPGInfoInterface {
        UBOOL DrawStaticMeshes(FCommandContextRHI*, const FSceneView&, const FBitArray&) const override { return 0; }
        INT AttachStaticMesh(const FLightSceneInfo*, FStaticMesh*) override { return 4; }
        UBOOL DrawDynamicMesh(FCommandContextRHI*, const FSceneView&, const FLightSceneInfo*, const FMeshElement&, UBOOL, UBOOL, const FPrimitiveSceneInfo*) const override { return 0; }
    };
    static void AddColor(FLinearColor& sum, const FLinearColor& color, FLOAT sign)
    {
        sum.R += sign * color.R;
        sum.G += sign * color.G;
        sum.B += sign * color.B;
        sum.A += sign * color.A;
    }

    FNothingToDraw DPGInfo;  // 0x190
    FLinearColor LowerColor; // 0x194
};

FPointLightSceneInfo::FPointLightSceneInfo(const UPointLightComponent* component)
    : FLightSceneInfo(component), Radius(component->Radius), InvRadius(1.f / component->Radius), FalloffExponent(component->FalloffExponent),
      ShadowFalloffExponent(component->ShadowFalloffExponent)
{
}
UBOOL FPointLightSceneInfo::AffectsBounds(const FBoxSphereBounds& bounds) const
{
    const FVector offset = bounds.Origin - Origin;
    const FLOAT reach = Radius + bounds.SphereRadius;
    return !(reach * reach < Dot(offset, offset));
}

static FPlane TransformPosition(const FMatrix& m, const FVector& v)
{
    const FVector position = TransformPoint(m, v);
    return {position.X, position.Y, position.Z, v.X * m.XPlane.W + v.Y * m.YPlane.W + v.Z * m.ZPlane.W + m.WPlane.W};
}

// 825399f0: narrows the range of pixels on one axis to what the sphere covers. x and z are its center in the view, sign turns the axis over.
// 0 when nothing is left
static UBOOL ClipToSphere(FLOAT x, FLOAT z, FLOAT radius, FLOAT sign, FLOAT start, FLOAT size, const FVector& axis, const FSceneView& view, INT& first, INT& last)
{
    const FLOAT lengthSquared = x * x + z * z;
    const FLOAT discriminant = (lengthSquared - radius * radius) * (z * z);
    if (!(discriminant < 0.f)) {
        // the two planes through the eye that touch the sphere
        const FLOAT root = std::sqrt(discriminant);
        for (INT i = 0; i < 2; i++) {
            const FLOAT normalX = (x * radius + (i ? root : -root)) / lengthSquared;
            const FLOAT normalZ = (radius - normalX * x) / z;
            const FLOAT touchZ = z - normalZ * radius;
            if (!(touchZ > 0.f))
                continue;
            const FLOAT touchX = -(touchZ / normalX * normalZ);
            const FPlane projected = TransformPosition(view.ProjectionMatrix, {axis.X * touchX, axis.Y * touchX, touchZ});
            const FLOAT screen = (axis.X * projected.X + axis.Y * projected.Y + axis.Z * projected.Z) / projected.W;
            const FLOAT pixel = (screen + sign) * sign * 0.5f * size + start;
            if (std::signbit(normalX) == std::signbit(sign))
                first = std::max(first, static_cast<INT>(std::floor(pixel)));
            else
                last = std::min(last, static_cast<INT>(std::ceil(pixel)));
        }
    }
    return first <= last;
}
void FPointLightSceneInfo::SetScissorRect(FCommandContextRHI* context, const FSceneView& view) const
{
    const FVector offset = Origin - view.ViewOrigin;
    if (!(Radius < std::sqrt(Dot(offset, offset))))
        return;
    const FPlane center = TransformPosition(view.ViewMatrix, {Origin.X, Origin.Y, Origin.Z});
    const INT x = view.RenderTargetX, y = view.RenderTargetY;
    INT minX = x, maxX = static_cast<INT>(x + view.SizeX);
    if (!ClipToSphere(center.X, center.Z, Radius, 1.f, static_cast<FLOAT>(x), static_cast<FLOAT>(view.SizeX), {1.f, 0.f, 0.f}, view, minX, maxX))
        return;
    INT minY = y, maxY = static_cast<INT>(y + view.SizeY);
    if (!ClipToSphere(center.Y, center.Z, Radius, -1.f, static_cast<FLOAT>(y), static_cast<FLOAT>(view.SizeY), {0.f, 1.f, 0.f}, view, minY, maxY))
        return;
    RHISetScissorRect(context, 1, minX, minY, maxX, maxY);
}

FSpotLightSceneInfo::FSpotLightSceneInfo(const USpotLightComponent* component) : FPointLightSceneInfo(component)
{
    static constexpr FLOAT DegreesToRadians = 0.017453292f, MaxOuterCone = 1.554343f;
    const FLOAT innerDegrees = component->InnerConeAngle;
    const FLOAT inner = (!(innerDegrees >= 0.f) ? 0.f : innerDegrees < 89.f ? innerDegrees : 89.f) * DegreesToRadians;
    FLOAT outer = component->OuterConeAngle * DegreesToRadians;
    if (outer < inner + 0.001f)
        outer = inner + 0.001f;
    else if (outer >= MaxOuterCone)
        outer = MaxOuterCone;
    CosOuterCone = std::cos(outer);
    SinOuterCone = std::sin(outer);
    CosInnerCone = std::cos(inner);
    InvCosConeDifference = 1.f / (CosInnerCone - CosOuterCone);
}
UBOOL FSpotLightSceneInfo::AffectsBounds(const FBoxSphereBounds& bounds) const
{
    if (!FPointLightSceneInfo::AffectsBounds(bounds))
        return 0;
    // the sphere against the cone that is moved back so far that its sides are one sphere radius away
    const FVector direction{WorldToLight.XPlane.Z, WorldToLight.YPlane.Z, WorldToLight.ZPlane.Z};
    const FVector fromApex = bounds.Origin - (Origin - direction * (bounds.SphereRadius / SinOuterCone));
    const FLOAT along = Dot(direction, fromApex);
    if (!(along > 0.f) || !(Dot(fromApex, fromApex) * CosOuterCone * CosOuterCone <= along * along))
        return 0;
    // behind the light only the distance to its tip counts
    const FVector fromLight = bounds.Origin - Origin;
    const FLOAT behind = -Dot(direction, fromLight), distanceSquared = Dot(fromLight, fromLight);
    if (behind <= 0.f || behind * behind < SinOuterCone * SinOuterCone * distanceSquared)
        return 1;
    return distanceSquared <= bounds.SphereRadius * bounds.SphereRadius;
}

UBOOL DrawDynamicLight(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light, const FMeshElement& mesh, UBOOL bBackFace, UBOOL bPreFog,
                       const FPrimitiveSceneInfo* primitive)
{
    const FMaterial* material = mesh.MaterialInstance->GetMaterial();
    const BYTE blendMode = material->GetBlendMode();
    if ((blendMode != BLEND_Opaque && blendMode != BLEND_Masked) || material->IsDistorted() || material->GetLightingModel() == MLM_Unlit)
        return 0;
    return light->GetDPGInfo(mesh.DepthPriorityGroup)->DrawDynamicMesh(context, view, light, mesh, bBackFace, bPreFog, primitive);
}
template class TDynamicPrimitiveDrawer<FMeshLightingDrawingPolicyFactory>; // 825c2fa0

FLightSceneInfo* UDirectionalLightComponent::CreateSceneInfo() const { return new TLightScene<FDirectionalLightPolicy, FDirectionalLightSceneInfo, ULightComponent>(this); }
FLightSceneInfo* UPointLightComponent::CreateSceneInfo() const { return new TLightScene<FPointLightPolicy, FPointLightSceneInfo, UPointLightComponent>(this); }
FLightSceneInfo* USpotLightComponent::CreateSceneInfo() const { return new TLightScene<FSpotLightPolicy, FSpotLightSceneInfo, USpotLightComponent>(this); }
FLightSceneInfo* USkyLightComponent::CreateSceneInfo() const { return new FSkyLightScene(this); }
