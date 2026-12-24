// the static light of the solid geometry of a level: a map for each surface, packed into groups that share their lights.
#include "UnComponentReattach.h"
#include "UnMatrix.h"
#include "UnModel.h"
#include "UnScenePrivate.h"
#include "UnSkeletalMesh.h"
#include "UnSkelControl.h"
#include "UnStaticLighting.h"
#include "UnWorld.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr INT MinMapSize = 2, MaxMapSize = 2048;
constexpr INT MaxGroupSize = 512;
constexpr INT MapBorder = 2;
constexpr INT FilterSize = 5;
// 82bc6530
constexpr INT Filter[FilterSize][FilterSize] = {
    {58, 85, 96, 85, 58},
    {85, 123, 140, 123, 85},
    {96, 140, 159, 140, 96},
    {85, 123, 140, 123, 85},
    {58, 85, 96, 85, 58},
};
constexpr DWORD TRACE_ShadowCast = TRACE_Blocking | TRACE_LevelGeometry | TRACE_Others | TRACE_Level | TRACE_Movers | TRACE_Pawns
    | TRACE_SingleResult | 0x100;

FVector GetLightVector(const FPlane& light, const FVector& point)
{
    return MakeVector(light.X - point.X * light.W, light.Y - point.Y * light.W, light.Z - point.Z * light.W);
}

const FVector& GetNodeVertex(const UModel* model, const FBspNode& node, INT vertex)
{
    return model->Points(model->Verts(node.iVertPool + vertex).pVertex);
}

// one light on one surface
struct FSurfaceLight {
    ULightComponent* Light;  // 0x00
    FPlane Position;         // 0x10
    UBOOL bIsInShadow = 1;   // 0x20, no sample is lit
    UBOOL bCastsShadow = 0;  // 0x24
    TArray<BYTE> Visibility; // 0x28

    // 825c9058
    explicit FSurfaceLight(ULightComponent* light) : Light(light), Position(light->GetPosition())
    {
        bCastsShadow = light->CastShadows && light->CastStaticShadows;
    }
};

// the nodes of one surface that belong to the component
struct FSurfaceLighting {
    INT SurfaceIndex = 0;                 // 0x00
    TArray<WORD> Nodes;                   // 0x04
    FVector TangentX, TangentY, TangentZ; // 0x10
    FMatrix TextureToWorld;               // 0x40
    FMatrix WorldToTexture;               // 0x80
    INT SizeX, SizeY;                     // 0xc0
    DWORD BaseX = 0, BaseY = 0;           // 0xc8, its place in the group
    TIndirectArray<FSurfaceLight> Lights; // 0xd0
    TArray<BYTE> Coverage;                // 0xdc, the samples that lie on the surface

    FSurfaceLight* FindLight(const ULightComponent* light)
    {
        for (INT i = 0; i < Lights.Num(); i++)
            if (Lights(i).Light == light)
                return &Lights(i);
        return nullptr;
    }
};

// surfaces with the same shadows, they share their textures
struct FSurfaceGroup {
    FTextureLayout Layout;                 // 0x00
    TArray<FSurfaceLighting*> Surfaces;    // 0x18
    TArray<ULightComponent*> ShadowLights; // 0x24
    TArray<UShadowMap2D*> ShadowMaps;      // 0x30
    TRefCountPtr<FLightMap> LightMap;      // 0x3c
    INT Brightness;                        // 0x40, of the brightest light in the light map

    FSurfaceGroup(INT maxSizeX, INT maxSizeY, INT brightness) : Layout(1, 1, maxSizeX, maxSizeY, 0), Brightness(brightness) {}
};

// the size of a surface along its axes. 0 without nodes
struct FSurfaceExtent {
    FVector AxisX, AxisY;
    FLOAT MinX = 524288.f, MinY = 524288.f, MaxX = -524288.f, MaxY = -524288.f;
    TArray<WORD> Nodes;

