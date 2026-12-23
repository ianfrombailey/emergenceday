// the planes and the picture of what a view can see.
#include "UnMatrix.h"
#include "UnParticle.h"
#include <cmath>

// 825a58b0
UBOOL IntersectSphere(const FConvexVolume& volume, const FVector& point, FLOAT radius)
{
    const TArray<FPlane>& planes = volume.PermutedPlanes;
    for (INT i = 0; i < planes.Num(); i += 4)
        for (INT k = 0; k < 4; k++) {
            const FLOAT distance = point.X * (&planes(i).X)[k] + point.Y * (&planes(i + 1).X)[k] + point.Z * (&planes(i + 2).X)[k]
                - (&planes(i + 3).X)[k];
            if (distance > radius)
                return 0;
        }
    return 1;
}

// a plane whose inside has a value above zero, left out when it has no direction
static void AddClipPlane(FConvexVolume& volume, FLOAT x, FLOAT y, FLOAT z, FLOAT w)
{
    const FLOAT lengthSquared = x * x + y * y + z * z;
    if (!(lengthSquared > 1.e-10f))
        return;
    const FLOAT scale = static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(lengthSquared)));
    volume.Planes.AddItem(FPlane{{-(scale * x), -(scale * y), -(scale * z)}, scale * w});
}
// 825a59b8
void GetViewFrustumBounds(FConvexVolume& volume, const FMatrix& viewProjection, UBOOL useNearPlane)
{
    const FPlane& x = viewProjection.XPlane;
    const FPlane& y = viewProjection.YPlane;
    const FPlane& z = viewProjection.ZPlane;
    const FPlane& w = viewProjection.WPlane;
    volume = FConvexVolume();
    if (useNearPlane)
        AddClipPlane(volume, x.Z, y.Z, z.Z, w.Z);
    AddClipPlane(volume, x.W + x.X, y.W + y.X, z.W + z.X, w.W + w.X); // left
    AddClipPlane(volume, x.W - x.X, y.W - y.X, z.W - z.X, w.W - w.X); // right
    AddClipPlane(volume, x.W - x.Y, y.W - y.Y, z.W - z.Y, w.W - w.Y); // top
    AddClipPlane(volume, x.W + x.Y, y.W + y.Y, z.W + z.Y, w.W + w.Y); // bottom
    AddClipPlane(volume, x.W - x.Z, y.W - y.Z, z.W - z.Z, w.W - w.Z); // far
    volume.Init();
}

// 825a5ea0: the box a view can see, from the space of the screen into the world
void DrawFrustum(FPrimitiveDrawInterface* pdi, const FMatrix& worldToFrustum, const FLinearColor& color)
{
    constexpr BYTE depthPriority = 2;
    const FMatrix toWorld = MatrixInverse(worldToFrustum);
    FVector corners[2][2][2]; // by x, y and z
    for (INT zi = 0; zi < 2; zi++)
        for (INT yi = 0; yi < 2; yi++)
            for (INT xi = 0; xi < 2; xi++) {
                const FLOAT x = xi ? -1.f : 1.f, y = yi ? -1.f : 1.f, z = zi ? 0.f : 1.f;
                const auto along = [&](FLOAT FPlane::*part) {
                    return toWorld.YPlane.*part * y + toWorld.ZPlane.*part * z + toWorld.WPlane.*part + toWorld.XPlane.*part * x;
                };
                const FLOAT scale = 1.f / along(&FPlane::W);
                corners[xi][yi][zi] = MakeVector(along(static_cast<FLOAT FPlane::*>(&FPlane::X)) * scale,
                                                 along(static_cast<FLOAT FPlane::*>(&FPlane::Y)) * scale,
                                                 along(static_cast<FLOAT FPlane::*>(&FPlane::Z)) * scale);
            }
    // the four edges along z, then along y, then along x
    for (INT i = 0; i < 4; i++)
        pdi->DrawLine(corners[i & 1][i >> 1][0], corners[i & 1][i >> 1][1], color, depthPriority);
    for (INT i = 0; i < 4; i++)
        pdi->DrawLine(corners[i & 1][0][i >> 1], corners[i & 1][1][i >> 1], color, depthPriority);
    for (INT i = 0; i < 4; i++)
        pdi->DrawLine(corners[0][i & 1][i >> 1], corners[1][i & 1][i >> 1], color, depthPriority);
}
