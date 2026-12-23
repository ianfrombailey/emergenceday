// turns beams and trails into strips of vertices that face the eye.
#include "UnInterpCurve.h"
#include "UnMatrix.h"
#include "UnParticleRender.h"
#include <cmath>

static FVector GetEyePosition(const FSceneView* view)
{
    const FMatrix inverse = MatrixInverse(view->ViewMatrix);
    return {inverse.WPlane.X, inverse.WPlane.Y, inverse.WPlane.Z};
}
// across the strip and across the line of sight
static FVector GetAcross(const FVector& direction, const FVector& point, const FVector& eye)
{
    FVector across = Cross(direction, point - eye);
    NormalizeInPlace(across);
    return across;
}
// 823fc970
static FQuat MakeAxisQuat(const FVector& axis, FLOAT angle)
{
    const FLOAT sine = std::sin(angle * 0.5f);
    return {axis.X * sine, axis.Y * sine, axis.Z * sine, std::cos(angle * 0.5f)};
}

// writes the two vertices of a point of a strip, on both sides of it
struct FStripVertexWriter {
    const FBaseParticle& Particle;
    FLOAT Size;
    FParticleSpriteVertex* Out;

    void Add(const FVector& point, const FVector& oldPoint, const FVector& across, FLOAT taper, FLOAT u)
    {
        const FVector offset{Size * across.X * taper, Size * across.Y * taper, Size * across.Z * taper};
        AddVertex(point + offset, oldPoint, u, 0.f);
        AddVertex(point - offset, oldPoint, u, 1.f);
    }

private:
    void AddVertex(const FVector& position, const FVector& oldPosition, FLOAT u, FLOAT v)
    {
        Out->Position = position;
        Out->OldPosition = oldPosition;
        Out->Size = {Size, Size, Size};
        Out->Tex_U = u;
        Out->Tex_V = v;
        Out->Rotation = Particle.Rotation;
        Out->Color = Particle.Color;
        Out++;
    }
};

// the texture is repeated once for this length
static FLOAT GetTileCount(const FDynamicBeam2EmitterData& data, const FBeam2TypeDataPayload& beam)
{
    const FLOAT x = beam.TargetPoint.X - beam.SourcePoint.X, y = beam.TargetPoint.Y - beam.SourcePoint.Y,
                z = beam.TargetPoint.Z - beam.SourcePoint.Z;
    return std::sqrt(x * x + z * z + y * y) / data.TextureTileDistance;
}

// 8258c918: beams without noise, straight or through the points the type data worked out
void FParticleSystemSceneProxy::FillBeamVertices(FDynamicBeam2EmitterData& data, const FSceneView* view)
{
    const FVector eye = GetEyePosition(view);
    const INT sheets = data.Sheets ? data.Sheets : 1;
    const UBOOL interpolated = data.InterpolationPoints > 1;
    const UBOOL tiled = data.TextureTileDistance > KINDA_SMALL_NUMBER;
    FParticleSpriteVertex* vertices = data.VertexData;
    for (INT i = 0; i < data.ActiveParticles; i++) {
        const BYTE* memory = data.ParticleData + data.ParticleStride * i;
        const auto& particle = *reinterpret_cast<const FBaseParticle*>(memory);
        const auto& beam = *reinterpret_cast<const FBeam2TypeDataPayload*>(memory + data.Offsets.Beam);
        if (beam.TriangleCount == 0)
            continue;
        const auto* points = data.Offsets.InterpolatedPoints != -1
                                 ? reinterpret_cast<const FVector*>(memory + data.Offsets.InterpolatedPoints) : nullptr;
        const auto* tapers = data.Offsets.TaperValues != -1
                                 ? reinterpret_cast<const FLOAT*>(memory + data.Offsets.TaperValues) : nullptr;
        const auto getTaper = [&](INT point) { return data.TaperMethod != PEBTM_None ? tapers[point] : 1.f; };
        FStripVertexWriter writer{particle, particle.Size.X * data.Scale.X, vertices};

        FVector direction = beam.SourcePoint - (interpolated ? points[0] : particle.Location);
        NormalizeInPlace(direction);
        for (INT sheet = 0; sheet < sheets; sheet++) {
            // the sheets are turned around the beam, half a turn in all
            const FQuat turn = sheet ? MakeAxisQuat(direction, FLOAT(PI) / sheets * sheet) : FQuat{0.f, 0.f, 0.f, 1.f};
            const auto getSheetAcross = [&](const FVector& point) {
                const FVector across = GetAcross(direction, point, eye);
                return sheet ? RotateVector(turn, across) : across;
            };
            FVector across = getSheetAcross(beam.SourcePoint);
            writer.Add(beam.SourcePoint, beam.SourcePoint, across, getTaper(0), 0.f);
            if (!interpolated) {
                FLOAT u = tiled ? GetTileCount(data, beam) : 1.f;
                if (beam.TravelRatio > KINDA_SMALL_NUMBER)
                    u *= beam.TravelRatio;
                writer.Add(particle.Location, particle.OldLocation, across, getTaper(1), u);
                continue;
            }
            const FLOAT step = (tiled ? GetTileCount(data, beam) : 1.f) / data.InterpolationPoints;
            FLOAT u = 0.f;
            FVector previous = beam.SourcePoint;
            for (INT point = 0; point < beam.Steps; point++) {
                // the direction stays that of the first part, only the line of sight changes
                across = getSheetAcross(previous);
                u += step;
                writer.Add(points[point], points[point], across, getTaper(point + 1), u);
                previous = points[point];
            }
        }
        vertices = writer.Out;
    }
}

