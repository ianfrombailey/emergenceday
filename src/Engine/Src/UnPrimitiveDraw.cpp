// lines and shapes for the editor, and the ways a frame can show a mesh.
#include "UnParticleRender.h"
#include "UnWorld.h"
#include <algorithm>
#include <cmath>

// 823e9f28: the twelve edges, four along each axis
void DrawWireBox(FPrimitiveDrawInterface* pdi, const FBox& box, const FColor& color, BYTE depthPriority)
{
    const FVector corners[2] = {box.Min, box.Max};
    const FLinearColor line = MakeLinearColor(color);
    for (const FVector& a : corners)
        for (const FVector& b : corners) {
            pdi->DrawLine(MakeVector(a.X, b.Y, box.Min.Z), MakeVector(a.X, b.Y, box.Max.Z), line, depthPriority);
            pdi->DrawLine(MakeVector(box.Min.X, a.Y, b.Z), MakeVector(box.Max.X, a.Y, b.Z), line, depthPriority);
            pdi->DrawLine(MakeVector(b.X, box.Min.Y, a.Z), MakeVector(b.X, box.Max.Y, a.Z), line, depthPriority);
        }
}

static FVector GetCirclePoint(const FVector& base, const FVector& x, const FVector& y, FLOAT radius, FLOAT angle)
{
    return base + (x * std::cos(angle) + y * std::sin(angle)) * radius;
}
// 823ea0c8
void DrawWireCircle(FPrimitiveDrawInterface* pdi, const FVector& base, const FVector& x, const FVector& y, const FColor& color, FLOAT radius,
                    INT sides, BYTE depthPriority)
{
    const FLOAT step = static_cast<FLOAT>(2.0 * 3.1415926535897932 / sides);
    FVector last = base + x * radius;
    for (INT i = 1; i <= sides; i++) {
        const FVector point = GetCirclePoint(base, x, y, radius, i * step);
        pdi->DrawLine(last, point, MakeLinearColor(color), depthPriority);
        last = point;
    }
}
// 823ea270
void DrawWireCylinder(FPrimitiveDrawInterface* pdi, const FVector& base, const FVector& x, const FVector& y, const FVector& z,
                      const FColor& color, FLOAT radius, FLOAT halfHeight, INT sides, BYTE depthPriority)
{
    const FLOAT step = static_cast<FLOAT>(2.0 * 3.1415926535897932 / sides);
    const FVector half = z * halfHeight;
    const FLinearColor line = MakeLinearColor(color);
    FVector last = base + x * radius;
    for (INT i = 1; i <= sides; i++) {
        const FVector point = GetCirclePoint(base, x, y, radius, i * step);
        pdi->DrawLine(last - half, point - half, line, depthPriority);
        pdi->DrawLine(last + half, point + half, line, depthPriority);
        pdi->DrawLine(last - half, last + half, line, depthPriority);
        last = point;
    }
}
// 823ea990: a line along each axis
void DrawWireStar(FPrimitiveDrawInterface* pdi, const FVector& position, FLOAT size, const FColor& color, BYTE depthPriority)
{
    const FVector axes[3] = {MakeVector(size, 0.f, 0.f), MakeVector(0.f, size, 0.f), MakeVector(0.f, 0.f, size)};
    for (const FVector& axis : axes)
        pdi->DrawLine(position + axis, position - axis, MakeLinearColor(color), depthPriority);
}

// 823eb118: halved as the screen shows it, not as the light adds up
FLinearColor GetSelectionColor(const FLinearColor& color, UBOOL bSelected)
{
    const FLOAT brightness = bSelected ? 1.f : 0.5f;
    const auto scale = [&](FLOAT f) { return static_cast<FLOAT>(std::pow(std::pow(f, 1.f / 2.2f) * brightness, 2.2f)); };
    return {scale(color.R), scale(color.G), scale(color.B), color.A};
}

constexpr QWORD SHOW_LightingTypes = QWORD(1) << 7;
constexpr QWORD SHOW_LevelColoration = QWORD(1) << 10;
constexpr QWORD SHOW_LightComplexity = QWORD(1) << 14;
constexpr QWORD SHOW_LevelColorationModes = QWORD(7) << 16;
constexpr QWORD SHOW_PropertyColoration = QWORD(1) << 19;
constexpr QWORD SHOW_LitModes = (QWORD(3) << 12) | (QWORD(1) << 45);
constexpr QWORD SHOW_MeshEdges = QWORD(1) << 47;
constexpr QWORD SHOW_LightInfluences = QWORD(1) << 59;