    FSurfaceExtent(const UModelComponent* component, const UModel* model, INT surfaceIndex)
    {
        FindAxesAcross(MakeVector(model->Surfs(surfaceIndex).Plane.X, model->Surfs(surfaceIndex).Plane.Y, model->Surfs(surfaceIndex).Plane.Z), AxisX, AxisY);
        const auto& nodes = reinterpret_cast<const TArray<WORD>&>(component->Nodes);
        for (INT i = 0; i < nodes.Num(); i++) {
            const FBspNode& node = model->Nodes(nodes(i));
            if (node.iSurf != surfaceIndex)
                continue;
            Nodes.AddItem(nodes(i));
            for (INT k = 0; k < node.NumVertices; k++) {
                const FVector& point = GetNodeVertex(model, node, k);
                const FLOAT x = Dot(AxisX, point), y = Dot(AxisY, point);
                MinX = x - MinX >= 0.f ? MinX : x;
                MinY = y - MinY >= 0.f ? MinY : y;
                MaxX = x - MaxX >= 0.f ? x : MaxX;
                MaxY = y - MaxY >= 0.f ? y : MaxY;
            }
        }
    }
    static INT GetMapSize(FLOAT size, FLOAT scale)
    {
        const INT samples = static_cast<INT>(std::ceil(size / scale));
        return samples < MinMapSize ? MinMapSize : samples < MaxMapSize ? samples : MaxMapSize;
    }
    INT GetMapSizeX(FLOAT scale) const { return GetMapSize(MaxX - MinX, scale); }
    INT GetMapSizeY(FLOAT scale) const { return GetMapSize(MaxY - MinY, scale); }
};

// 825c97e0: true when a point is not further than this from the edges of a node, along its plane
bool IsNearNode(const UModel* model, INT nodeIndex, const FVector& point, FLOAT distance)
{
    const FBspNode& node = model->Nodes(nodeIndex);
    const FPlane& plane = model->Surfs(node.iSurf).Plane;
    const FVector normal = MakeVector(plane.X, plane.Y, plane.Z);
    for (INT i = 0; i < node.NumVertices; i++) {
        const FVector& vertex = GetNodeVertex(model, node, i);
        const FVector edge = vertex - GetNodeVertex(model, node, (node.NumVertices - 1 + i) % node.NumVertices);
        if (Dot(edge, edge) < 0.25f)
            continue;
        if (Dot(SafeNormal(Cross(edge, normal)), point - vertex) > distance)
            return false;
    }
    return true;
}

// traces the samples of the triangles of a surface
class FSurfaceRasterizer {
public:
    FSurfaceRasterizer(UBOOL bBlocks, FSurfaceLighting& surface, const TArray<FSurfaceLight*>& lights)
        : bBlocks(bBlocks), Surface(surface), Lights(lights)
    {
    }

    // 825cca00: the points in the map and in the world
    void DrawTriangle(FVector world0, FVector world1, FVector world2, FVector2D p0, FVector2D p1, FVector2D p2) const
    {
        const auto swap = [](FVector& worldA, FVector2D& a, FVector& worldB, FVector2D& b) {
            std::swap(worldA, worldB);
            std::swap(a, b);
        };
        if (p1.Y < p0.Y && !(p1.Y > p2.Y))
            swap(world0, p0, world1, p1);
        else if (p2.Y < p0.Y && !(p2.Y > p1.Y))
            swap(world0, p0, world2, p2);
        if (p1.Y > p2.Y)
            swap(world1, p1, world2, p2);

        const FLOAT height01 = p1.Y - p0.Y, height02 = p2.Y - p0.Y, height12 = p2.Y - p1.Y;
        const FSide longSide{world0, (world2 - world0) * (1.f / height02), p0.X, (p2.X - p0.X) / height02};
        DrawTrapezoid({world0, (world1 - world0) * (1.f / height01), p0.X, (p1.X - p0.X) / height01}, longSide, p0.Y, p1.Y);
        DrawTrapezoid({world1, (world2 - world1) * (1.f / height12), p1.X, (p2.X - p1.X) / height12},
            {longSide.World + longSide.WorldStep * height01, longSide.WorldStep, height01 * longSide.XStep + longSide.X, longSide.XStep}, p1.Y, p2.Y);
    }

private:
    // a side that goes down from the top of a trapezoid
    struct FSide {
        FVector World, WorldStep;
        FLOAT X, XStep;
    };

    static INT ClampCeil(FLOAT value, INT maximum)
    {
        const INT result = static_cast<INT>(std::ceil(value));
        return result < 0 ? 0 : result < maximum ? result : maximum;
    }

