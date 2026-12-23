// lines, points and triangles that are collected and drawn together.
#include "UnBatchedElements.h"
#include "UnParticle.h"
#include "UnShaderGlobal.h"

#include "UnSceneRenderTargets.h"

#include <algorithm>
#include <cmath>

constexpr INT MaxBatchVertices = 0x64000 / 0x30;
constexpr INT MaxBatchIndices = 0x64000 / 4;

FLinearColor MakeLinearColor(const FColor& color); // 8238a2c0

// 8238a598: as the values are, with no gamma
static FColor QuantizeColor(const FLinearColor& color)
{
    const auto quantize = [](FLOAT value) -> BYTE {
        const FLOAT scaled = value * 255.f;
        return scaled >= 255.f ? 255 : scaled > 0.f ? static_cast<BYTE>(scaled) : 0;
    };
    FColor result;
    result.R = quantize(color.R);
    result.G = quantize(color.G);
    result.B = quantize(color.B);
    result.A = quantize(color.A);
    return result;
}
static FBatchedVertex MakeVertex(const FVector& position, FLOAT u, FLOAT v, const FLinearColor& color, INT hitProxyId)
{
    FBatchedVertex vertex;
    vertex.Position[0] = position.X;
    vertex.Position[1] = position.Y;
    vertex.Position[2] = position.Z;
    vertex.Position[3] = 1.f;
    vertex.TextureCoordinate = {u, v};
    vertex.Color = color;
    vertex.HitProxyColor.A = 0;
    vertex.HitProxyColor.R = static_cast<BYTE>(hitProxyId >> 16);
    vertex.HitProxyColor.G = static_cast<BYTE>(hitProxyId >> 8);
    vertex.HitProxyColor.B = static_cast<BYTE>(hitProxyId);
    return vertex;
}

// 8254c4e8
void FBatchedElements::AddLine(const FVector& start, const FVector& end, const FLinearColor& color, INT hitProxyId)
{
    const FLinearColor opaque{color.R, color.G, color.B, 1.f};
    LineVertices.AddItem(MakeVertex(start, 0.f, 0.f, opaque, hitProxyId));
    LineVertices.AddItem(MakeVertex(end, 0.f, 0.f, opaque, hitProxyId));
}

// 8254c6e0
void FBatchedElements::AddPoint(const FVector& position, FLOAT size, const FLinearColor& color, INT hitProxyId)
{
    Points.AddItem({position, size, MakeColor({color.R, color.G, color.B, 1.f}), hitProxyId});
}
// 8254cb88
void FBatchedElements::AddSprite(const FVector& position, FLOAT sizeX, FLOAT sizeY, FTexture* texture, const FLinearColor& color, INT hitProxyId)
{
    Sprites.AddItem({position, sizeX, sizeY, texture, QuantizeColor(color), hitProxyId});
}

// 8254c7b8
INT FBatchedElements::AddVertex(const FLOAT (&position)[4], const FVector2D& textureCoordinate, const FLinearColor& color, INT hitProxyId)
{
    FBatchedVertex vertex = MakeVertex(FVector{position[0], position[1], position[2]}, textureCoordinate.X, textureCoordinate.Y, color, hitProxyId);
    vertex.Position[3] = position[3];
    return MeshVertices.AddItem(vertex);
}

// 8254c890
void FBatchedElements::AddTriangle(INT a, INT b, INT c, FTexture* texture, EBlendMode blendMode)
{
    // an element with the same look takes it when its indices can reach the vertices
    FMeshElement* element = nullptr;
    for (INT i = 0; i < MeshElements.Num() && !element; i++) {
        FMeshElement& other = MeshElements(i);
        const auto fits = [&](INT vertex) { return vertex >= other.MinVertex && vertex - other.MinVertex < MaxBatchVertices; };
        if (other.Texture == texture && other.BlendMode == blendMode && other.Indices.Num() + 3 < MaxBatchIndices && fits(a) && fits(b) && fits(c))
            element = &other;
    }
    if (!element) {
        // the vertices of a triangle have to lie close together
        if (std::abs(a - b) >= MaxBatchVertices || std::abs(a - c) >= MaxBatchVertices)
            return;
        element = &MeshElements(MeshElements.AddItem({std::min({a, b, c}), a, {}, texture, blendMode}));
    }
    element->Indices.AddItem(a - element->MinVertex);
    element->Indices.AddItem(b - element->MinVertex);
    element->Indices.AddItem(c - element->MinVertex);
    element->MaxVertex = std::max({element->MaxVertex, a, b, c});
}

