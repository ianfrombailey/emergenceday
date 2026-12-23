// particle modules: starting in or on a cylinder or a sphere.
#include "UnParticle.h"
#include "EngineEnums.h"
#include <cmath>

static FLOAT ClampTo(FLOAT value, FLOAT limit)
{
    if (value < -limit)
        return -limit;
    return value < limit ? value : limit;
}

FLOAT PickSide(FLOAT random, UBOOL positive, UBOOL negative)
{
    if (positive)
        return negative ? random * 2.f - 1.f : random;
    return negative ? -random : 0.f;
}
// 824d3ce0
void UParticleModuleLocationPrimitiveBase::DetermineUnitDirection(FEmitterInstance*, FVector& direction)
{
    const FLOAT x = DistributionRand();
    const FLOAT y = DistributionRand();
    const FLOAT z = DistributionRand();
    direction.X = PickSide(x, Positive_X, Negative_X);
    direction.Y = PickSide(y, Positive_Y, Negative_Y);
    direction.Z = PickSide(z, Positive_Z, Negative_Z);
}

FVector PlaceParticle(FEmitterInstance* owner, UBOOL localSpace, FBaseParticle& particle, const FVector& start,
                      const FVector& offset)
{
    FVector location = start + offset;
    if (!localSpace)
        location = TransformNormal(owner->Component->LocalToWorld, location);
    particle.Location = particle.Location + location;
    return location - start;
}
static UBOOL UsesLocalSpace(FEmitterInstance* owner)
{
    return owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule->bUseLocalSpace;
}

FVector GetCylinderOffset(const FCylinderAxes& axes, FVector direction, FLOAT radius, FLOAT halfHeight, UBOOL surfaceOnly)
{
    FVector round = direction;
    NormalizeInPlace(round);
    const FLOAT a = Axis(direction, axes.Radial0), b = Axis(direction, axes.Radial1);
    const FLOAT length = std::sqrt(a * a + b * b);
    const FLOAT scale = length < 1e-8f ? 0.f : 1.f / length;
    Axis(round, axes.Radial0) = a * scale;
    Axis(round, axes.Radial1) = b * scale;

    FVector offset{};
    Axis(offset, axes.Height) = Axis(direction, axes.Height) * halfHeight;
    // the caps are filled, the side is not
    const UBOOL onSide = surfaceOnly && std::fabs(Axis(offset, axes.Height)) != halfHeight;
    FVector& across = onSide ? round : direction;
    for (INT axis : {axes.Radial0, axes.Radial1})
        Axis(offset, axis) = ClampTo(Axis(across, axis) * radius, std::fabs(Axis(round, axis)) * radius);
    Axis(offset, axes.Height) = ClampTo(Axis(offset, axes.Height), halfHeight);
    return offset;
}

// 824d3ed8
void UParticleModuleLocationPrimitiveCylinder::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    const FCylinderAxes axes(HeightAxis);
    const FVector start = GetValue(StartLocation, owner->EmitterTime, owner->Component);
    FVector direction;
    DetermineUnitDirection(owner, direction);
    const FLOAT radius = GetValue(StartRadius, owner->EmitterTime, owner->Component);
    const FLOAT halfHeight = GetValue(StartHeight, owner->EmitterTime, owner->Component) * 0.5f;
    const FVector offset = GetCylinderOffset(axes, direction, radius, halfHeight, SurfaceOnly);
    FVector way = PlaceParticle(owner, UsesLocalSpace(owner), particle, start, offset);
    if (Velocity) {
        if (RadialVelocity)
            Axis(way, axes.Height) = 0.f;
        AddStartVelocity(particle, way * GetValue(VelocityScale, owner->EmitterTime, owner->Component));
    }
}
// 824d48a8
void UParticleModuleLocationPrimitiveCylinder::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    const UBOOL localSpace = UsesLocalSpace(owner);
    const UParticleModuleLocationPrimitiveCylinder* low = Cast<UParticleModuleLocationPrimitiveCylinder>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    const FCylinderAxes axes(HeightAxis);
    const FVector start = BlendedValue(StartLocation, low->StartLocation, owner->EmitterTime, owner->Component, multiplier);
    FVector direction;
    DetermineUnitDirection(owner, direction);
    const FLOAT radius = BlendedValue(StartRadius, low->StartRadius, owner->EmitterTime, owner->Component, multiplier);
    const FLOAT height = GetValue(StartHeight, owner->EmitterTime, owner->Component) * 0.5f;
    const FLOAT lowHeight = GetValue(low->StartHeight, owner->EmitterTime, owner->Component) * 0.5f;
    const FVector offset = GetCylinderOffset(axes, direction, radius, BlendLOD(height, lowHeight, multiplier), SurfaceOnly);
    FVector way = PlaceParticle(owner, localSpace, particle, start, offset);
    if (Velocity) {
        if (RadialVelocity)
            Axis(way, axes.Height) = 0.f;
        AddStartVelocity(particle, way * BlendedValue(VelocityScale, low->VelocityScale, owner->EmitterTime, owner->Component, multiplier));
    }
}