    // 825ccdc8
    void DrawTrapezoid(const FSide& sideA, const FSide& sideB, FLOAT minY, FLOAT maxY) const
    {
        const INT endY = ClampCeil(maxY, Surface.SizeY);
        for (INT y = ClampCeil(minY, Surface.SizeY); y < endY; y++) {
            const FLOAT down = static_cast<FLOAT>(y) - minY;
            FLOAT minX = down * sideA.XStep + sideA.X, maxX = down * sideB.XStep + sideB.X;
            FVector minWorld = sideA.World + sideA.WorldStep * down, maxWorld = sideB.World + sideB.WorldStep * down;
            if (minX > maxX) {
                std::swap(minX, maxX);
                std::swap(minWorld, maxWorld);
            }
            if (!(maxX > minX))
                continue;
            const FVector step = (maxWorld - minWorld) * (1.f / (maxX - minX));
            const INT endX = ClampCeil(maxX, Surface.SizeX);
            for (INT x = ClampCeil(minX, Surface.SizeX); x < endX; x++)
                TraceSample(x, y, step * (static_cast<FLOAT>(x) - minX) + minWorld);
        }
    }

    // 825c9128: one sample, or a block of them with the light of its first
    void TraceSample(INT x, INT y, const FVector& point) const
    {
        INT blockSize = 1;
        if (bBlocks) {
            blockSize = std::min(BlockSize, std::min(Surface.SizeX, Surface.SizeY));
            if (x + blockSize >= Surface.SizeX || y + blockSize >= Surface.SizeY)
                blockSize = 1;
            if (x % blockSize || y % blockSize)
                return;
        }
        const auto fill = [&](TArray<BYTE>& samples) {
            for (INT blockY = 0; blockY < blockSize; blockY++)
                for (INT blockX = 0; blockX < blockSize; blockX++)
                    samples((y + blockY) * Surface.SizeX + x + blockX) = 255;
        };
        fill(Surface.Coverage);
        for (INT i = 0; i < Lights.Num(); i++) {
            FSurfaceLight& light = *Lights(i);
            const FVector lightVector = GetLightVector(light.Position, point);
            if (!light.Light->AffectsBounds(FBoxSphereBounds{point, FVector{}, 0.f}))
                continue;
            FCheckResult hit;
            if (light.bCastsShadow
                && !GWorld->SingleLineCheck(hit, nullptr, point + SafeNormal(lightVector) * 4.f, point + lightVector, TRACE_ShadowCast,
                    FVector{}, light.Light))
                continue;
            light.bIsInShadow = 0;
            fill(light.Visibility);
        }
    }

    static constexpr INT BlockSize = 2; // 0x04
    UBOOL bBlocks;                       // 0x00
    FSurfaceLighting& Surface;           // 0x08
    const TArray<FSurfaceLight*>& Lights; // 0x0c
};

// 825c9500: the share of the light around a sample. false when the sample is not on the surface
bool GetFilteredVisibility(const FSurfaceLighting& surface, const FSurfaceLight& light, INT x, INT y, FLOAT& visibility)
{
    INT lit = 0, total = 0;
    for (INT filterY = 0; filterY < FilterSize; filterY++)
        for (INT filterX = 0; filterX < FilterSize; filterX++) {
            const INT sampleX = x - FilterSize / 2 + filterX, sampleY = y - FilterSize / 2 + filterY;
            if (sampleX < 0 || sampleX >= surface.SizeX || sampleY < 0 || sampleY >= surface.SizeY)
                continue;
            const INT sample = sampleY * surface.SizeX + sampleX;
            lit += light.Visibility(sample) * Filter[filterX][filterY];
            total += surface.Coverage(sample) * Filter[filterX][filterY];
        }
    const bool bCovered = surface.Coverage(y * surface.SizeX + x) != 0;
    visibility = bCovered ? static_cast<FLOAT>(lit) / static_cast<FLOAT>(total) : 0.f;
    return bCovered;
}

FVector GetNormal(const UModel* model, INT vector) { return SafeNormal(model->Vectors(vector)); }

bool IsZone(const UModelComponent* component, INT zone) { return zone == component->ZoneIndex || component->ZoneIndex == -1; }

