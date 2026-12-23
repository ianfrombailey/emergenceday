// the material expressions that read textures or make texture coordinates.
#include "UnMaterialCompiler.h"
#include "UnWorld.h"

namespace {
// an input, or texture coordinate set 0 when nothing is connected
INT CompileCoordinates(const FExpressionInput& input, FMaterialCompiler* compiler)
{
    return input.Expression ? CompileInput(input, compiler) : compiler->TextureCoordinate(0);
}

INT CompileUnpackMin(const UTexture* texture, FMaterialCompiler* compiler)
{
    const FLOAT* min = texture->UnpackMin;
    return compiler->Constant4(min[0], min[1], min[2], min[3]);
}

INT CompileUnpackScale(const UTexture* texture, FMaterialCompiler* compiler)
{
    const FLOAT *min = texture->UnpackMin, *max = texture->UnpackMax;
    return compiler->Constant4(max[0] - min[0], max[1] - min[1], max[2] - min[2], max[3] - min[3]);
}

// reads the texture and brings the values back into the range it was packed from
INT CompileUnpackedSample(const UTexture* texture, INT textureCode, const FExpressionInput& coordinates, FMaterialCompiler* compiler)
{
    const INT uv = CompileCoordinates(coordinates, compiler);
    const INT sample = compiler->TextureSample(textureCode, uv);
    const INT scale = CompileUnpackScale(texture, compiler);
    const INT min = CompileUnpackMin(texture, compiler);
    const INT scaled = compiler->Mul(sample, scale);
    return compiler->Add(scaled, min);
}

INT MissingTexture(const FString& desc, FMaterialCompiler* compiler)
{
    if (desc.Len() > 0)
        return compiler->Errorf(TEXT("%s> Missing input texture"), *desc);
    return compiler->Errorf(TEXT("TextureSample> Missing input texture"));
}
}

// 824b4e10
INT UMaterialExpressionTextureSample::Compile(FMaterialCompiler* compiler)
{
    if (!Texture)
        Texture = GWorld->GetWorldInfo()->DefaultTexture;
    if (!Texture)
        return MissingTexture(Desc, compiler);
    const INT texture = compiler->Texture(Texture);
    return CompileUnpackedSample(Texture, texture, Coordinates, compiler);
}

// 824b5070
INT UMaterialExpressionTextureSampleParameter::Compile(FMaterialCompiler* compiler)
{
    if (!Texture || !TextureIsValid(Texture))
        return CompilerError(compiler, GetRequirements());
    const INT name = ParameterName.Index;
    if (name <= 0 || name >= FName::Names.Num() || !FName::Names(name))
        return UMaterialExpressionTextureSample::Compile(compiler);
    const INT texture = compiler->TextureParameter(ParameterName, Texture);
    return CompileUnpackedSample(Texture, texture, Coordinates, compiler);
}

// 824b52e8
UBOOL UMaterialExpressionTextureSampleParameter2D::TextureIsValid(UTexture* texture) const
{
    return texture && (texture->Class == UTexture2D::StaticClass() || texture->IsA(UTextureRenderTarget2D::StaticClass()));
}

// 824b54b0
UBOOL UMaterialExpressionTextureSampleParameterCube::TextureIsValid(UTexture* texture) const
{
    return texture && (texture->Class == UTextureCube::StaticClass() || texture->IsA(UTextureRenderTargetCube::StaticClass()));
}

// 824b5678
UBOOL UMaterialExpressionTextureSampleParameterMovie::TextureIsValid(UTexture* texture) const
{
    return texture && texture->Class == UTextureMovie::StaticClass();
}

// 824b56d0: a flip book has no code of its own here, the result is always -1
INT UMaterialExpressionFlipBookSample::Compile(FMaterialCompiler* compiler)
{
    if (!Texture)
        return MissingTexture(Desc, compiler);
    if (!Texture->IsA(UTextureFlipBook::StaticClass()))
        return compiler->Errorf(TEXT("FlipBookSample> Texture is not a FlipBook"));
    return -1;
}