// the middle of the start locations, as far as the kind of the distribution has one
static FVector GetPreviewStart(FEmitterInstance* owner, const FRawDistributionVector& location)
{
    if (UDistributionVectorConstant* constant = Cast<UDistributionVectorConstant>(location.Distribution))
        return constant->Constant;
    if (UDistributionVectorUniform* uniform = Cast<UDistributionVectorUniform>(location.Distribution))
        return (uniform->GetMaxValue() + uniform->GetMinValue()) * 0.5f;
    if (Cast<UDistributionVectorConstantCurve>(location.Distribution))
        return GetValue(location, 0.f, owner->Component);
    return FVector{};
}

// 824d5350
void UParticleModuleLocationPrimitiveCylinder::Render3DPreview(FEmitterInstance* owner, FPrimitiveDrawInterface* pdi)
{
    DrawWireStar(pdi, GetOrigin(owner->Component), 10.f, ModuleEditorColor, 1);
    const FVector start = GetPreviewStart(owner, StartLocation);
    DrawWireStar(pdi, start, 10.f, ModuleEditorColor, 1);
    const FLOAT radius = GetValue(StartRadius, owner->EmitterTime, owner->Component);
    const FLOAT height = GetValue(StartHeight, owner->EmitterTime, owner->Component);
    const FCylinderAxes axes(HeightAxis);
    FVector x{}, y{}, z{};
    Axis(x, axes.Radial0) = 1.f;
    Axis(y, axes.Radial1) = 1.f;
    Axis(z, axes.Height) = 1.f;
    DrawWireCylinder(pdi, start, x, y, z, ModuleEditorColor, radius, height * 0.5f, 16, 1);
}

static FVector GetSphereOffset(const UParticleModuleLocationPrimitiveSphere& module, FVector direction, FLOAT radius)
{
    FVector round = direction;
    NormalizeInPlace(round);
    if (module.SurfaceOnly)
        NormalizeInPlace(direction);
    const FVector offset = direction * radius;
    FVector out{};
    if (module.Positive_X || module.Negative_X)
        out.X = ClampTo(offset.X, std::fabs(round.X) * radius);
    if (module.Positive_Y || module.Negative_Y)
        out.Y = ClampTo(offset.Y, std::fabs(round.Y) * radius);
    if (module.Positive_Z || module.Negative_Z)
        out.Z = ClampTo(offset.Z, std::fabs(round.Z) * radius);
    return out;
}

// 824d5768
void UParticleModuleLocationPrimitiveSphere::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    const FVector start = GetValue(StartLocation, owner->EmitterTime, owner->Component);
    FVector direction;
    DetermineUnitDirection(owner, direction);
    const FVector offset = GetSphereOffset(*this, direction, GetValue(StartRadius, owner->EmitterTime, owner->Component));
    const FVector way = PlaceParticle(owner, UsesLocalSpace(owner), particle, start, offset);
    if (Velocity)
        AddStartVelocity(particle, way * GetValue(VelocityScale, owner->EmitterTime, owner->Component));
}
// 824d5ad0: the radius of the lower level is not looked at, both values come from this module
void UParticleModuleLocationPrimitiveSphere::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    const UBOOL localSpace = UsesLocalSpace(owner);
    const UParticleModuleLocationPrimitiveSphere* low = Cast<UParticleModuleLocationPrimitiveSphere>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    const FVector start = BlendedValue(StartLocation, low->StartLocation, owner->EmitterTime, owner->Component, multiplier);
    FVector direction;
    DetermineUnitDirection(owner, direction);
    const FLOAT radius = BlendedValue(StartRadius, StartRadius, owner->EmitterTime, owner->Component, multiplier);
    const FVector offset = GetSphereOffset(*this, direction, radius);
    const FVector way = PlaceParticle(owner, localSpace, particle, start, offset);
    if (Velocity)
        AddStartVelocity(particle, way * BlendedValue(VelocityScale, low->VelocityScale, owner->EmitterTime, owner->Component, multiplier));
}
// 824d5f10
void UParticleModuleLocationPrimitiveSphere::Render3DPreview(FEmitterInstance* owner, FPrimitiveDrawInterface* pdi)
{
    DrawWireStar(pdi, GetOrigin(owner->Component), 10.f, ModuleEditorColor, 1);
    const FVector start = GetPreviewStart(owner, StartLocation);
    DrawWireStar(pdi, start, 10.f, ModuleEditorColor, 1);
    const FLOAT radius = GetValue(StartRadius, owner->EmitterTime, owner->Component);
    const FMatrix& m = owner->Component->LocalToWorld;
    const FVector x = MakeVector(m.XPlane.X, m.XPlane.Y, m.XPlane.Z);
    const FVector y = MakeVector(m.YPlane.X, m.YPlane.Y, m.YPlane.Z);
    const FVector z = MakeVector(m.ZPlane.X, m.ZPlane.Y, m.ZPlane.Z);
    DrawWireCircle(pdi, start, x, y, ModuleEditorColor, radius, 32, 1);
    DrawWireCircle(pdi, start, x, z, ModuleEditorColor, radius, 32, 1);
    DrawWireCircle(pdi, start, y, z, ModuleEditorColor, radius, 32, 1);
}
