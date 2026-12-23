// the component that draws loose lines, and the debug shapes of actors made of them.
#include "UnLineBatch.h"
#include "UnClass.h"
#include "UnMath.h"
#include "UnParticleRender.h"
#include "UnScript.h"
#include "UnSkelControl.h"
#include "UnWorld.h"
#include <cmath>

constexpr BYTE LINES_DepthPriority = SDPG_World;
constexpr INT MIN_ShapeSegments = 4;
constexpr INT FULL_Turn = 65536;
constexpr INT QUARTER_Turn = 16384;
constexpr FLOAT MIN_ConeAngle = 1e-4f;
constexpr FLOAT MAX_ConeAngle = 3.1414926f;
constexpr DOUBLE CONE_FullTurn = 6.2831853071795862;

namespace {

struct FLineBatchSceneProxy final : FPrimitiveSceneProxy {
    // 82440ee0
    explicit FLineBatchSceneProxy(ULineBatchComponent* component) : FPrimitiveSceneProxy(component), Lines(GetBatchedLines(component))
    {
        ViewRelevance.bDynamicRelevance = 1;
        for (INT i = 0; i < Lines.Num(); i++) {
            switch (Lines(i).DepthPriorityGroup) {
            case SDPG_UnrealEdBackground: ViewRelevance.bUnrealEdBackgroundDPG = 1; break;
            case SDPG_World: ViewRelevance.bWorldDPG = 1; break;
            case SDPG_Foreground: ViewRelevance.bForegroundDPG = 1; break;
            case SDPG_UnrealEdForeground: ViewRelevance.bUnrealEdForegroundDPG = 1; break;
            default: break;
            }
        }
    }
    // 82441050
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override
    {
        for (INT i = 0; i < Lines.Num(); i++)
            pdi->DrawLine(Lines(i).Start, Lines(i).End, Lines(i).Color, Lines(i).DepthPriorityGroup);
    }
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override { return ViewRelevance; } // 824410c0
    // 824410d0
    DWORD GetMemoryFootprint() const override
    {
        return sizeof(*this) + Owners.ArrayMax * sizeof(const AActor*) + Lines.ArrayMax * sizeof(FBatchedLine);
    }

    TArray<FBatchedLine> Lines;            // 0x28
    FPrimitiveViewRelevance ViewRelevance; // 0x34
};

FColor OpaqueColor(BYTE r, BYTE g, BYTE b)
{
    FColor color;
    color.R = r;
    color.G = g;
    color.B = b;
    color.A = 255;
    return color;
}

FLineBatchDrawInterface GetDebugLines(UBOOL bPersistentLines)
{
    return FLineBatchDrawInterface(bPersistentLines ? GWorld->PersistentLineBatcher : GWorld->LineBatcher);
}

// 821b2ce0: turns v around a unit vector
FVector RotateAngleAxis(const FVector& v, INT angle, const FVector& axis)
{
    const FLOAT s = GMath.SinTab(angle);
    const FLOAT c = GMath.SinTab(angle + QUARTER_Turn);
    const FLOAT rest = 1.f - c;
    const FLOAT xy = rest * axis.X * axis.Y;
    const FLOAT yz = rest * axis.Z * axis.Y;
    const FLOAT zx = rest * axis.Z * axis.X;
    return MakeVector((zx + axis.Y * s) * v.Z + (axis.X * axis.X * rest + c) * v.X + (xy - axis.Z * s) * v.Y,
        (yz - axis.X * s) * v.Z + (axis.Y * axis.Y * rest + c) * v.Y + (xy + axis.Z * s) * v.X,
        (zx - axis.Y * s) * v.X + (axis.Z * axis.Z * rest + c) * v.Z + (yz + axis.X * s) * v.Y);
}

FLOAT ClampConeAngle(FLOAT angle)
{
    return angle < MIN_ConeAngle ? MIN_ConeAngle : angle < MAX_ConeAngle ? angle : MAX_ConeAngle;
}

FLOAT Sine(FLOAT angle) { return static_cast<FLOAT>(std::sin(static_cast<DOUBLE>(angle))); }
FLOAT Cosine(FLOAT angle) { return static_cast<FLOAT>(std::cos(static_cast<DOUBLE>(angle))); }

} // namespace

void FLineBatchDrawInterface::DrawLine(const FVector& start, const FVector& end, const FLinearColor& color, BYTE depthPriority)
{
    GetBatchedLines(Component).AddItem(FBatchedLine{start, end, color, Component->DefaultLifeTime, depthPriority});
    if (Component->bAttached)
        Component->UpdateTransform();
}

// 82441240
void ULineBatchComponent::DrawLine(const FVector& start, const FVector& end, FColor color, FLOAT lifeTime, BYTE depthPriority)
{
    GetBatchedLines(this).AddItem(FBatchedLine{start, end, MakeLinearColor(color), lifeTime, depthPriority});
    if (bAttached)
        UpdateTransform();
}

// 82441340
void ULineBatchComponent::DrawLines(const TArray<FBatchedLine>& lines)
{
    TArray<FBatchedLine>& own = GetBatchedLines(this);
    if (&own != &lines)
        for (INT i = 0; i < lines.Num(); i++)
            own.AddItem(lines(i));
    if (bAttached)
        UpdateTransform();
}