// the noise points of a beam: where they are now and where they go
struct FBeamNoise {
    const FDynamicBeam2EmitterData& Data;
    const FMatrix& LocalToWorld;
    FVector* Points;
    const FVector* NextPoints;
    const FLOAT* DeltaTime;

    // smooth noise moves its points at a fixed speed until they are close enough to snap
    void Move(INT index) const
    {
        if (!Data.bSmoothNoise_Enabled || Data.NoiseLockTime < 0.f)
            return;
        FVector& point = Points[index];
        const FVector& next = NextPoints[index];
        FVector way = next - point;
        NormalizeInPlace(way);
        const FVector moved{point.X + Data.NoiseSpeed.X * way.X * *DeltaTime, point.Y + Data.NoiseSpeed.Y * way.Y * *DeltaTime,
                            point.Z + Data.NoiseSpeed.Z * way.Z * *DeltaTime};
        const FLOAT radius = Data.NoiseLockRadius;
        const UBOOL arrived =
            std::fabs(moved.X - next.X) < radius && std::fabs(moved.Y - next.Y) < radius && std::fabs(moved.Z - next.Z) < radius;
        point = arrived ? next : moved;
    }
    FVector GetOffset(INT index) const { return TransformNormal(LocalToWorld, Points[index]) * Data.NoiseRangeScale; }
};