void GatherSurfaces(const UModelComponent* component, const UModel* model, TIndirectArray<FSurfaceLighting>& surfaces)
{
    for (INT i = 0; i < model->Surfs.Num(); i++) {
        const FSurfaceExtent extent(component, model, i);
        if (!extent.Nodes.Num())
            continue;
        const FBspSurf& surf = model->Surfs(i);
        const FVector &axisX = extent.AxisX, &axisY = extent.AxisY;
        const FLOAT width = extent.MaxX - extent.MinX, height = extent.MaxY - extent.MinY;
        FSurfaceLighting& surface = surfaces.Add();
        surface.SurfaceIndex = i;
        surface.Nodes = extent.Nodes;
        surface.WorldToTexture.XPlane = FPlane{axisX.X / width, axisY.X / height, surf.Plane.X, 0.f};
        surface.WorldToTexture.YPlane = FPlane{axisX.Y / width, axisY.Y / height, surf.Plane.Y, 0.f};
        surface.WorldToTexture.ZPlane = FPlane{axisX.Z / width, axisY.Z / height, surf.Plane.Z, 0.f};
        surface.WorldToTexture.WPlane = FPlane{-(extent.MinX / width), -1.f / height * extent.MinY, -surf.Plane.W, 1.f};
        surface.TextureToWorld = MatrixInverse(surface.WorldToTexture);
        surface.SizeX = extent.GetMapSizeX(surf.ShadowMapScale);
        surface.SizeY = extent.GetMapSizeY(surf.ShadowMapScale);
        surface.Coverage.AddZeroed(surface.SizeX * surface.SizeY);
        surface.TangentX = GetNormal(model, surf.vTextureU);
        surface.TangentY = GetNormal(model, surf.vTextureV);
        surface.TangentZ = GetNormal(model, surf.vNormal);
    }
}

// whether a light can reach the side of a node that is seen in the zone of the component
bool CanLightNode(const UModelComponent* component, const UModel* model, INT nodeIndex, ULightComponent* light)
{
    const FBspNode& node = model->Nodes(nodeIndex);
    const FBspSurf& surf = model->Surfs(node.iSurf);
    const bool bFront = IsZone(component, node.iZone[1]);
    const bool bBack = (surf.PolyFlags & PF_TwoSided) && IsZone(component, node.iZone[0]);
    bool bIsBehind;
    if (light->IsA(UPointLightComponent::StaticClass())) {
        const FPlane& origin = light->LightToWorld.WPlane;
        const FVector position = MakeVector(origin.X, origin.Y, origin.Z);
        if (!IsNearNode(model, nodeIndex, position, static_cast<UPointLightComponent*>(light)->Radius))
            return false;
        bIsBehind = node.Plane.X * position.X + node.Plane.Y * position.Y + node.Plane.Z * position.Z - node.Plane.W < 0.f;
    } else if (light->IsA(UDirectionalLightComponent::StaticClass())) {
        const FMatrix& m = light->WorldToLight;
        bIsBehind = m.XPlane.Z * node.Plane.X + m.YPlane.Z * node.Plane.Y + m.ZPlane.Z * node.Plane.Z > 0.f;
    } else {
        return true;
    }
    return surf.PolyFlags & PF_TwoSided ? bFront || bBack : bFront && !bIsBehind;
}

void TraceSurface(UModelComponent* component, const UModel* model, FSurfaceLighting& surface, const TArray<ULightComponent*>& lights, UBOOL bBlocks)
{
    for (INT i = 0; i < surface.Nodes.Num(); i++) {
        const FBspNode& node = model->Nodes(surface.Nodes(i));
        TArray<FSurfaceLight*> nodeLights;
        for (INT k = 0; k < lights.Num(); k++) {
            if (!CanLightNode(component, model, surface.Nodes(i), lights(k)))
                continue;
            FSurfaceLight* light = surface.FindLight(lights(k));
            if (!light) {
                light = new FSurfaceLight(lights(k));
                light->Visibility.AddZeroed(surface.SizeX * surface.SizeY);
                surface.Lights.Items.AddItem(light);
            }
            nodeLights.AddItem(light);
        }

        const auto getMapPoint = [&](INT vertex) {
            const FVector point = TransformPoint(surface.WorldToTexture, GetNodeVertex(model, node, vertex));
            return FVector2D{point.X * static_cast<FLOAT>(surface.SizeX) - 0.5f, point.Y * static_cast<FLOAT>(surface.SizeY) - 0.5f};
        };
        const FSurfaceRasterizer rasterizer(bBlocks, surface, nodeLights);
        for (INT k = 2; k < node.NumVertices; k++)
            rasterizer.DrawTriangle(GetNodeVertex(model, node, 0), GetNodeVertex(model, node, k - 1), GetNodeVertex(model, node, k),
                getMapPoint(0), getMapPoint(k - 1), getMapPoint(k));
    }
    for (INT i = 0; i < surface.Lights.Num(); i++) {
        FSurfaceLight& light = surface.Lights(i);
        if (light.Light->UsesDirectLightMap(component->bForceDirectLightMap) && !light.Light->bEnabled)
            light.bIsInShadow = 1;
        if (light.bIsInShadow)
            light.Visibility.Empty();
    }
}