// 82441410: takes out the lines whose time is over
void ULineBatchComponent::Tick(FLOAT deltaTime)
{
    TArray<FBatchedLine>& lines = GetBatchedLines(this);
    UBOOL bRemoved = 0;
    for (INT i = 0; i < lines.Num(); i++) {
        if (!(lines(i).RemainingLifeTime > 0.f))
            continue;
        lines(i).RemainingLifeTime -= deltaTime;
        if (lines(i).RemainingLifeTime <= 0.f) {
            lines.Remove(i--);
            bRemoved = 1;
        }
    }
    if (bRemoved && bAttached)
        UpdateTransform();
}

// 824414e8
FPrimitiveSceneProxy* ULineBatchComponent::CreateSceneProxy() { return new FLineBatchSceneProxy(this); }

void DrawDebugLine(ULineBatchComponent* lines, const FVector& start, const FVector& end, FColor color)
{
    FLineBatchDrawInterface(lines).DrawLine(start, end, MakeLinearColor(color), LINES_DepthPriority);
}

void DrawWireBox(ULineBatchComponent* lines, const FBox& box, FColor color)
{
    FLineBatchDrawInterface pdi(lines);
    DrawWireBox(&pdi, box, color, LINES_DepthPriority);
}

// 82371048
void AActor::DrawDebugLine(FVector lineStart, FVector lineEnd, BYTE r, BYTE g, BYTE b, UBOOL bPersistentLines)
{
    GetDebugLines(bPersistentLines).DrawLine(lineStart, lineEnd, MakeLinearColor(OpaqueColor(r, g, b)), LINES_DepthPriority);
}

// 823710e0: the top, the bottom, then the upright edges
void AActor::DrawDebugBox(FVector center, FVector extent, BYTE r, BYTE g, BYTE b, UBOOL bPersistentLines)
{
    FLineBatchDrawInterface lines = GetDebugLines(bPersistentLines);
    const FLinearColor color = MakeLinearColor(OpaqueColor(r, g, b));
    const FVector low = center - extent;
    const FVector high = center + extent;
    const auto corner = [&](INT i, FLOAT z) { return MakeVector(i == 0 || i == 1 ? high.X : low.X, i == 0 || i == 3 ? high.Y : low.Y, z); };
    for (const FLOAT z : {high.Z, low.Z})
        for (INT i = 0; i < 4; i++)
            lines.DrawLine(corner(i, z), corner((i + 1) % 4, z), color, LINES_DepthPriority);
    for (INT i = 0; i < 4; i++)
        lines.DrawLine(corner(i, high.Z), corner(i, low.Z), color, LINES_DepthPriority);
}

// 82371810
void AActor::DrawDebugSphere(FVector center, FLOAT radius, INT segments, BYTE r, BYTE g, BYTE b, UBOOL bPersistentLines)
{
    FLineBatchDrawInterface lines = GetDebugLines(bPersistentLines);
    const FLinearColor color = MakeLinearColor(OpaqueColor(r, g, b));
    segments = segments < MIN_ShapeSegments ? MIN_ShapeSegments : segments;
    const INT step = FULL_Turn / segments;
    const auto point = [&](INT latitude, INT longitude) {
        const FLOAT ring = GMath.SinTab(latitude);
        return MakeVector(GMath.SinTab(longitude + QUARTER_Turn) * ring * radius + center.X, GMath.SinTab(longitude) * ring * radius + center.Y,
            GMath.SinTab(latitude + QUARTER_Turn) * radius + center.Z);
    };
    for (INT i = 0; i < segments; i++) {
        for (INT j = 0; j < segments; j++) {
            const FVector start = point(i * step, j * step);
            lines.DrawLine(start, point(i * step, (j + 1) * step), color, LINES_DepthPriority);
            lines.DrawLine(start, point((i + 1) * step, j * step), color, LINES_DepthPriority);
        }
    }
}

// 82371aa0: a cylinder that runs along the x axis gets no radius
void AActor::DrawDebugCylinder(FVector start, FVector end, FLOAT radius, INT segments, BYTE r, BYTE g, BYTE b, UBOOL bPersistentLines)
{
    segments = segments < MIN_ShapeSegments ? MIN_ShapeSegments : segments;
    const INT step = FULL_Turn / segments;
    const FLinearColor color = MakeLinearColor(OpaqueColor(r, g, b));
    FVector axis = SafeNormal(end - start);
    if (axis.X == 0.f && axis.Y == 0.f && axis.Z == 0.f)
        axis = MakeVector(0.f, 0.f, 1.f);
    const FVector side = Cross(axis.X < 1e-5f ? MakeVector(0.f, 1.f, 0.f) : MakeVector(1.f, 0.f, 0.f), axis);
    FLineBatchDrawInterface lines = GetDebugLines(bPersistentLines);
    FVector arm = RotateAngleAxis(side, 0, axis) * radius;
    for (INT i = 1; i <= segments; i++) {
        const FVector nextArm = RotateAngleAxis(side, i * step, axis) * radius;
        lines.DrawLine(nextArm + start, nextArm + end, color, LINES_DepthPriority);
        lines.DrawLine(arm + start, nextArm + start, color, LINES_DepthPriority);
        lines.DrawLine(arm + end, nextArm + end, color, LINES_DepthPriority);
        arm = nextArm;
    }
}