class FSimpleElementVertexShader final : public FShader {
    DECLARE_SHADER_TYPE(FSimpleElementVertexShader)
    // 8254c450
    explicit FSimpleElementVertexShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
    {
        TransformParameter.Bind(initializer.ParameterMap, TEXT("Transform"));
    }

    FShaderParameter TransformParameter; // 0x50

    void Serialize(FArchive& ar) override
    {
        FShader::Serialize(ar);
        ar << TransformParameter;
    }
};
class FSimpleElementPixelShader final : public FShader {
    DECLARE_SHADER_TYPE(FSimpleElementPixelShader)
    // 8254c070
    explicit FSimpleElementPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
    {
        TextureParameter.Bind(initializer.ParameterMap, TEXT("Texture"));
        GammaParameter.Bind(initializer.ParameterMap, TEXT("Gamma"));
        ColorExpBiasParameter.Bind(initializer.ParameterMap, TEXT("SceneColorBiasFactor"), 1);
    }

    FShaderParameter TextureParameter;      // 0x50
    FShaderParameter GammaParameter;        // 0x54
    FShaderParameter ColorExpBiasParameter; // 0x58, the factor that undoes the bias of the target

    void Serialize(FArchive& ar) override
    {
        FShader::Serialize(ar);
        ar << TextureParameter << GammaParameter << ColorExpBiasParameter;
    }
    // 8254c140
    void SetParameters(FCommandContextRHI* context, FTexture* texture, FLOAT gamma, EBlendMode blendMode)
    {
        SetTextureParameter(context, GetPixelShader(), TextureParameter, texture);
        SetPixelShaderValue(context, GammaParameter, gamma);
        // modulated colours are factors already
        SetPixelShaderValue(context, ColorExpBiasParameter, blendMode != BLEND_Modulate ? std::pow(2.f, static_cast<FLOAT>(GCurrentColorExpBias)) : 1.f);
    }
};
class FSimpleElementHitProxyPixelShader final : public FShader {
    DECLARE_SHADER_TYPE(FSimpleElementHitProxyPixelShader)
    // 825e0970
    explicit FSimpleElementHitProxyPixelShader(const FCompiledShaderInitializer& initializer) : FShader(initializer)
    {
        TextureParameter.Bind(initializer.ParameterMap, TEXT("Texture"));
    }

    FShaderParameter TextureParameter; // 0x50

    void Serialize(FArchive& ar) override
    {
        FShader::Serialize(ar);
        ar << TextureParameter;
    }
    // 8254c3c8
    void SetParameters(FCommandContextRHI* context, FTexture* texture) { SetTextureParameter(context, GetPixelShader(), TextureParameter, texture); }
};
IMPLEMENT_SHADER_TYPE(, FSimpleElementVertexShader, "FSimpleElementVertexShader", 0)               // 82c0d920
IMPLEMENT_SHADER_TYPE(, FSimpleElementPixelShader, "FSimpleElementPixelShader", 0x153)             // 82c0d870
IMPLEMENT_SHADER_TYPE(, FSimpleElementHitProxyPixelShader, "FSimpleElementHitProxyPixelShader", 0) // 82c0d8c8
template<class T>
static T* GetShader()
{
    return static_cast<T*>(GetGlobalShaderMap(SP_XBOXD3D)->FindRef(&T::StaticType).Reference);
}

using FMaskedBlendState = TStaticBlendState<BO_Add, BF_One, BF_Zero, BO_Add, BF_One, BF_Zero, CF_GreaterEqual, 128>;                      // 8254e160, 8254e3b8
using FTranslucentBlendState = TStaticBlendState<BO_Add, BF_SourceAlpha, BF_InverseSourceAlpha, BO_Add, BF_Zero, BF_One>;                 // 8254e228, 8254e468
using FAdditiveBlendState = TStaticBlendState<BO_Add, BF_One, BF_One, BO_Add, BF_Zero, BF_One>;                                           // 8254e520
using FModulateBlendState = TStaticBlendState<BO_Add, BF_DestColor, BF_Zero, BO_Add, BF_Zero, BF_One>;                                    // 8254e5d0
using FHitProxyBlendState = TStaticBlendState<BO_Add, BF_One, BF_Zero, BO_Add, BF_One, BF_Zero, CF_GreaterEqual, 1>;                      // 8254e2f0, 8254e680

