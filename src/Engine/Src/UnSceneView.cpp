// the point a picture of the scene is taken from.
#include <cmath>

#include "UnMatrix.h"
#include "UnParticleRender.h"

void GetViewFrustumBounds(FConvexVolume& volume, const FMatrix& viewProjection, UBOOL useNearPlane); // 825a59b8

// 825453f0
FSceneView::FSceneView(const FSceneViewFamily* family, FSceneViewStateInterface* state, FSynchronizedActorVisibilityHistory* visibility,
    AActor* viewActor, const UPostProcessChain* chain, const FPostProcessSettings* settings, FViewElementDrawer* drawer, FLOAT x, FLOAT y,
    FLOAT sizeX, FLOAT sizeY, const FMatrix& view, const FMatrix& projection, const FLinearColor& background, const FLinearColor& overlay,
    const FLinearColor& colorScale, const TArray<const FPrimitiveSceneInfo*>& hidden)
    : Family(family), ViewActor(viewActor), ViewMatrix(view), ProjectionMatrix(projection), ViewProjectionMatrix(view * projection),
      InvViewProjectionMatrix(MatrixInverse(projection) * MatrixInverse(view)), SizeX(sizeX), SizeY(sizeY), RenderTargetX(-1),
      RenderTargetY(-1), State(static_cast<const FSceneViewState*>(state)), ActorVisibilityHistory(visibility), PostProcessChain(chain),
      PostProcessSettings(settings), Drawer(drawer), X(x), Y(y), BackgroundColor(background), OverlayColor(overlay), ColorScale(colorScale),
      HiddenPrimitives(hidden)
{
    GetViewFrustumBounds(ViewFrustum, ViewProjectionMatrix, 0);

    const FMatrix& m = ViewProjectionMatrix;
    const FLOAT squared = m.YPlane.Z * m.YPlane.Z + m.XPlane.Z * m.XPlane.Z + m.ZPlane.Z * m.ZPlane.Z;
    bHasNearClippingPlane = squared > 1.e-10f;
    if (bHasNearClippingPlane) {
        const FLOAT scale = 1.f / std::sqrt(squared);
        static_cast<FVector&>(NearClippingPlane) = MakeVector(-(m.XPlane.Z * scale), -(m.YPlane.Z * scale), -(m.ZPlane.Z * scale));
        NearClippingPlane.W = m.WPlane.Z * scale;
    }
    const FMatrix& p = ProjectionMatrix;
    NearClippingDistance = std::fabs(p.ZPlane.Z) > 1.e-5f ? -(p.WPlane.Z / p.ZPlane.Z) : 0.f;

    const FMatrix inverseView = MatrixInverse(ViewMatrix);
    if (p.WPlane.W >= 1.f) {
        // without perspective only the direction matters
        ViewOrigin = SafeNormal(MatrixRow(inverseView, 2) * -1.f);
        ViewOriginW = 0.f;
    } else {
        ViewOrigin = MatrixRow(inverseView, 3);
        ViewOriginW = 1.f;
    }

    const FLOAT inverseOffset = 1.f / -p.WPlane.Z, range = 1.f - p.ZPlane.Z;
    InvDeviceZToWorldZ[0] = -(-p.WPlane.Z / range);
    InvDeviceZToWorldZ[1] = range;
    InvDeviceZToWorldZ[2] = inverseOffset;
    InvDeviceZToWorldZ[3] = inverseOffset * range;
}

FSceneViewFamilyContext::~FSceneViewFamilyContext()
{
    for (INT i = 0; i < Views.Num(); i++)
        delete Views(i);
}