// 824b7d40: two pictures of the sheet, blended by the third coordinate set
INT UMaterialExpressionParticleSubUV::Compile(FMaterialCompiler* compiler)
{
    if (!Texture)
        return compiler->Errorf(TEXT("Missing ParticleSubUV input texture"));
    const INT textureA = compiler->Texture(Texture);
    const INT textureB = compiler->Texture(Texture);
    const INT blendSet = compiler->TextureCoordinate(2);
    const INT blend = compiler->ComponentMask(blendSet, 1, 0, 0, 0);

    const auto sample = [&](INT texture, DWORD set) {
        const INT min = CompileUnpackMin(Texture, compiler);
        const INT scale = CompileUnpackScale(Texture, compiler);
        const INT uv = compiler->TextureCoordinate(set);
        const INT color = compiler->TextureSample(texture, uv);
        const INT scaled = compiler->Mul(color, scale);
        return compiler->Add(scaled, min);
    };
    const INT second = sample(textureB, 1);
    const INT first = sample(textureA, 0);
    return compiler->Lerp(first, second, blend);
}

// 824b8018: the mesh emitter gives the place of the picture in two parameters
INT UMaterialExpressionMeshSubUV::Compile(FMaterialCompiler* compiler)
{
    if (!Texture)
        return compiler->Errorf(TEXT("%s missing texture"), *GetCaption());
    const INT texture = compiler->Texture(Texture);
    const INT min = CompileUnpackMin(Texture, compiler);
    const INT unpackScale = CompileUnpackScale(Texture, compiler);
    INT offset = compiler->VectorParameter(FName(TEXT("TextureOffsetParameter")), FLinearColor{0.f, 0.f, 0.f, 1.f});
    offset = compiler->ComponentMask(offset, 1, 1, 0, 0);
    INT scale = compiler->VectorParameter(FName(TEXT("TextureScaleParameter")), FLinearColor{1.f, 1.f, 1.f, 1.f});
    scale = compiler->ComponentMask(scale, 1, 1, 0, 0);
    INT uv = CompileCoordinates(Coordinates, compiler);
    uv = compiler->Mul(uv, scale);
    uv = compiler->Add(uv, offset);
    const INT sample = compiler->TextureSample(texture, uv);
    const INT scaled = compiler->Mul(sample, unpackScale);
    return compiler->Add(scaled, min);
}

// 824b60e0
INT UMaterialExpressionTextureCoordinate::Compile(FMaterialCompiler* compiler)
{
    const INT tiling = compiler->Constant(Tiling);
    const INT uv = compiler->TextureCoordinate(CoordinateIndex);
    return compiler->Mul(uv, tiling);
}

namespace {
INT CompileTime(const FExpressionInput& time, FMaterialCompiler* compiler)
{
    return time.Expression ? CompileInput(time, compiler) : compiler->GameTime();
}
}

// 824b6520
INT UMaterialExpressionPanner::Compile(FMaterialCompiler* compiler)
{
    const auto offset = [&](FLOAT speed) {
        const INT speedCode = compiler->Constant(speed);
        const INT time = CompileTime(Time, compiler);
        const INT distance = compiler->Mul(time, speedCode);
        return compiler->PeriodicHint(distance);
    };
    const INT x = offset(SpeedX);
    const INT y = offset(SpeedY);
    const INT uv = CompileCoordinates(Coordinate, compiler);
    const INT xy = compiler->AppendVector(x, y);
    return compiler->Add(xy, uv);
}

