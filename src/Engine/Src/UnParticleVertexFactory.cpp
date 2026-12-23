// the layouts of particle vertices and the values their shaders need.
#include "UnMaterial.h"
#include "UnParticleRender.h"
#include <cmath>
#include <cstddef>

// 825df550
static UBOOL ShouldCacheParticles(DWORD, const FMaterial* material, const FShaderType*)
{
    return material->IsUsedWithParticleSystem() || material->IsSpecialEngineMaterial();
}
// 825dffd8, 825e0720
static FVertexFactoryShaderParameters* ConstructParticleParameters() { return new FParticleVertexFactoryShaderParameters; }

// 82c0e68c, 82c0e6ac, 82c0e6cc
FVertexFactoryType FParticleVertexFactory::StaticType(TEXT("FParticleVertexFactory"), TEXT("ParticleVertexFactory"), 1, 0,
    ConstructParticleParameters, ShouldCacheParticles, 0x153); // 82ac0e40
FVertexFactoryType FParticleSubUVVertexFactory::StaticType(TEXT("FParticleSubUVVertexFactory"), TEXT("ParticleSubUVVertexFactory"), 1, 0,
    ConstructParticleParameters, ShouldCacheParticles, 0x153); // 82ac0e88
FVertexFactoryType FParticleBeamTrailVertexFactory::StaticType(TEXT("FParticleBeamTrailVertexFactory"), TEXT("ParticleBeamTrailVertexFactory"), 1, 0,
    ConstructParticleParameters, ShouldCacheParticles, 0x153); // 82ac0ed0

// the usage only names the register the shader reads, it says nothing about the content
constexpr FVertexElement SpriteElements[] = {
    {0, offsetof(FParticleSpriteVertex, Position), VET_Float3, VEU_Position, 0},
    {0, offsetof(FParticleSpriteVertex, OldPosition), VET_Float3, VEU_Normal, 0},
    {0, offsetof(FParticleSpriteVertex, Size), VET_Float3, VEU_Tangent, 0},
    {0, offsetof(FParticleSpriteVertex, Tex_U), VET_Float2, VEU_TextureCoordinate, 0},
    {0, offsetof(FParticleSpriteVertex, Rotation), VET_Float1, VEU_BlendWeight, 0},
    {0, offsetof(FParticleSpriteVertex, Color), VET_Float4, VEU_TextureCoordinate, 1},
};
// the second image is at 40, the blend and the corner at 48
constexpr FVertexElement SubUVElements[] = {
    SpriteElements[0], SpriteElements[1], SpriteElements[2], SpriteElements[3], SpriteElements[4],
    {0, 0x30, VET_Float4, VEU_TextureCoordinate, 3},
    {0, 0x40, VET_Float2, VEU_TextureCoordinate, 1},
    {0, 0x48, VET_Float4, VEU_TextureCoordinate, 2},
};
// made once for all factories of a kind and kept
template<INT Count>
static const FVertexDeclarationRHIRef& GetDeclaration(FVertexDeclarationRHIRef& declaration, const FVertexElement (&elements)[Count])
{
    if (!declaration)
        declaration = RHICreateVertexDeclaration(elements, Count);
    return declaration;
}
// 825df5b8, 825df618
void FParticleVertexFactory::InitRHI()
{
    static FVertexDeclarationRHIRef shared; // 82c0e688
    Declaration = GetDeclaration(shared, SpriteElements);
}
// 825dfd28, 825dfd88
void FParticleSubUVVertexFactory::InitRHI()
{
    static FVertexDeclarationRHIRef shared; // 82c0e6a8
    Declaration = GetDeclaration(shared, SubUVElements);
}
// 825e0040, 825e00a0
void FParticleBeamTrailVertexFactory::InitRHI()
{
    static FVertexDeclarationRHIRef shared; // 82c0e6c8
    Declaration = GetDeclaration(shared, SpriteElements);
}

// 825dfc80
void FParticleVertexFactoryShaderParameters::Bind(const FShaderParameterMap& map)
{
    CameraWorldPosition.Bind(map, TEXT("CameraWorldPosition"), 1);
    CameraRight.Bind(map, TEXT("CameraRight"), 1);
    CameraUp.Bind(map, TEXT("CameraUp"), 1);
    ScreenAlignment.Bind(map, TEXT("ScreenAlignment"), 1);
    LocalToWorld.Bind(map, TEXT("LocalToWorld"));
}
// 825e0810
void FParticleVertexFactoryShaderParameters::Serialize(FArchive& ar)
{
    ar << CameraWorldPosition << CameraRight << CameraUp << ScreenAlignment << LocalToWorld;
}

// an axis of the screen in the world, turned round. w is 1 for an axis without a length and stays when the length is 1.
static void GetScreenAxis(const FPlane& row, FLOAT (&axis)[4])
{
    const FLOAT squareSum = row.Y * row.Y + row.Z * row.Z + row.X * row.X;
    FLOAT scale = 1.f, w = row.W;
    if (squareSum != 1.f) {
        const UBOOL tiny = squareSum < SMALL_NUMBER;
        scale = tiny ? 0.f : static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(squareSum)));
        w = tiny ? 1.f : 0.f;
    }
    axis[0] = -(row.X * scale);
    axis[1] = -(row.Y * scale);
    axis[2] = -(row.Z * scale);
    axis[3] = -w;
}
// 825df800, 825e0288
void FParticleVertexFactoryShaderParameters::Set(FCommandContextRHI* context, FShader* vertexShader, const FVertexFactory* vertexFactory,
                                                 const FSceneView* view) const
{
    const auto& factory = *static_cast<const FParticleVertexFactory*>(vertexFactory);
    const FLOAT eye[4] = {view->ViewOrigin.X, view->ViewOrigin.Y, view->ViewOrigin.Z, 0.f};
    SetVertexShaderValue(context, vertexShader, CameraWorldPosition, eye);
    FLOAT right[4], up[4];
    if (factory.bLockAxis == 1) {
        const FVector &r = factory.LockRight, &u = factory.LockUp;
        right[0] = r.X, right[1] = r.Y, right[2] = r.Z, right[3] = 0.f;
        up[0] = u.X, up[1] = u.Y, up[2] = u.Z, up[3] = 0.f;
    } else {
        GetScreenAxis(view->InvViewProjectionMatrix.XPlane, up);
        GetScreenAxis(view->InvViewProjectionMatrix.YPlane, right);
    }
    SetVertexShaderValue(context, vertexShader, CameraRight, right);
    SetVertexShaderValue(context, vertexShader, CameraUp, up);
    const FLOAT alignment[4] = {static_cast<FLOAT>(factory.ScreenAlignment), 0.f, 0.f, 0.f};
    SetVertexShaderValue(context, vertexShader, ScreenAlignment, alignment);
}
// 825e0788
void FParticleVertexFactoryShaderParameters::SetLocalToWorld(FCommandContextRHI* context, FShader* vertexShader, const FMatrix& matrix,
                                                             const FMatrix&) const
{
    SetVertexShaderValue(context, vertexShader, LocalToWorld, &matrix.XPlane.X, 4);
}