// 82371e90: the two angles are the full openings of the cone, its rim lies on a sphere around the origin
void AActor::DrawDebugCone(FVector origin, FVector direction, FLOAT length, FLOAT angleWidth, FLOAT angleHeight, INT numSides, FColor color,
    UBOOL bPersistentLines)
{
    numSides = numSides < MIN_ShapeSegments ? MIN_ShapeSegments : numSides;
    const FLOAT sinHeight = Sine(ClampConeAngle(angleHeight) * 0.5f);
    const FLOAT sinWidth = Sine(ClampConeAngle(angleWidth) * 0.5f);
    const FLOAT sqHeight = sinHeight * sinHeight;
    const FLOAT sqWidth = sinWidth * sinWidth;
    direction = SafeNormal(direction);
    FVector axisY, axisZ;
    FindAxesAcross(direction, axisY, axisZ);
    FLineBatchDrawInterface lines = GetDebugLines(bPersistentLines);
    const FLinearColor lineColor = MakeLinearColor(color);
    FVector first, previous;
    for (INT i = 0; i < numSides; i++) {
        const FLOAT turn = static_cast<FLOAT>(static_cast<FLOAT>(i) / static_cast<FLOAT>(numSides) * CONE_FullTurn);
        const FLOAT phi = static_cast<FLOAT>(std::atan2(static_cast<DOUBLE>(Sine(turn) * sinWidth), static_cast<DOUBLE>(Cosine(turn) * sinHeight)));
        const FLOAT sinPhi = Sine(phi);
        const FLOAT cosPhi = Cosine(phi);
        const FLOAT sqRadius = sqWidth * sqHeight / (cosPhi * cosPhi * sqWidth + sinPhi * sinPhi * sqHeight);
        const FLOAT ring = std::sqrt(sqRadius);
        const FLOAT depth = std::sqrt(1.f - sqRadius);
        const FVector rim = (direction * (1.f - sqRadius * 2.f) + axisY * (ring * cosPhi * depth * 2.f) + axisZ * (ring * sinPhi * depth * 2.f)) * length + origin;
        lines.DrawLine(origin, rim, lineColor, LINES_DepthPriority);
        if (i > 0)
            lines.DrawLine(previous, rim, lineColor, LINES_DepthPriority);
        else
            first = rim;
        previous = rim;
    }
    lines.DrawLine(previous, first, lineColor, LINES_DepthPriority);
}

// 822a5450
void AActor::execDrawDebugLine(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, lineStart);
    P_GET_STRUCT(FVector, lineEnd);
    P_GET_BYTE(r);
    P_GET_BYTE(g);
    P_GET_BYTE(b);
    P_GET_UBOOL_OPTX(bPersistentLines, 0);
    P_FINISH;
    DrawDebugLine(lineStart, lineEnd, r, g, b, bPersistentLines);
}

// 822a5620
void AActor::execDrawDebugBox(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, center);
    P_GET_STRUCT(FVector, extent);
    P_GET_BYTE(r);
    P_GET_BYTE(g);
    P_GET_BYTE(b);
    P_GET_UBOOL_OPTX(bPersistentLines, 0);
    P_FINISH;
    DrawDebugBox(center, extent, r, g, b, bPersistentLines);
}

// 822a5968
void AActor::execDrawDebugSphere(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, center);
    P_GET_FLOAT(radius);
    P_GET_INT(segments);
    P_GET_BYTE(r);
    P_GET_BYTE(g);
    P_GET_BYTE(b);
    P_GET_UBOOL_OPTX(bPersistentLines, 0);
    P_FINISH;
    DrawDebugSphere(center, radius, segments, r, g, b, bPersistentLines);
}

// 822a5b70
void AActor::execDrawDebugCylinder(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, start);
    P_GET_STRUCT(FVector, end);
    P_GET_FLOAT(radius);
    P_GET_INT(segments);
    P_GET_BYTE(r);
    P_GET_BYTE(g);
    P_GET_BYTE(b);
    P_GET_UBOOL_OPTX(bPersistentLines, 0);
    P_FINISH;
    DrawDebugCylinder(start, end, radius, segments, r, g, b, bPersistentLines);
}

// 822a5db8
void AActor::execDrawDebugCone(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, origin);
    P_GET_STRUCT(FVector, direction);
    P_GET_FLOAT(length);
    P_GET_FLOAT(angleWidth);
    P_GET_FLOAT(angleHeight);
    P_GET_INT(numSides);
    P_GET_STRUCT(FColor, drawColor);
    P_GET_UBOOL_OPTX(bPersistentLines, 0);
    P_FINISH;
    DrawDebugCone(origin, direction, length, angleWidth, angleHeight, numSides, drawColor, bPersistentLines);
}