// 8254cc40
static void SetBlendMode(FCommandContextRHI* context, EBlendMode blendMode)
{
    switch (blendMode) {
    case BLEND_Opaque: RHISetBlendState(context, TStaticBlendState<>::GetRHI()); break;
    case BLEND_Masked: RHISetBlendState(context, FMaskedBlendState::GetRHI()); break;
    case BLEND_Translucent: RHISetBlendState(context, FTranslucentBlendState::GetRHI()); break;
    case BLEND_Additive: RHISetBlendState(context, FAdditiveBlendState::GetRHI()); break;
    case BLEND_Modulate: RHISetBlendState(context, FModulateBlendState::GetRHI()); break;
    default: break;
    }
}
// 8254ce70
static void SetHitTestingBlendMode(FCommandContextRHI* context, EBlendMode blendMode)
{
    switch (blendMode) {
    case BLEND_Opaque: RHISetBlendState(context, TStaticBlendState<>::GetRHI()); break;
    case BLEND_Masked: RHISetBlendState(context, FMaskedBlendState::GetRHI()); break;
    case BLEND_Translucent:
    case BLEND_Additive:
    case BLEND_Modulate: RHISetBlendState(context, FHitProxyBlendState::GetRHI()); break;
    default: break;
    }
}

FRHIVertexDeclaration* GetSimpleElementVertexDeclaration()
{
    static FVertexDeclarationRHIRef declaration; // 82bc1064
    if (!declaration) {
        // 8254be50
        const FVertexElement elements[] = {
            {0, 0x00, VET_Float4, VEU_Position, 0},
            {0, 0x10, VET_Float2, VEU_TextureCoordinate, 0},
            {0, 0x18, VET_Float4, VEU_Color, 0},
            {0, 0x28, VET_Color, VEU_Color, 1},
        };
        declaration = RHICreateVertexDeclaration(elements, 4);
    }
    return declaration;
}
static const FBoundShaderStateRHIRef& GetBoundShaderState(FShader* vertexShader, UBOOL hitTesting)
{
    static FBoundShaderStateRHIRef states[2];    // 82c0d978, 82c0d980
    FBoundShaderStateRHIRef& state = states[hitTesting != 0];
    if (!state) {
        const DWORD strides[MaxVertexElementCount] = {sizeof(FBatchedVertex)};
        FShader* const pixelShader = hitTesting ? static_cast<FShader*>(GetShader<FSimpleElementHitProxyPixelShader>()) : GetShader<FSimpleElementPixelShader>();
        state = RHICreateBoundShaderState(GetSimpleElementVertexDeclaration(), strides, vertexShader->GetVertexShader(), pixelShader->GetPixelShader());
    }
    return state;
}

// a square around a point, x and y reach from the middle to the right and the bottom
static void DrawSquare(FCommandContextRHI* context, const FVector& middle, const FVector& x, const FVector& y, FColor color, INT hitProxyId)
{
    const FBatchedVertex vertices[4] = {
        MakeVertex(middle - x - y, 0.f, 0.f, MakeLinearColor(color), hitProxyId),
        MakeVertex(middle - x + y, 0.f, 1.f, MakeLinearColor(color), hitProxyId),
        MakeVertex(middle + x + y, 1.f, 1.f, MakeLinearColor(color), hitProxyId),
        MakeVertex(middle + x - y, 1.f, 0.f, MakeLinearColor(color), hitProxyId),
    };
    RHIDrawPrimitiveUP(context, PT_TriangleFan, 2, vertices, sizeof(FBatchedVertex));
}