// 824b66f8: turns the first two components around the center, a third one stays as it is
INT UMaterialExpressionRotator::Compile(FMaterialCompiler* compiler)
{
    const auto angle = [&] {
        const INT speed = compiler->Constant(Speed);
        const INT time = CompileTime(Time, compiler);
        return compiler->Mul(time, speed);
    };
    const INT cosine = compiler->Cosine(angle());
    const INT sine = compiler->Sine(angle());
    const INT minusOne = compiler->Constant(-1.f);
    const INT minusSine = compiler->Mul(minusOne, sine);
    const INT rowX = compiler->AppendVector(cosine, minusSine);
    const INT rowY = compiler->AppendVector(sine, cosine);
    const INT origin = compiler->Constant2(CenterX, CenterY);
    const INT uv = CompileCoordinates(Coordinate, compiler);

    const auto turn = [&](INT row, UBOOL bMask) {
        const INT xy = bMask ? compiler->ComponentMask(uv, 1, 1, 0, 0) : uv;
        const INT fromOrigin = compiler->Sub(xy, origin);
        return compiler->Dot(row, fromOrigin);
    };
    // the masked code is also made for two components, where nothing reads it
    INT x = turn(rowX, 1);
    INT y = turn(rowY, 1);
    if (compiler->GetType(uv) == MCT_Float3) {
        const INT z = compiler->ComponentMask(uv, 0, 0, 1, 0);
        const INT turned = compiler->AppendVector(x, y);
        const INT xy = compiler->Add(turned, origin);
        return compiler->AppendVector(xy, z);
    }
    x = turn(rowX, 0);
    y = turn(rowY, 0);
    const INT turned = compiler->AppendVector(x, y);
    return compiler->Add(turned, origin);
}

// 824b6d20
INT UMaterialExpressionBumpOffset::Compile(FMaterialCompiler* compiler)
{
    if (!Height.Expression)
        return compiler->Errorf(TEXT("Missing Height input"));
    const INT uv = CompileCoordinates(Coordinate, compiler);
    const INT plane = compiler->Constant(-(ReferencePlane * HeightRatio));
    INT height = CompileInput(Height, compiler);
    height = compiler->ForceCast(height, MCT_Float1);
    const INT ratio = compiler->Constant(HeightRatio);
    const INT scaled = compiler->Mul(ratio, height);
    const INT distance = compiler->Add(scaled, plane);
    const INT camera = compiler->CameraVector();
    const INT direction = compiler->ComponentMask(camera, 1, 1, 0, 0);
    const INT offset = compiler->Mul(direction, distance);
    return compiler->Add(offset, uv);
}

// 824b7218: fades into the color behind it where the depths are closer than the bias
INT UMaterialExpressionDepthBiasBlend::Compile(FMaterialCompiler* compiler)
{
    if (!Texture)
        Texture = GWorld->GetWorldInfo()->DefaultTexture;
    if (!Texture)
        return MissingTexture(Desc, compiler);
    const INT texture = compiler->Texture(Texture);
    const INT color = CompileUnpackedSample(Texture, texture, Coordinates, compiler);
    const INT destColor = compiler->DestColor();
    const INT pixelDepth = compiler->PixelDepth(bNormalize);
    const INT destDepth = compiler->DestDepth(bNormalize);
    const INT zero = compiler->Constant(0.f);
    const INT one = compiler->Constant(1.f);
    INT bias = one;
    if (Bias.Expression) {
        const INT input = CompileInput(Bias, compiler);
        bias = compiler->Sub(one, input);
    }
    const INT scale = compiler->Constant(BiasScale);
    bias = compiler->Mul(bias, scale);
    const INT biasedDepth = compiler->Sub(destDepth, bias);
    const INT distance = compiler->Sub(destDepth, pixelDepth);
    INT alpha = compiler->Div(distance, bias);
    alpha = compiler->Clamp(alpha, zero, one);
    const INT blended = compiler->Lerp(destColor, color, alpha);
    const INT hidden = compiler->If(destDepth, pixelDepth, blended, blended, destColor);
    return compiler->If(pixelDepth, biasedDepth, hidden, hidden, color);
}