// finds or makes the group with the shadows of a surface and gives the surface a place in it
void AddToGroup(const UModelComponent* component, FSurfaceLighting& surface, TIndirectArray<FSurfaceGroup>& groups)
{
    const auto isInLightMap = [&](const FSurfaceLight& light) { return light.Light->UsesDirectLightMap(component->bForceDirectLightMap); };
    FLOAT maxBrightness = 0.f;
    TArray<ULightComponent*> shadowLights;
    for (INT i = 0; i < surface.Lights.Num(); i++) {
        const FSurfaceLight& light = surface.Lights(i);
        if (light.bIsInShadow)
            continue;
        if (isInLightMap(light))
            maxBrightness = maxBrightness - light.Light->Brightness >= 0.f ? maxBrightness : light.Light->Brightness;
        else
            shadowLights.AddItem(light.Light);
    }
    const INT brightness = static_cast<INT>(maxBrightness);

    for (INT i = 0; i < groups.Num(); i++) {
        FSurfaceGroup& group = groups(i);
        INT numShared = 0;
        for (INT k = 0; k < shadowLights.Num(); k++)
            numShared += group.ShadowLights.FindItem(shadowLights(k)) != -1;
        if (group.Brightness == brightness && numShared == group.ShadowLights.Num() && numShared == shadowLights.Num()
            && group.Layout.AddElement(surface.BaseX, surface.BaseY, surface.SizeX + MapBorder * 2, surface.SizeY + MapBorder * 2)) {
            surface.BaseX += MapBorder;
            surface.BaseY += MapBorder;
            group.Surfaces.AddItem(&surface);
            return;
        }
    }

    // a surface that is too large for a shared texture gets one of its own size
    const bool bIsLarge = surface.SizeX + MapBorder * 2 > MaxGroupSize || surface.SizeY + MapBorder * 2 > MaxGroupSize;
    const INT border = bIsLarge ? 0 : MapBorder;
    auto* const group = new FSurfaceGroup(bIsLarge ? surface.SizeX : MaxGroupSize, bIsLarge ? surface.SizeY : MaxGroupSize, brightness);
    groups.Items.AddItem(group);
    group->Layout.AddElement(surface.BaseX, surface.BaseY, surface.SizeX + border * 2, surface.SizeY + border * 2);
    group->ShadowLights = shadowLights;
    surface.BaseX += border;
    surface.BaseY += border;
    group->Surfaces.AddItem(&surface);
}

void SetShadowCoordinates(const UModelComponent* component, UModel* model, const FSurfaceGroup& group)
{
    for (INT i = 0; i < group.Surfaces.Num(); i++) {
        const FSurfaceLighting& surface = *group.Surfaces(i);
        const bool bTwoSided = model->Surfs(surface.SurfaceIndex).PolyFlags & PF_TwoSided;
        for (INT k = 0; k < surface.Nodes.Num(); k++) {
            const FBspNode& node = model->Nodes(surface.Nodes(k));
            const bool bFront = IsZone(component, node.iZone[1]), bBack = bTwoSided && IsZone(component, node.iZone[0]);
            for (INT v = 0; v < node.NumVertices; v++) {
                const FVector point = TransformPoint(surface.WorldToTexture, GetNodeVertex(model, node, v));
                const FVector2D coordinate{
                    (static_cast<FLOAT>(surface.SizeX - 1) * point.X + static_cast<FLOAT>(surface.BaseX)) / static_cast<FLOAT>(group.Layout.SizeX),
                    (static_cast<FLOAT>(surface.SizeY - 1) * point.Y + static_cast<FLOAT>(surface.BaseY)) / static_cast<FLOAT>(group.Layout.SizeY)};
                if (bFront)
                    model->Verts(node.iVertPool + v).ShadowTexCoord = coordinate;
                if (bBack)
                    model->Verts(node.iVertPool + v).BackfaceShadowTexCoord = coordinate;
            }
        }
    }
}

