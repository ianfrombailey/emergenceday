// how a light looks at the sphere that throws a shadow.
#include "UnScenePrivate.h"
#include "UnShaderShadow.h"
#include "UnSceneCapture.h"
#include "UnSkelControl.h"

#include <cmath>

// depth from 0 at minZ to 1 at maxZ after the division by w, which is the dot product with wAxis
static FMatrix MakeShadowProjectionMatrix(FLOAT minZ, FLOAT maxZ, const FPlane& wAxis)
{
    const FLOAT maxW = wAxis.Z * maxZ + wAxis.W;
    const FLOAT range = maxZ - minZ;
    FMatrix m;
    m.XPlane = {{1.f, 0.f, 0.f}, wAxis.X};
    m.YPlane = {{0.f, 1.f, 0.f}, wAxis.Y};
    m.ZPlane = {{0.f, 0.f, maxW / range}, wAxis.Z};
    m.WPlane = {{0.f, 0.f, -(maxW * minZ / range)}, wAxis.W};
    return m;
}

// 825bb2d0: faceDirection and wAxis are in the space of worldToLight, minLightZ and maxLightZ are the ends of the light
static void InitProjectedShadow(FProjectedShadowInitializer& initializer, const FMatrix& worldToLight, const FVector& faceDirection, const FPlane& subject,
                                const FPlane& wAxis, FLOAT minLightZ, FLOAT maxLightZ, UBOOL bDirectionalLight)
{
    initializer.bDirectionalLight = bDirectionalLight != 0;
    FVector xAxis, yAxis;
    FindAxesAcross(faceDirection, xAxis, yAxis);
    const FMatrix worldToFace =
        worldToLight * MakeBasisVectorMatrix(MakeVector(-xAxis.X, -xAxis.Y, -xAxis.Z), yAxis, SafeNormal(faceDirection), MakeVector(0.f, 0.f, 0.f));

    const FLOAT maxSubjectZ = worldToFace.YPlane.Z * subject.Y + worldToFace.ZPlane.Z * subject.Z + worldToFace.XPlane.Z * subject.X + worldToFace.WPlane.Z + subject.W;
    const FLOAT nearSubjectZ = maxSubjectZ - subject.W * 2.f;
    const FLOAT minSubjectZ = nearSubjectZ - minLightZ >= 0.f ? nearSubjectZ : minLightZ;
    initializer.PreSubjectMatrix = worldToFace * MakeShadowProjectionMatrix(minLightZ, maxSubjectZ, wAxis);
    initializer.SubjectMatrix = worldToFace * MakeShadowProjectionMatrix(minSubjectZ, maxSubjectZ, wAxis);
    initializer.PostSubjectMatrix = worldToFace * MakeShadowProjectionMatrix(minSubjectZ, maxLightZ, wAxis);

    // the depth of the point of the sphere that is farthest from the light
    const FMatrix lightToWorld = MatrixInverse(worldToLight);
    const FVector& d = faceDirection;
    const FVector farthest = {
        subject.X + subject.W * (lightToWorld.XPlane.X * d.X + lightToWorld.ZPlane.X * d.Z + lightToWorld.YPlane.X * d.Y),
        subject.Y + subject.W * (lightToWorld.YPlane.Y * d.Y + lightToWorld.XPlane.Y * d.X + lightToWorld.ZPlane.Y * d.Z),
        subject.Z + subject.W * (lightToWorld.YPlane.Z * d.Y + lightToWorld.XPlane.Z * d.X + lightToWorld.ZPlane.Z * d.Z)};
    initializer.MaxSubjectDepth = TransformPoint(initializer.SubjectMatrix, farthest).Z;
}

// the direction becomes the x axis, and what lies across it is divided by the size
static FMatrix MakeLightMatrix(const FVector& origin, const FVector& direction, FLOAT size)
{
    FMatrix translation = MatrixIdentity;
    translation.WPlane = {{-origin.X, -origin.Y, -origin.Z}, 1.f};
    // 82190e40: the inverse of a rotation is its transpose
    const FMatrix rotation = MakeRotationMatrix(VectorRotation(direction));
    FMatrix inverse = MatrixIdentity;
    inverse.XPlane = {{rotation.XPlane.X, rotation.YPlane.X, rotation.ZPlane.X}, 0.f};
    inverse.YPlane = {{rotation.XPlane.Y, rotation.YPlane.Y, rotation.ZPlane.Y}, 0.f};
    inverse.ZPlane = {{rotation.XPlane.Z, rotation.YPlane.Z, rotation.ZPlane.Z}, 0.f};
    FMatrix scale = MatrixIdentity;
    scale.YPlane.Y = scale.ZPlane.Z = 1.f / size;
    return translation * inverse * scale;
}

// 82514c20
UBOOL FDirectionalLightSceneInfo::GetProjectedShadowInitializer(const FPlane& subject, FProjectedShadowInitializer& initializer) const
{
    const FVector direction = SafeNormal(MakeVector(WorldToLight.XPlane.Z, WorldToLight.YPlane.Z, WorldToLight.ZPlane.Z));
    InitProjectedShadow(initializer, MakeLightMatrix(subject, direction, subject.W), MakeVector(1.f, 0.f, 0.f), subject, {{0.f, 0.f, 0.f}, 1.f}, -262144.f,
                        262144.f, 1);
    return 1;
}

// 8253bb58
UBOOL FPointLightSceneInfo::GetProjectedShadowInitializer(const FPlane& subject, FProjectedShadowInitializer& initializer) const
{
    const FVector offset = MakeVector(subject.X - Origin.X, subject.Y - Origin.Y, subject.Z - Origin.Z);
    const FLOAT distance = std::sqrt(offset.X * offset.X + (offset.Y * offset.Y + offset.Z * offset.Z));
    // the light must be outside of the sphere, and see it under less than 90 degrees
    if (distance <= subject.W)
        return 0;
    const FLOAT size = subject.W * static_cast<FLOAT>(1.0 / std::sqrt((distance - subject.W) * (subject.W + distance)));
    if (size > 1.f)
        return 0;
    InitProjectedShadow(initializer, MakeLightMatrix(Origin, offset * (1.f / distance), size), MakeVector(1.f, 0.f, 0.f), subject, {{0.f, 0.f, 1.f}, 0.f}, 0.1f,
                        Radius, 0);
    return 1;
}