// 8254cfa0
UBOOL FBatchedElements::Draw(FCommandContextRHI* context, const FMatrix& transform, DWORD viewSizeX, DWORD viewSizeY, UBOOL hitTesting, FLOAT gamma) const
{
    if (!LineVertices.Num() && !Points.Num() && !Sprites.Num() && !MeshElements.Num() && !QuadElements.Num())
        return 0;

    const FMatrix inverse = MatrixInverse(transform);
    const FVector right = TransformNormal(inverse, FVector{1.f, 0.f, 0.f});
    const FVector up = TransformNormal(inverse, FVector{0.f, 1.f, 0.f});
    const FVector cameraX = SafeNormal(right);
    const FVector cameraY = SafeNormal(up);

    auto* const vertexShader = GetShader<FSimpleElementVertexShader>();
    const FBoundShaderStateRHIRef& boundState = GetBoundShaderState(vertexShader, hitTesting);
    const auto setTexture = [&](FTexture* texture, EBlendMode blendMode) {
        if (hitTesting)
            GetShader<FSimpleElementHitProxyPixelShader>()->SetParameters(context, texture);
        else
            GetShader<FSimpleElementPixelShader>()->SetParameters(context, texture, gamma, blendMode);
    };
    const auto setBlend = [&](EBlendMode blendMode) { hitTesting ? SetHitTestingBlendMode(context, blendMode) : SetBlendMode(context, blendMode); };

    RHISetRasterizerState(context, TStaticRasterizerState<>::GetRHI());
    RHISetBlendState(context, TStaticBlendState<>::GetRHI());
    SetVertexShaderValue(context, vertexShader, vertexShader->TransformParameter, &transform.XPlane.X, 4);

    if (LineVertices.Num() || Points.Num()) {
        setTexture(GBlackTexture, BLEND_Opaque);
        RHISetBoundShaderState(context, boundState);
        const INT numVertices = LineVertices.Num() / 2 * 2;
        for (INT first = 0; first < numVertices;) {
            const INT lines = std::min(numVertices - first, MaxBatchVertices & ~1) / 2;
            RHIDrawPrimitiveUP(context, PT_LineList, lines, &LineVertices(first), sizeof(FBatchedVertex));
            first += lines * 2;
        }
        for (INT i = 0; i < Points.Num(); i++) {
            // the distance undoes the perspective
            const FPoint& point = Points(i);
            const FVector& p = point.Position;
            const FLOAT w = transform.ZPlane.W * p.Z + p.Y * transform.YPlane.W + p.X * transform.XPlane.W + transform.WPlane.W;
            const FVector x = right * point.Size * (1.f / static_cast<FLOAT>(viewSizeX)) * w;
            const FVector y = up * -point.Size * (1.f / static_cast<FLOAT>(viewSizeY)) * w;
            DrawSquare(context, p, x, y, point.Color, point.HitProxyId);
        }
    }
    for (INT i = 0; i < Sprites.Num(); i++) {
        const FSprite& sprite = Sprites(i);
        setTexture(sprite.Texture, BLEND_Masked);
        RHISetBoundShaderState(context, boundState);
        RHISetBlendState(context, FMaskedBlendState::GetRHI());
        DrawSquare(context, sprite.Position, cameraX * sprite.SizeX, cameraY * -sprite.SizeY, sprite.Color, sprite.HitProxyId);
    }
    for (INT i = 0; i < MeshElements.Num(); i++) {
        const FMeshElement& element = MeshElements(i);
        setTexture(element.Texture, element.BlendMode);
        setBlend(element.BlendMode);
        RHISetBoundShaderState(context, boundState);
        RHIDrawIndexedPrimitiveUP(context, PT_TriangleList, 0, element.MaxVertex - element.MinVertex + 1, element.Indices.Num() / 3, element.Indices.GetData(),
                                  sizeof(INT), &MeshVertices(element.MinVertex), sizeof(FBatchedVertex));
    }
    for (INT i = 0; i < QuadElements.Num(); i++) {
        const FQuadElement& element = QuadElements(i);
        setTexture(element.Texture, element.BlendMode);
        setBlend(element.BlendMode);
        RHISetBoundShaderState(context, boundState);
        RHIDrawPrimitiveUP(context, PT_QuadList, element.Vertices.Num() / 4, element.Vertices.GetData(), sizeof(FBatchedVertex));
    }
    return 1;
}
