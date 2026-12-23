// turns the copied particles into vertices and indices. four corners for each particle, two triangles.
#include "UnParticleRender.h"

// the corners of a sprite in the order of its vertices
static const INT CornerU[4] = {0, 0, 1, 1};
static const INT CornerV[4] = {0, 1, 1, 0};

// how many particles are drawn when the material or the emitter limits them
static INT GetDrawCount(const FDynamicSpriteEmitterDataBase& data)
{
    return data.MaxDrawCount >= 0 && data.MaxDrawCount < data.ActiveParticles ? data.MaxDrawCount : data.ActiveParticles;
}
static const FBaseParticle& GetOrderedParticle(const FDynamicSpriteEmitterDataBase& data, const TArray<FParticleOrder>* order, INT i)
{
    const INT index = order ? (*order)(i).ParticleIndex : i;
    return *reinterpret_cast<const FBaseParticle*>(data.ParticleData + data.ParticleIndices[index] * data.ParticleStride);
}
static FVector GetDrawnSize(const FDynamicSpriteEmitterDataBase& data, const FBaseParticle& particle)
{
    const FLOAT x = particle.Size.X * data.Scale.X;
    // squares take the width for both sides
    const FLOAT y = data.ScreenAlignment == PSA_Square ? x : particle.Size.Y * data.Scale.Y;
    return {x, y, particle.Size.Z * data.Scale.Z};
}
static void FillVertex(FParticleSpriteVertex& vertex, const FBaseParticle& particle, const FVector& size)
{
    vertex.Position = particle.Location;
    vertex.OldPosition = particle.OldLocation;
    vertex.Size = size;
    vertex.Rotation = particle.Rotation;
    vertex.Color = particle.Color;
}
static WORD* FillQuadIndices(WORD* indices, INT quad)
{
    static const WORD corners[6] = {0, 2, 3, 0, 1, 2};
    for (WORD corner : corners)
        *indices++ = static_cast<WORD>(quad * 4 + corner);
    return indices;
}

// 82588f00
UBOOL FDynamicSpriteEmitterData::FillVertices(FParticleSpriteVertex* vertices, WORD* indices, const TArray<FParticleOrder>* order) const
{
    const INT count = GetDrawCount(*this);
    for (INT i = 0; i < count; i++) {
        const FBaseParticle& particle = GetOrderedParticle(*this, order, i);
        const FVector size = GetDrawnSize(*this, particle);
        for (INT corner = 0; corner < 4; corner++, vertices++) {
            FillVertex(*vertices, particle, size);
            vertices->Tex_U = CornerU[corner];
            vertices->Tex_V = CornerV[corner];
        }
        if (indices)
            indices = FillQuadIndices(indices, i);
    }
    return 1;
}

// 82589258
UBOOL FDynamicSubUVEmitterData::FillVertices(FParticleSpriteSubUVVertex* vertices, WORD* indices, const TArray<FParticleOrder>* order) const
{
    // Direct holds the corner and the size of the part to show, the other two the images to blend
    struct FPayload {
        FLOAT Interp;
        FLOAT ImageH, ImageV;
        FLOAT Image2H, Image2V;
    };
    const FLOAT stepU = 1.f / SubImages_Horizontal;
    const FLOAT stepV = 1.f / SubImages_Vertical;
    const INT count = GetDrawCount(*this);
    for (INT i = 0; i < count; i++) {
        const FBaseParticle& particle = GetOrderedParticle(*this, order, i);
        const auto& payload = *reinterpret_cast<const FPayload*>(reinterpret_cast<const BYTE*>(&particle) + SubUVDataOffset);
        const FVector size = GetDrawnSize(*this, particle);
        for (INT corner = 0; corner < 4; corner++, vertices++) {
            const INT u = CornerU[corner], v = CornerV[corner];
            FillVertex(*vertices, particle, size);
            vertices->Interp = payload.Interp;
            if (bDirectUV) {
                vertices->Tex_U = (u ? payload.Image2H + payload.ImageH : payload.ImageH) * stepU;
                vertices->Tex_V = (v ? payload.Image2V + payload.ImageV : payload.ImageV) * stepV;
                vertices->Tex_U2 = vertices->Tex_U;
                vertices->Tex_V2 = vertices->Tex_V;
            } else {
                vertices->Tex_U = (appTrunc(payload.ImageH) + u) * stepU;
                vertices->Tex_V = (appTrunc(payload.ImageV) + v) * stepV;
                vertices->Tex_U2 = (appTrunc(payload.Image2H) + u) * stepU;
                vertices->Tex_V2 = (appTrunc(payload.Image2V) + v) * stepV;
            }
            vertices->SizeU = u;
            vertices->SizeV = v;
        }
        if (indices)
            indices = FillQuadIndices(indices, i);
    }
    return 1;
}