// calls the function with each light that is drawn and the way it reaches the mesh, -1 when nothing is baked
template <class Function>
static void ForEachLight(const FMeshElement& mesh, const FPrimitiveSceneInfo* sceneInfo, Function function)
{
    const auto* cache = static_cast<const FLightCacheInterface*>(mesh.LightCacheInterface);
    for (const auto* link = sceneInfo->LightList; link; link = link->NextLight)
        if (link->Light->bShowsInteractions)
            function(*link->Light, cache ? cache->GetInteraction(link->Light).Type : -1);
}
static void DrawColored(FPrimitiveDrawInterface* pdi, const FMeshElement& mesh, const UMaterial* material, UBOOL bSelected, const FLinearColor& color,
                        UBOOL bWireframe = 0)
{
    const FColoredMaterialInstance instance(material->GetInstance(bSelected), color);
    FMeshElement copy = mesh;
    if (bWireframe)
        copy.bWireframe = 1;
    copy.MaterialInstance = &instance;
    pdi->DrawMesh(copy);
}

// 823eb210
void DrawRichMesh(FPrimitiveDrawInterface* pdi, const FMeshElement& mesh, const FLinearColor& wireframeColor, const FLinearColor& levelColor,
                  const FLinearColor& propertyColor, DWORD lightingType, FPrimitiveSceneInfo* sceneInfo, UBOOL bSelected)
{
    const QWORD flags = pdi->View->Family->ShowFlags;

    // how expensive the light of the mesh is
    if (flags & SHOW_LightingTypes) {
        FMeshElement copy = mesh;
        const UMaterial* const materials[] = {GEngine->PerformanceColorationMaterialBest, GEngine->PerformanceColorationMaterialMedium,
                                              GEngine->PerformanceColorationMaterialWorst};
        if (lightingType < 3)
            copy.MaterialInstance = materials[lightingType]->GetInstance(bSelected);
        pdi->DrawMesh(copy);
        return;
    }
    if (flags & SHOW_Wireframe) {
        const FLinearColor& color = flags & SHOW_PropertyColoration ? propertyColor : flags & SHOW_LevelColoration ? levelColor : wireframeColor;
        DrawColored(pdi, mesh, GEngine->WireframeMaterial, 0, GetSelectionColor(color, bSelected), 1);
        return;
    }
    // by the number of lights that are not baked
    if (flags & SHOW_LightComplexity) {
        INT count = 0;
        ForEachLight(mesh, sceneInfo, [&](const FLightSceneInfo&, INT type) { count += type != LIT_CachedIrrelevant && type != LIT_CachedLightMap; });
        const TArray<FColor>& colors = GEngine->LightComplexityColors;
        DrawColored(pdi, mesh, GEngine->SolidColorMaterial, 0, MakeLinearColor(colors(std::min(count, colors.Num() - 1))));
        return;
    }
    if (!(flags & SHOW_Lighting)) {
        FMeshElement copy = mesh;
        copy.MaterialInstance = GEngine->LightingOnlyMaterial->GetInstance(bSelected);
        pdi->DrawMesh(copy);
        return;
    }

    if (flags & SHOW_MeshEdges)
        DrawColored(pdi, mesh, GEngine->WireframeMaterial, 0, {0.f, 0.f, 1.f, 1.f}, 1);
    // blue lines to the lights that are baked, orange ones to the others
    if ((flags & SHOW_LightInfluences) && bSelected)
        ForEachLight(mesh, sceneInfo, [&](const FLightSceneInfo& light, INT type) {
            if (type == LIT_CachedIrrelevant)
                return;
            FColor color;
            color.R = type == LIT_CachedLightMap ? 0 : 255;
            color.G = 140;
            color.B = type == LIT_CachedLightMap ? 255 : 0;
            color.A = 255;
            pdi->DrawLine(mesh.LocalToWorld.WPlane, light.Origin, MakeLinearColor(color), SDPG_World);
        });

    const UBOOL isLit = (flags & SHOW_LitModes) != 0;
    const UMaterial* const levelMaterial = isLit ? GEngine->LevelColorationLitMaterial : GEngine->LevelColorationUnlitMaterial;
    if (flags & SHOW_PropertyColoration)
        DrawColored(pdi, mesh, isLit ? GEngine->PropertyColorationLitMaterial : GEngine->PropertyColorationUnlitMaterial, 0,
                    GetSelectionColor(propertyColor, bSelected));
    else if (flags & SHOW_LevelColoration)
        DrawColored(pdi, mesh, levelMaterial, 0, GetSelectionColor(levelColor, bSelected));
    else if (flags & SHOW_LevelColorationModes)
        DrawColored(pdi, mesh, levelMaterial, bSelected, GetSelectionColor(levelColor, bSelected));
    else
        pdi->DrawMesh(mesh);
}
