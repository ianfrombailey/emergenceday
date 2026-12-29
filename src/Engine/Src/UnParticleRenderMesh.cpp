// draws the particles that are meshes, one call for each part of each particle.
#include "UnMaterial.h"
#include "UnParticleRender.h"
#include "UnStaticMesh.h"

#include <algorithm>
#include <cstdio>
#include <string>

// a material of the mesh with the colour and the sub image of one particle, vtable 8213042c
struct FMeshParticleMaterialInstance final : FMaterialInstance {
    const FMaterial* GetMaterial() const override { return Parent->GetMaterial(); }
    UBOOL GetVectorValue(const FName& name, FLinearColor& value) const override // 82588e10
    {
        if (name == FName(NAME_MeshEmitterVertexColor)) {
            value = VertexColor;
            return 1;
        }
        if (name == FName(NAME_TextureOffsetParameter)) {
            value = TextureOffset;
            return 1;
        }
        if (name == FName(NAME_TextureScaleParameter)) {
            value = TextureScale;
            return 1;
        }
        return Parent ? Parent->GetVectorValue(name, value) : 0;
    }
    UBOOL GetScalarValue(const FName& name, FLOAT& value) const override { return Parent->GetScalarValue(name, value); }
    UBOOL GetTextureValue(const FName& name, const void*& value) const override { return Parent->GetTextureValue(name, value); }

    const FMaterialInstance* Parent = nullptr; // 0x04
    FLinearColor VertexColor{};                // 0x08
    FLinearColor TextureOffset{};              // 0x18, only set with sub images
    FLinearColor TextureScale{};               // 0x28
};

// 8238afe0
static FRotator QuatToRotator(const FQuat& q) { return MatrixRotator(MakeQuatMatrix(q, MakeVector(0.f, 0.f, 0.f))); }
// 8238b0a8: from roll, pitch and yaw in degrees
static FRotator EulerToRotator(const FVector& euler)
{
    constexpr FLOAT units = 65536.f / 360.f;
    return MakeRotator(static_cast<INT>(euler.Y * units), static_cast<INT>(euler.Z * units), static_cast<INT>(euler.X * units));
}
// a unit vector, or the x axis when v has no direction
static FVector GetDirectionOrX(FVector v)
{
    NormalizeInPlace(v);
    return Dot(v, v) < 0.5f ? MakeVector(1.f, 0.f, 0.f) : v;
}

// the x axis of the mesh looks at the eye, the rotation of the particle turns it further
static FRotator GetCameraFacingRotation(const FDynamicMeshEmitterData& data, const FBaseParticle& particle, const FVector& eye)
{
    const FVector x{1.f, 0.f, 0.f}, z{0.f, 0.f, 1.f};
    const FVector toEye = GetDirectionOrX(eye - particle.Location);
    if (data.MeshAlignment == PSMA_MeshFaceCameraWithLockedAxis) {
        const FVector& axis = data.LockedAxis;
        const FQuat toAxis = FindQuatBetween(z, axis);
        FVector around = toEye - axis * Dot(toEye, axis);
        NormalizeInPlace(around);
        return QuatToRotator(FindQuatBetween(RotateVector(toAxis, x), around) * toAxis);
    }
    FRotator facing = QuatToRotator(FindQuatBetween(x, toEye));
    facing.Roll = 0;
    // spin turns about the horizontal axis across the view, roll about the view itself
    const FVector axis = data.MeshAlignment == PSMA_MeshFaceCameraWithSpin ? GetDirectionOrX(Cross(z, toEye)) : toEye;
    return QuatToRotator(QuatFromAxisAndAngle(axis, particle.Rotation) * MatrixQuat(MakeRotationMatrix(facing)));
}
static FRotator GetMeshRotation(const FDynamicMeshEmitterData& data, const FBaseParticle& particle, const FVector& eye)
{
    if (data.ScreenAlignment == PSA_TypeSpecific)
        return GetCameraFacingRotation(data, particle, eye);
    if (data.bMeshRotationActive)
        return EulerToRotator(*reinterpret_cast<const FVector*>(reinterpret_cast<const BYTE*>(&particle) + data.MeshRotationOffset));
    const FLOAT angle = static_cast<FLOAT>(particle.Rotation * 180.f * (1.0 / 3.14159265358979323846));
    return EulerToRotator({angle, angle, angle});
}
static FMatrix GetMeshToWorld(const FDynamicMeshEmitterData& data, const FBaseParticle& particle, const FVector& eye)
{
    FMatrix scale = MatrixIdentity;
    scale.XPlane.X = particle.Size.X * data.Scale.X;
    scale.YPlane.Y = particle.Size.Y * data.Scale.Y;
    scale.ZPlane.Z = particle.Size.Z * data.Scale.Z;
    return scale * MakeTransform(GetMeshRotation(data, particle, eye), particle.Location);
}