// 8258d5a0: each noise point is joined to the next by a curve of NoiseTessellation parts. with one part nothing is drawn.
void FParticleSystemSceneProxy::FillNoiseBeamVertices(FDynamicBeam2EmitterData& data, const FSceneView* view)
{
    if (data.InterpolationPoints > 0) {
        FillBeamVertices(data, view);
        return;
    }
    const FVector eye = GetEyePosition(view);
    const INT sheets = data.Sheets ? data.Sheets : 1;
    const INT targetNoise = data.NoiseFrequency ? data.NoiseFrequency : 1; // the point behind the last one belongs to the target
    const INT parts = data.NoiseTessellation ? data.NoiseTessellation : 1;
    const FLOAT step = 1.f / (data.NoiseFrequency * parts);
    const FLOAT alphaStep = 1.f / parts;
    const FLOAT tangentScale = (1.f - data.NoiseTension) * 0.5f;
    FParticleSpriteVertex* vertices = data.VertexData;
    for (INT i = 0; i < data.ActiveParticles; i++) {
        BYTE* memory = data.ParticleData + data.ParticleStride * i;
        const auto& particle = *reinterpret_cast<const FBaseParticle*>(memory);
        const auto& beam = *reinterpret_cast<const FBeam2TypeDataPayload*>(memory + data.Offsets.Beam);
        if (beam.TriangleCount == 0 || data.Offsets.TargetNoisePoints == -1 || parts <= 1)
            continue;
        const auto getFloats = [&](INT offset) { return offset != -1 ? reinterpret_cast<const FLOAT*>(memory + offset) : nullptr; };
        const FLOAT* tapers = getFloats(data.Offsets.TaperValues);
        const auto getTaper = [&](INT point) { return data.TaperMethod != PEBTM_None ? tapers[point] : 1.f; };
        const FBeamNoise noise{data, LocalToWorld, reinterpret_cast<FVector*>(memory + data.Offsets.TargetNoisePoints),
                               reinterpret_cast<const FVector*>(getFloats(data.Offsets.NextNoisePoints)),
                               getFloats(data.Offsets.NoiseDeltaTime)};
        const UBOOL locked = (beam.LockAndNoisePoints & BEAM_Locked) != 0;
        const FVector beamStep = beam.Direction * beam.StepSize;
        const FLOAT targetStrength = data.bUseTarget ? beam.TargetStrength : data.NoiseTangentStrength;
        FStripVertexWriter writer{particle, particle.Size.X * data.Scale.X, vertices};

        // not set back for the next sheet, that one starts with the tangent the last one ended with
        FVector tangent = data.bUseSource ? beam.SourceTangent : FVector{WorldToLocal.XPlane.X, WorldToLocal.XPlane.Y, WorldToLocal.XPlane.Z};
        NormalizeInPlace(tangent);
        tangent = tangent * (data.bUseSource ? beam.SourceStrength : data.NoiseTangentStrength);
        for (INT sheet = 0; sheet < sheets; sheet++) {
            const auto getSheetAcross = [&](const FVector& direction, const FVector& point) {
                const FVector across = GetAcross(direction, point, eye);
                return sheet ? RotateVector(MakeAxisQuat(direction, FLOAT(PI) / sheets * sheet), across) : across;
            };
            FVector current = beam.SourcePoint;
            FVector base = beam.SourcePoint; // on the straight line of the beam
            FVector lastBase = base + beamStep;
            noise.Move(0);
            FVector direction = current - (noise.GetOffset(0) + lastBase);
            NormalizeInPlace(direction);
            writer.Add(current, current, getSheetAcross(direction, current), getTaper(0), 0.f);

            FLOAT u = step;
            const auto addCurve = [&](const FVector& target, const FVector& targetTangent, INT firstTaper) {
                FVector previous = current;
                for (INT part = 0; part < parts; part++) {
                    const FLOAT alpha = (part + 1) * alphaStep;
                    const FVector point{CubicInterp(current.X, tangent.X, target.X, targetTangent.X, alpha),
                                        CubicInterp(current.Y, tangent.Y, target.Y, targetTangent.Y, alpha),
                                        CubicInterp(current.Z, tangent.Z, target.Z, targetTangent.Z, alpha)};
                    FVector way = previous - point;
                    NormalizeInPlace(way);
                    writer.Add(point, point, getSheetAcross(way, previous), getTaper(firstTaper + part), u);
                    u += step;
                    previous = point;
                }
            };
            for (INT n = 0; n < beam.Steps; n++) {
                base = base + beamStep;
                lastBase = base;
                noise.Move(n);
                const FVector point = noise.GetOffset(n) + base;
                FVector nextTangent;
                if (!locked || n + 1 != beam.Steps) {
                    noise.Move(n + 1);
                    nextTangent = (noise.GetOffset(n + 1) + (base + beamStep) - current) * tangentScale;
                } else {
                    if (data.bTargetNoise)
                        noise.Move(targetNoise);
                    nextTangent = beam.TargetTangent;
                }
                NormalizeInPlace(nextTangent);
                nextTangent = nextTangent * targetStrength;
                addCurve(point, nextTangent, n * parts);
                current = point;
                tangent = nextTangent;
            }
            if (!locked)
                continue;
            FVector target = beam.TargetPoint;
            if (data.bTargetNoise) {
                noise.Move(targetNoise);
                target = noise.GetOffset(targetNoise) + target;
            }
            FVector targetTangent = data.bUseTarget ? beam.TargetTangent : (lastBase + beamStep - current) * tangentScale;
            NormalizeInPlace(targetTangent);
            addCurve(target, targetTangent * targetStrength, beam.Steps * parts);
        }
        vertices = writer.Out;
    }
}

// a point the curve of a trail goes through
struct FTrailPoint {
    FVector Position;
    FVector Tangent;
    FColor Color;
};
// 823fc6f0
static FVector GetCurvePoint(const FTrailPoint& from, const FTrailPoint& to, FLOAT alpha)
{
    return {CubicInterp(from.Position.X, from.Tangent.X, to.Position.X, to.Tangent.X, alpha),
            CubicInterp(from.Position.Y, from.Tangent.Y, to.Position.Y, to.Tangent.Y, alpha),
            CubicInterp(from.Position.Z, from.Tangent.Z, to.Position.Z, to.Tangent.Z, alpha)};
}
// rounded to bytes before and after, as in the original
static FLinearColor GetCurveColor(const FTrailPoint& from, const FTrailPoint& to, FLOAT alpha)
{
    const FLinearColor a = MakeLinearColor(from.Color), b = MakeLinearColor(to.Color);
    return MakeLinearColor(MakeColor({(b.R - a.R) * alpha + a.R, (b.G - a.G) * alpha + a.G, (b.B - a.B) * alpha + a.B,
                                      (b.A - a.A) * alpha + a.A}));
}
static void AddTrailVertices(FParticleSpriteVertex*& out, const FVector& point, const FVector& offset, FLOAT size, FLOAT u,
                             FLOAT rotation, const FLinearColor& color)
{
    for (INT side = 0; side < 2; side++, out++) {
        out->Position = side ? point - offset : point + offset;
        out->OldPosition = point;
        out->Size = {size, size, size};
        out->Tex_U = u;
        out->Tex_V = side ? 1.f : 0.f;
        out->Rotation = rotation;
        out->Color = color;
    }
}

