// the upright cylinder that most actors collide with.
#include <algorithm>
#include <cmath>

#include "UnAnim.h"
#include "UnClass.h"
#include "UnComponentReattach.h"
#include "UnNavigation.h"
#include "UnParticle.h"
#include "UnParticleRender.h"
#include "UnScript.h"
#include "UnWorld.h"

namespace {

constexpr QWORD SHOW_Collision = QWORD(1) << 34;
constexpr FColor Red{0, 0, 255, 255};
constexpr INT CylinderSides = 16;

struct FCylinderSceneProxy final : FPrimitiveSceneProxy {
    // 823ffd90
    explicit FCylinderSceneProxy(const UCylinderComponent* component)
        : FPrimitiveSceneProxy(component), bShouldCollide(component->CollideActors && (!component->Owner || component->Owner->bCollideActors)),
          Origin(component->LocalToWorld.WPlane), Radius(component->CollisionRadius), HalfHeight(component->CollisionHeight),
          Color(GEngine->C_ScaleBoxHi)
    {
        Box.Min = component->Bounds.Origin - component->Bounds.BoxExtent;
        Box.Max = component->Bounds.Origin + component->Bounds.BoxExtent;
        Box.IsValid = 1;
    }
    // 823ffef0
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override
    {
        DrawWireBox(pdi, Box, Red, SDPG_World);
        DrawWireCylinder(pdi, Origin, MakeVector(1.f, 0.f, 0.f), MakeVector(0.f, 1.f, 0.f), MakeVector(0.f, 0.f, 1.f), Color, Radius,
                         HalfHeight, CylinderSides, SDPG_World);
    }
    // 823fffc0
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override
    {
        FPrimitiveViewRelevance relevance;
        relevance.bDynamicRelevance = IsShown(view) && (view->Family->ShowFlags & SHOW_Collision) && bShouldCollide;
        relevance.bWorldDPG = 1;
        return relevance;
    }
    // 82400060
    DWORD GetMemoryFootprint() const override { return sizeof(*this) + Owners.Num() * sizeof(AActor*); }

private:
    UBOOL bShouldCollide; // 0x28
    FBox Box{};           // 0x2c
    FVector Origin;       // 0x48
    FLOAT Radius;         // 0x54
    FLOAT HalfHeight;     // 0x58
    FColor Color;         // 0x5c
};

} // namespace

// 823ffd30
FPrimitiveSceneProxy* UCylinderComponent::CreateSceneProxy() { return new FCylinderSceneProxy(this); }

// 82400070: the sphere is made of the extent of the call before
void UCylinderComponent::UpdateBounds()
{
    const FLOAT sphereRadius = Size(Bounds.BoxExtent);
    Bounds.Origin = LocalToWorld.WPlane;
    Bounds.BoxExtent = MakeVector(CollisionRadius, CollisionRadius, CollisionHeight);
    Bounds.SphereRadius = sphereRadius;
}

// 82400118
UBOOL UCylinderComponent::PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags)
{
    const FVector center = LocalToWorld.WPlane;
    const FVector delta = location - center;
    const FLOAT height = CollisionHeight + extent.Z;
    const FLOAT radius = CollisionRadius + extent.X;
    if (!Owner || !(delta.Z * delta.Z < height * height) || !(delta.X * delta.X + delta.Y * delta.Y < radius * radius))
        return 1;

    result.Actor = Owner;
    result.Normal = SafeNormal(delta);
    if (result.Normal.Z < -0.5f || result.Normal.Z > 0.5f)
        result.Location = MakeVector(location.X, location.Y, center.Z - extent.Z);
    else
        result.Location = center - SafeNormal2D(result.Normal) * extent.X + MakeVector(0.f, 0.f, location.Z);
    return 0;
}

// 82400370
UBOOL UCylinderComponent::LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags)
{
    result.Time = 1.f;
    result.Normal = MakeVector(0.f, 0.f, 1.f);
    if (!Owner)
        return 1;

    const FVector center = LocalToWorld.WPlane;
    const FLOAT radius = extent.X + CollisionRadius;
    const FLOAT radiusY = extent.Y + CollisionRadius;
    const FLOAT height = extent.Z + CollisionHeight;
    const FLOAT top = center.Z + height, bottom = center.Z - height;
    const auto missesRange = [](FLOAT a, FLOAT b, FLOAT low, FLOAT high) { return (a > high && b > high) || (a < low && b < low); };
    if (missesRange(start.X, end.X, center.X - radius, center.X + radius) ||
        missesRange(start.Y, end.Y, center.Y - radiusY, center.Y + radiusY) || missesRange(start.Z, end.Z, bottom, top))
        return 1;

    // the part of the line between the two caps
    FLOAT enterTime = 0.f, leaveTime = 1.f;
    const FLOAT deltaZ = end.Z - start.Z;
    if (start.Z > top && end.Z < top) {
        const FLOAT time = (top - start.Z) / deltaZ;
        if (time > enterTime) {
            enterTime = time;
            result.Normal = MakeVector(0.f, 0.f, 1.f);
        }
    } else if (start.Z < top && end.Z > top) {
        leaveTime = std::min(leaveTime, (top - start.Z) / deltaZ);
    }
    if (start.Z < bottom && end.Z > bottom) {
        const FLOAT time = (bottom - start.Z) / deltaZ;
        if (time > enterTime) {
            enterTime = time;
            result.Normal = MakeVector(0.f, 0.f, -1.f);
        }
    } else if (start.Z > bottom && end.Z < bottom) {
        leaveTime = std::min(leaveTime, (bottom - start.Z) / deltaZ);
    }
    if (enterTime >= leaveTime)
        return 1;

    // where it crosses the circle
    const FLOAT kx = start.X - center.X, ky = start.Y - center.Y;
    const FLOAT vx = end.X - start.X, vy = end.Y - start.Y;
    const FLOAT a = vx * vx + vy * vy;
    const FLOAT b = 2.f * (vx * kx + vy * ky);
    const FLOAT c = kx * kx + ky * ky - radius * radius;
    const FLOAT discriminant = b * b - 4.f * a * c;

    if (c < 1.f && start.Z > bottom && start.Z < top) {
        // it starts inside, that only counts when it goes further in
        if (!(vx * kx + vy * ky < -0.1f))
            return 1;
        result.Time = 0.f;
        result.Location = start;
        result.Normal = SafeNormal(MakeVector(kx, ky, 0.f));
        result.Actor = Owner;
        result.Component = this;
        result.Material = nullptr;
        return 0;
    }
    if (discriminant < 0.f)
        return 1;
    if (a < 1e-8f) {
        if (c > 0.f)
            return 1;
    } else {
        const FLOAT root = std::sqrt(discriminant);
        const FLOAT scale = 0.5f / a;
        leaveTime = std::min(leaveTime, (root - b) * scale);
        const FLOAT time = -(root + b) * scale;
        if (time > enterTime) {
            enterTime = time;
            result.Normal = NormalizeOrKeep(MakeVector(kx + vx * time, ky + vy * time, 0.f));
        }
        if (enterTime >= leaveTime)
            return 1;
    }
    result.Time = std::clamp(enterTime - 0.001f, 0.f, 1.f);
    result.Location = start + (end - start) * result.Time;
    result.Actor = Owner;
    result.Component = this;
    return 0;
}

// 82400970
void UCylinderComponent::execSetSize(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newHeight);
    P_GET_FLOAT(newRadius);
    P_FINISH;
    SetSize(newHeight, newRadius);
}