void BuildShadowMaps(UModelComponent* component, FSurfaceGroup& group)
{
    for (INT i = 0; i < group.ShadowLights.Num(); i++) {
        FShadowMapData2D data(group.Layout.SizeX, group.Layout.SizeY);
        for (INT k = 0; k < group.Surfaces.Num(); k++) {
            FSurfaceLighting& surface = *group.Surfaces(k);
            const FSurfaceLight* const light = surface.FindLight(group.ShadowLights(i));
            for (INT y = 0; y < surface.SizeY; y++)
                for (INT x = 0; x < surface.SizeX; x++) {
                    FShadowSample& sample = data(surface.BaseX + x, surface.BaseY + y);
                    sample.bIsMapped = GetFilteredVisibility(surface, *light, x, y, sample.Visibility);
                }
        }
        group.ShadowMaps.AddItem(CreateShadowMap2D(component->GetOutermost(), data, group.ShadowLights(i)->LightGuid));
    }
}

void AddLight(FLightMapData2D& data, const FSurfaceLighting& surface, const FSurfaceLight& light)
{
    const FPlane position = light.Light->GetPosition();
    for (INT y = 0; y < surface.SizeY; y++)
        for (INT x = 0; x < surface.SizeX; x++) {
            FLOAT visibility = 0.f;
            if (!GetFilteredVisibility(surface, light, x, y, visibility))
                continue;
            const FVector point = TransformPoint(surface.TextureToWorld,
                MakeVector(static_cast<FLOAT>(x) / static_cast<FLOAT>(surface.SizeX), static_cast<FLOAT>(y) / static_cast<FLOAT>(surface.SizeY), 0.f));
            const FVector lightVector = GetLightVector(position, point);
            const FVector direction = SafeNormal(MakeVector(
                Dot(lightVector, surface.TangentX), Dot(lightVector, surface.TangentY), Dot(lightVector, surface.TangentZ)));
            const FLinearColor intensity = light.Light->GetDirectIntensity(point);
            data(surface.BaseX + x, surface.BaseY + y).AddLight(
                FLinearColor{intensity.R * visibility, intensity.G * visibility, intensity.B * visibility, intensity.A * visibility}, direction);
        }
}

void BuildLightMap(UModelComponent* component, FSurfaceGroup& group)
{
    FLightMapData2D* data = nullptr;
    for (INT i = 0; i < group.Surfaces.Num(); i++) {
        FSurfaceLighting& surface = *group.Surfaces(i);
        for (INT k = 0; k < surface.Lights.Num(); k++) {
            const FSurfaceLight& light = surface.Lights(k);
            if (light.bIsInShadow || !light.Light->UsesDirectLightMap(component->bForceDirectLightMap))
                continue;
            if (!data)
                data = new FLightMapData2D(group.Layout.SizeX, group.Layout.SizeY);
            light.Light->bHasLightEverBeenBuiltIntoLightMap = 1;
            data->LightGuids.AddUniqueItem(light.Light->LightmapGuid);
            AddLight(*data, surface, light);
        }
    }
    if (!data)
        return;
    for (INT i = 0; i < group.Surfaces.Num(); i++) {
        const FSurfaceLighting& surface = *group.Surfaces(i);
        for (INT y = 0; y < surface.SizeY; y++)
            for (INT x = 0; x < surface.SizeX; x++)
                (*data)(surface.BaseX + x, surface.BaseY + y).bIsMapped = surface.Coverage(y * surface.SizeX + x) != 0;
    }
    // the console cannot pack light maps, what was gathered is dropped
    group.LightMap = nullptr;
    delete data;
}

template <class T>
bool IsSame(const TArray<T>& a, const TArray<T>& b)
{
    if (a.Num() != b.Num())
        return false;
    for (INT i = 0; i < a.Num(); i++)
        if (!(a(i) == b(i)))
            return false;
    return true;
}