// only instances with constants take the values of the particle, a plain material is used as it is
static void SetupMaterial(FMeshParticleMaterialInstance& instance, const FDynamicMeshEmitterData& data, const FBaseParticle& particle,
                          UMaterialInstance* material)
{
    if (const auto* constant = Cast<UMaterialInstanceConstant>(material)) {
        instance.Parent = constant->GetInstance(0);
        instance.VertexColor = particle.Color;
        if (data.InterpolationMethod != PSUVIM_None) {
            const auto* offset = reinterpret_cast<const FLOAT*>(reinterpret_cast<const BYTE*>(&particle) + data.SubUVDataOffset);
            instance.TextureOffset = {offset[0], offset[1], 0.f, 0.f};
            instance.TextureScale = {1.f, 1.f, 0.f, 0.f};
            if (data.bScaleUV) {
                instance.TextureScale.R = 1.f / static_cast<FLOAT>(data.SubImages_Horizontal);
                instance.TextureScale.G = 1.f / static_cast<FLOAT>(data.SubImages_Vertical);
            }
        }
    } else if (const auto* base = Cast<UMaterial>(material)) {
        instance.Parent = base->GetInstance(0);
    }
}

// 8258b020: always the first level of the mesh. a particle is left out when one of its materials is missing.
void FParticleSystemSceneProxy::RenderMesh(FDynamicMeshEmitterData* data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg)
{
    const UBOOL wireframe = IsWireframe(view);
    INT count = data->ActiveParticles;
    if (data->MaxDrawCount >= 0 && data->MaxDrawCount < count)
        count = data->MaxDrawCount;
    for (INT i = count - 1; i >= 0; i--) {
        const auto& particle = *reinterpret_cast<const FBaseParticle*>(data->ParticleData + data->ParticleIndices[i] * data->ParticleStride);
        if (!(particle.RelativeTime < 1.f))
            continue;
        FMatrix meshToWorld = GetMeshToWorld(*data, particle, view->ViewOrigin);
        if (data->bUseLocalSpace)
            meshToWorld = meshToWorld * LocalToWorld;

#ifdef EDAY_CENSUS
        // dev aid: a piece larger than any the game has
        static INT told;
        if (const FLOAT radius = data->StaticMesh->Bounds.SphereRadius * std::max({particle.Size.X * data->Scale.X, particle.Size.Y * data->Scale.Y, particle.Size.Z * data->Scale.Z});
            !(radius < 150.f) && told++ < 100) {
            std::string name;
            for (const TCHAR* c = *data->StaticMesh->GetName(); *c; c++)
                name += static_cast<char>(*c);
            std::fprintf(stderr, "huge piece: %s, radius %.0f, size %.2f %.2f %.2f, base %.2f, scale %.2f, at %.3f of its life, piece %d of %d, stride %d\n", name.c_str(),
                         static_cast<double>(radius), static_cast<double>(particle.Size.X), static_cast<double>(particle.Size.Y), static_cast<double>(particle.Size.Z),
                         static_cast<double>(particle.BaseSize.X), static_cast<double>(data->Scale.X), static_cast<double>(particle.RelativeTime), static_cast<int>(i),
                         static_cast<int>(data->ActiveParticles), static_cast<int>(data->ParticleStride));
        }
#endif
        const auto& elements = data->LODs(0).Elements;
        TArray<FMeshParticleMaterialInstance*> materials;
        UBOOL complete = 1;
        for (INT m = 0; m < elements.Num(); m++) {
            auto* instance = new FMeshParticleMaterialInstance;
            materials.AddItem(instance);
            SetupMaterial(*instance, *data, particle, elements(m).Material);
            if (!instance->Parent)
                complete = 0;
        }
        if (complete) {
            const FStaticMeshRenderData& mesh = data->StaticMesh->LODModels(0);
            for (INT m = 0; m < mesh.Elements.Num(); m++) {
                const FStaticMeshElement& part = mesh.Elements(m);
                FMeshElement element;
                element.VertexFactory = &mesh.VertexFactory;
                element.LocalToWorld = meshToWorld;
                element.WorldToLocal = MatrixInverse(meshToWorld);
                element.PreviousLocalToWorld = meshToWorld;
                element.FirstIndex = part.FirstIndex;
                element.MinVertexIndex = part.MinVertexIndex;
                element.MaxVertexIndex = part.MaxVertexIndex;
                element.ReverseCulling = LocalToWorldDeterminant < 0.f;
                element.CastShadow = bCastShadow;
                element.DepthPriorityGroup = dpg;
                if (wireframe && mesh.WireframeIndexBuffer.bInitialized) {
                    element.IndexBuffer = &mesh.WireframeIndexBuffer;
                    element.MaterialInstance = DeselectedWireframeMaterial;
                    element.Type = PT_LineList;
                    element.NumPrimitives = mesh.WireframeIndexBuffer.Indices.Num() / 2;
                } else {
                    element.IndexBuffer = &mesh.IndexBuffer;
                    element.MaterialInstance = materials(m);
                    element.bWireframe = wireframe;
                    element.NumPrimitives = part.NumTriangles;
                }
                pdi->DrawMesh(element);
            }
        }
        // the original loses the instances of a particle it leaves out
        for (INT m = 0; m < materials.Num(); m++)
            delete materials(m);
    }
}