// 8258f4f8: from the source to the newest particle and on to the oldest, each part in TessellationFactor steps
void FParticleSystemSceneProxy::FillTrailVertices(FDynamicTrail2EmitterData& data, const FSceneView* view)
{
    constexpr FLOAT minAcross = 1e-4f;
    const FMatrix inverse = MatrixInverse(view->ViewMatrix);
    const FVector eye{inverse.WPlane.X, inverse.WPlane.Y, inverse.WPlane.Z};
    FVector forward{inverse.ZPlane.X, inverse.ZPlane.Y, inverse.ZPlane.Z};
    NormalizeInPlace(forward);
    const INT parts = data.TessellationFactor ? data.TessellationFactor : 1;
    const INT sheets = data.Sheets ? data.Sheets : 1;
    const FLOAT step = 1.f / (parts * data.ActiveParticles + 1);
    const FMatrix& world = data.SceneProxy->LocalToWorld;
    FVector sourceTangent{world.XPlane.X, world.XPlane.Y, world.XPlane.Z};
    NormalizeInPlace(sourceTangent);
    FParticleSpriteVertex* vertices = data.VertexData;

    const auto getParticle = [&data](INT slot) {
        return reinterpret_cast<const FBaseParticle*>(data.ParticleData + slot * data.ParticleStride);
    };
    const auto getPayload = [&data](const FBaseParticle* particle) {
        return reinterpret_cast<const FTrail2TypeDataPayload*>(reinterpret_cast<const BYTE*>(particle) + data.Offsets.Trail);
    };
    const auto getPoint = [&](const FBaseParticle* particle) {
        return FTrailPoint{particle->Location, getPayload(particle)->Tangent * data.TessellationStrength, MakeColor(particle->Color)};
    };
    for (INT i = 0; i < data.ActiveParticles; i++) {
        const FBaseParticle* start = getParticle(data.ParticleIndices[i]);
        if (getPayload(start)->GetPlace() != TRAIL_Start)
            continue;
        FVector direction{};
        for (INT sheet = 0; sheet < sheets; sheet++) {
            // turned around the last direction of the sheet before
            const FQuat turn = sheet ? MakeAxisQuat(direction, FLOAT(PI) / sheets * sheet) : FQuat{0.f, 0.f, 0.f, 1.f};
            const auto getAcross = [&](const FVector& point) {
                const FVector flat = GetAcross(direction, point, eye);
                const FVector across = sheet ? RotateVector(turn, flat) : flat;
                const bool alongSight = std::fabs(across.X) < minAcross && std::fabs(across.Y) < minAcross && std::fabs(across.Z) < minAcross;
                return alongSight ? forward : across;
            };
            const FBaseParticle* particle = start;
            const FTrail2TypeDataPayload* payload = getPayload(particle);
            FTrailPoint to = getPoint(particle);
            FTrailPoint from{data.LastSourcePosition(payload->TrailIndex), sourceTangent * data.TessellationStrength, to.Color};
            FLOAT size = particle->Size.X * data.Scale.X;
            FVector point = GetCurvePoint(from, to, 1.f);
            direction = from.Position - point;
            NormalizeInPlace(direction);
            FLOAT u = 0.f;
            // only the first sheet has vertices at the source, as in the original
            if (sheet == 0) {
                AddTrailVertices(vertices, from.Position, getAcross(from.Position) * size, size, u, particle->Rotation,
                                 MakeLinearColor(from.Color));
                u = step;
            }
            AddTrailVertices(vertices, point, getAcross(point) * size, size, u, particle->Rotation, GetCurveColor(from, to, 1.f));
            u += step;
            while (payload->GetPlace() != TRAIL_End && (payload->GetPlace() != TRAIL_Start || payload->GetNext() != TRAIL_NoParticle)) {
                particle = getParticle(payload->GetNext());
                payload = getPayload(particle);
                from = to;
                to = getPoint(particle);
                size = particle->Size.X * data.Scale.X;
                FVector last = from.Position;
                for (INT part = 1; part <= parts; part++) {
                    const FLOAT alpha = part * (1.f / parts);
                    point = GetCurvePoint(from, to, alpha);
                    direction = last - point;
                    NormalizeInPlace(direction);
                    AddTrailVertices(vertices, point, getAcross(point) * size, size, u, particle->Rotation, GetCurveColor(from, to, alpha));
                    u += step;
                    last = point;
                }
            }
        }
    }
}