void AddElements(UModelComponent* component, const UModel* model, const FSurfaceGroup& group, const TArray<ULightComponent*>& lights)
{
    TArray<FGuid> irrelevantLights;
    for (INT i = 0; i < lights.Num(); i++)
        if (group.ShadowLights.FindItem(lights(i)) == -1
            && !(group.LightMap && group.LightMap->LightGuids.FindItem(lights(i)->LightmapGuid) != -1))
            irrelevantLights.AddItem(lights(i)->LightGuid);
    TArray<UObject*> shadowMaps;
    for (INT i = 0; i < group.ShadowMaps.Num(); i++)
        shadowMaps.AddItem(group.ShadowMaps(i));

    TIndirectArray<FModelElement>& elements = ModelElements(component);
    for (INT i = 0; i < group.Surfaces.Num(); i++) {
        const FSurfaceLighting& surface = *group.Surfaces(i);
        UMaterialInstance* const material = model->Surfs(surface.SurfaceIndex).Material;
        FModelElement* element = nullptr;
        for (INT k = 0; k < elements.Num() && !element; k++)
            if (elements(k).Material == material && IsSame(elements(k).ShadowMaps, shadowMaps) && elements(k).LightMap == group.LightMap
                && IsSame(elements(k).IrrelevantLights, irrelevantLights))
                element = &elements(k);
        if (!element) {
            element = &elements.Add();
            element->Component = component;
            element->Material = material;
            element->ShadowMaps = shadowMaps;
            element->IrrelevantLights = irrelevantLights;
            element->LightMap = group.LightMap;
        }
        for (INT k = 0; k < surface.Nodes.Num(); k++)
            element->Nodes.AddItem(surface.Nodes(k));
    }
}
}

// 825c9a48
void UModelComponent::CacheLighting(const FLightingCacheOptions& options)
{
    InvalidateLightingCache();
    FComponentReattachContext reattach(this);
    if (!HasStaticShadowing())
        return;

    UModel* const model = static_cast<UModel*>(Model);
    TIndirectArray<FSurfaceLighting> surfaces;
    GatherSurfaces(this, model, surfaces);
    // the largest first, they are the hardest to place
    TArray<FSurfaceLighting*> sorted;
    for (INT i = 0; i < surfaces.Num(); i++)
        sorted.AddItem(&surfaces(i));
    if (sorted.Num())
        Sort(&sorted(0), sorted.Num(), [](const FSurfaceLighting* a, const FSurfaceLighting* b) { return b->SizeX * b->SizeY - a->SizeX * a->SizeY; });

    TArray<ULightComponent*> lights;
    GetRelevantLights(this, !bForceDirectLightMap, lights);
    for (INT i = 0; i < sorted.Num(); i++)
        TraceSurface(this, model, *sorted(i), lights, !options.bHighQuality);

    TIndirectArray<FSurfaceGroup> groups;
    for (INT i = 0; i < sorted.Num(); i++)
        AddToGroup(this, *sorted(i), groups);
    for (INT i = 0; i < groups.Num(); i++)
        SetShadowCoordinates(this, model, groups(i));
    for (INT i = 0; i < groups.Num(); i++)
        BuildShadowMaps(this, groups(i));
    for (INT i = 0; i < groups.Num(); i++)
        BuildLightMap(this, groups(i));

    ModelElements(this).Empty();
    for (INT i = 0; i < groups.Num(); i++)
        AddElements(this, model, groups(i), lights);
    GenerateElements();
}

// 825cc3b8
void UModelComponent::InvalidateLightingCache()
{
    MarkLightingRequiringRebuild();
    FComponentReattachContext reattach(this);
    TIndirectArray<FModelElement>& elements = ModelElements(this);
    for (INT i = 0; i < elements.Num(); i++) {
        elements(i).ShadowMaps.Empty();
        elements(i).IrrelevantLights.Empty();
        elements(i).LightMap = nullptr;
    }
}

// 825cc500: a square with as many samples as all surfaces have
void UModelComponent::GetLightMapResolution(INT& width, INT& height) const
{
    const UModel* const model = static_cast<const UModel*>(Model);
    INT numSamples = 0;
    for (INT i = 0; i < model->Surfs.Num(); i++) {
        const FSurfaceExtent extent(this, model, i);
        const FLOAT scale = model->Surfs(i).ShadowMapScale;
        if (extent.Nodes.Num())
            numSamples += extent.GetMapSizeX(scale) * extent.GetMapSizeY(scale);
    }
    width = height = static_cast<INT>(std::sqrt(static_cast<FLOAT>(numSamples)));
}

// 825cc880
void UModelComponent::GetLightAndShadowMapMemoryUsage(INT& lightMapMemory, INT& shadowMapMemory) const
{
    INT width = 0, height = 0;
    GetLightMapResolution(width, height);
    // with the smaller mips
    const FLOAT size = static_cast<FLOAT>(width) * static_cast<FLOAT>(height) * 1.33f;
    shadowMapMemory = static_cast<INT>(size);
    lightMapMemory = static_cast<INT>(size * 1.5f);
}
