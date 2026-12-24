// a terrain that is placed, edited, saved and let go, and its components in the world.
#include "UnClass.h"
#include "UnDecalRender.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnOutputDevice.h"
#include "UnRenderResource.h"
#include "UnTerrainEdit.h"
#include "UnWorld.h"
#include <algorithm>
#include <cstring>

static INT ClampBetween(INT value, INT low, INT high) { return value < low ? low : value < high ? value : high; }

static void FlushRendering()
{
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
}

static UBOOL IsInWorld(const ATerrain* terrain)
{
    return !terrain->bDeleteMe && !(terrain->ObjectFlags & (RF_PendingKill | RF_ClassDefaultObject | RF_ArchetypeObject));
}

template <class Visit>
static void ForEachDecoration(ATerrain* terrain, Visit visit)
{
    for (INT i = 0; i < terrain->DecoLayers.Num(); i++)
        for (INT j = 0; j < terrain->DecoLayers(i).Decorations.Num(); j++) {
            FTerrainDecoration& decoration = terrain->DecoLayers(i).Decorations(j);
            for (INT k = 0; k < decoration.Instances.Num(); k++)
                visit(decoration, decoration.Instances(k));
        }
}

UBOOL IsHole(const ATerrain* terrain, INT x, INT y)
{
    x = ClampBetween(x, 0, terrain->NumVerticesX - 1);
    y = ClampBetween(y, 0, terrain->NumVerticesY - 1);
    return terrain->InfoData(terrain->NumVerticesX * y + x) & TID_Hole;
}

// 824bf168
FVector GetWorldVertex(const ATerrain* terrain, INT x, INT y)
{
    const INT row = ClampBetween(y, 0, terrain->NumVerticesY - 1), column = ClampBetween(x, 0, terrain->NumVerticesX - 1);
    const FLOAT height = (terrain->Heights(terrain->NumVerticesX * row + column) - 32768.f) * TerrainZScale;
    return TransformPoint(terrain->LocalToWorld(), MakeVector(static_cast<FLOAT>(x), static_cast<FLOAT>(y), height));
}

// 824b9c00: gives the arrays the size of the terrain, what was there stays in its place, and makes all components again
void ATerrain::Allocate()
{
    FlushRendering();
    const INT oldX = NumVerticesX, oldY = NumVerticesY;
    NumVerticesX = NumPatchesX + 1;
    NumVerticesY = NumPatchesY + 1;
    NumSectionsX = (NumPatchesX + MaxComponentSize - 1) / MaxComponentSize;
    NumSectionsY = (NumPatchesY + MaxComponentSize - 1) / MaxComponentSize;

    if (NumVerticesX != oldX || NumVerticesY != oldY) {
        const auto resize = [&](auto& data, auto fill) {
            auto old = data;
            data.Empty(NumVerticesX * NumVerticesY);
            for (INT y = 0; y < NumVerticesY; y++)
                for (INT x = 0; x < NumVerticesX; x++)
                    data.AddItem(x < oldX && y < oldY ? old(y * oldX + x) : fill);
        };
        resize(Heights, WORD(0x8000));
        resize(InfoData, BYTE(0));
        for (INT i = 0; i < AlphaMaps.Num(); i++)
            resize(AlphaMaps(i), BYTE(0));
    }

    for (INT i = 0; i < TerrainComponents.Num(); i++)
        if (UTerrainComponent* component = TerrainComponents(i)) {
            component->TermComponentRBPhys(nullptr);
            component->ConditionalDetach();
        }
    TerrainComponents.Empty(NumSectionsX * NumSectionsY);
    for (INT y = 0; y < NumSectionsY; y++)
        for (INT x = 0; x < NumSectionsX; x++) {
            UTerrainComponent* component = static_cast<UTerrainComponent*>(StaticConstructObject(UTerrainComponent::StaticClass(), this));
            TerrainComponents.AddItem(component);
            component->SectionBaseX = MaxComponentSize * x;
            component->SectionBaseY = MaxComponentSize * y;
            component->SectionSizeX = std::min(MaxComponentSize, NumPatchesX - component->SectionBaseX);
            component->SectionSizeY = std::min(MaxComponentSize, NumPatchesY - component->SectionBaseY);
            component->BuildPatchBounds();
            component->CastShadow = bCastShadow;
            component->bCastDynamicShadow = bCastDynamicShadow;
            component->bForceDirectLightMap = bForceDirectLightMap;
            component->BlockRigidBody = bBlockRigidBody;
            component->bAcceptsDynamicLights = bAcceptsDynamicLights;
            component->LightingChannels = LightingChannels;
        }
}

void ATerrain::PreEditChange(UProperty* property)
{
    Super::PreEditChange(property);
    FlushRendering();
    ClearComponents();
}

void ATerrain::PostEditChange(UProperty* property)
{
    constexpr INT mostTessellation = 16, mostPatches = 2047, mostQuads = 255;
    const auto roundTessellation = [](INT level) {
        level = TerrainRoundUp(level);
        return level < mostTessellation ? level : mostTessellation;
    };
    MaxTesselationLevel = roundTessellation(MaxTesselationLevel);
    MinTessellationLevel = roundTessellation(MinTessellationLevel);

    UBOOL bNewMaterials = 0, bNewSize = 0;
    if (property) {
        const FString name = property->GetName();
        if (name == TEXT("Setup") || name == TEXT("Material") || name == TEXT("NormalMapLayer"))
            bNewMaterials = 1;
        else if (name == TEXT("MinTessellationLevel") || name == TEXT("MaxTesselationLevel")) {
            if (MaxTesselationLevel < MinTessellationLevel)
                MinTessellationLevel = MaxTesselationLevel;
        } else if (name == TEXT("NumPatchesX") || name == TEXT("NumPatchesY"))
            bNewSize = 1;
        if (bNewMaterials)
            RecacheMaterials();
        if (bNewSize)
            ClearComponents();
    }

    CollisionTesselationLevel = ClampBetween(CollisionTesselationLevel, 1, MaxTesselationLevel);
    NumPatchesX = ClampBetween(NumPatchesX, 1, mostPatches);
    NumPatchesY = ClampBetween(NumPatchesY, 1, mostPatches);
    StaticLightingResolution = TerrainRoundUp(StaticLightingResolution);
    if (!bIsOverridingLightResolution && StaticLightingResolution > MaxTesselationLevel)
        StaticLightingResolution = MaxTesselationLevel;
    MaxComponentSize = ClampBetween(MaxComponentSize, 1, mostQuads / MaxTesselationLevel);

    CompactAlphaMaps();
    Allocate();
    ClearWeightMaps();
    CacheWeightMaps(0, 0, NumVerticesX - 1, NumVerticesY - 1);
    UpdateWeightMapTextures();
    for (INT i = 0; i < Layers.Num(); i++)
        if (UTerrainLayerSetup* setup = Layers(i).Setup)
            for (INT j = 0; j < setup->Materials.Num(); j++)
                if (UTerrainMaterial* material = setup->Materials(j).Material)
                    material->UpdateMappingProjection();
    if (bNewSize && IsInWorld(this))
        UpdateComponents(0);
    CacheDisplacements(NumVerticesX - 1, NumVerticesY - 1);
    CacheDecorations(0, 0, NumVerticesX - 1, NumVerticesY - 1);
    InitRBPhys();
    Super::PostEditChange(property);
}

void ATerrain::Spawned()
{
    Allocate();
    PostEditChange(nullptr);
}

void ATerrain::PostLoad()
{
    Super::PostLoad();
    // the terrain keeps its components in a list of its own
    const auto removeSections = [](TArray<UActorComponent*>& components) {
        for (INT i = 0; i < components.Num(); i++)
            if (components(i) && components(i)->IsA(UTerrainComponent::StaticClass()))
                components.Remove(i--);
    };
    removeSections(Components);
    removeSections(AllComponents);

    if (!NumPatchesX || !NumPatchesY || !MaxComponentSize) {
        MaxComponentSize = 16;
        NumPatchesX = NumSectionsX * SectionSize;
        NumPatchesY = NumSectionsY * SectionSize;
        NumVerticesX = NumPatchesX + 1;
        NumVerticesY = NumPatchesY + 1;
    }
    MinTessellationLevel = MaxTesselationLevel;

    ClearWeightMaps();
    CacheWeightMaps(0, 0, NumVerticesX - 1, NumVerticesY - 1);
    for (INT i = 0; i < Layers.Num(); i++)
        if (Layers(i).Setup)
            Layers(i).Setup->ConditionalPostLoad();
    for (INT i = 0; i < CachedMaterialCount; i++) {
        FTerrainMaterial*& material = CachedMaterials[i];
        if (!material)
            continue;
        material->InitLayerShaders();
        if (!material->ShaderMap || (!GIsCooking && !material->MaterialIds.Num())) {
            delete material;
            material = nullptr;
        }
    }
    CacheDisplacements(NumVerticesX - 1, NumVerticesY - 1);

    // 824bf088
    const auto hasPatches = [this](const UTerrainComponent* component) {
        for (INT y = 0; y < component->SectionSizeY; y++)
            for (INT x = 0; x < component->SectionSizeX; x++)
                if (!IsHole(this, component->SectionBaseX + x, component->SectionBaseY + y))
                    return true;
        return false;
    };
    if (GIsGame)
        for (INT i = 0; i < TerrainComponents.Num(); i++)
            if (TerrainComponents(i) && !hasPatches(TerrainComponents(i)))
                TerrainComponents(i) = nullptr;
}

void ATerrain::PreSave()
{
    for (INT i = 0; i < CachedMaterialCount; i++)
        if (CachedMaterials[i])
            CachedMaterials[i]->UpdateMaterialIds();
}

void ATerrain::BeginDestroy()
{
    Super::BeginDestroy();
    for (INT i = 0; i < WeightedMaterials.Num(); i += 4)
        if (i / 4 < WeightedTextureMaps.Num() && WeightedTextureMaps(i / 4) && WeightedTextureMaps(i / 4)->Resource)
            WeightedTextureMaps(i / 4)->ReleaseResource();
    if (!ReleaseResourcesFence)
        ReleaseResourcesFence = new INT(0);
    BeginFence(*static_cast<INT*>(ReleaseResourcesFence));
}
UBOOL ATerrain::IsReadyForFinishDestroy() { return !ReleaseResourcesFence || !*static_cast<INT*>(ReleaseResourcesFence); }
void ATerrain::FinishDestroy()
{
    for (INT i = 0; i < CachedMaterialCount; i++)
        delete CachedMaterials[i];
    delete[] CachedMaterials;
    CachedMaterials = nullptr;
    GetWeightedMaterials(this).Empty();
    delete static_cast<INT*>(ReleaseResourcesFence);
    ReleaseResourcesFence = nullptr;
    ClearComponents();
    Super::FinishDestroy();
}

void ATerrain::AddReferencedObjects(TArray<UObject*>& objects)
{
    const TArray<FTerrainWeightedMaterial>& materials = GetWeightedMaterials(this);
    for (INT i = 0; i < materials.Num(); i++) {
        AddReferencedObject(objects, materials(i).Terrain);
        AddReferencedObject(objects, materials(i).Material);
    }
}

void ATerrain::ClearComponents()
{
    FlushRendering();
    Super::ClearComponents();
    for (INT i = 0; i < TerrainComponents.Num(); i++)
        if (TerrainComponents(i))
            TerrainComponents(i)->ConditionalDetach();
    ForEachDecoration(this, [](FTerrainDecoration&, FTerrainDecorationInstance& instance) { instance.Component->ConditionalDetach(); });
}

static void AttachOrMove(ATerrain* terrain, UActorComponent* component, const FMatrix& transform)
{
    if (component->bAttached)
        component->ConditionalUpdateTransform(transform);
    else
        component->ConditionalAttach(GWorld->Scene, terrain, transform);
}

void ATerrain::UpdateComponents(UBOOL bCollisionUpdate)
{
    Super::UpdateComponents(bCollisionUpdate);
    const FMatrix localToWorld = LocalToWorld();
    for (INT i = 0; i < TerrainComponents.Num(); i++)
        if (TerrainComponents(i))
            AttachOrMove(this, TerrainComponents(i), localToWorld);
    UpdateDecorationComponents();
}

// 824bc488: puts the decorations on the surface, turned towards the slope as far as the decoration wants
void ATerrain::UpdateDecorationComponents()
{
    const FMatrix localToWorld = LocalToWorld();
    ForEachDecoration(this, [&](FTerrainDecoration& decoration, FTerrainDecorationInstance& instance) {
        const INT x = static_cast<INT>(instance.X), y = static_cast<INT>(instance.Y);
        const INT subX = static_cast<INT>((instance.X - x) * MaxTesselationLevel);
        const INT subY = static_cast<INT>((instance.Y - y) * MaxTesselationLevel);
        const FTerrainPatch patch = GetPatch(this, x, y);
        const FVector location = TransformPoint(localToWorld, GetCollisionVertex(this, patch, x, y, subX, subY, MaxTesselationLevel));

        const auto& h = patch.Heights;
        const FLOAT fx = static_cast<FLOAT>(subX) / MaxTessellation, fy = static_cast<FLOAT>(subY) / MaxTessellation;
        const auto blend = [&](FLOAT a, FLOAT b, FLOAT c, FLOAT d) {
            const FLOAT low = (b - a) * fx + a;
            return (((d - c) * fx + c) - low) * fy + low;
        };
        const FLOAT slopeX = blend(h[2][1] - h[0][1], h[3][1] - h[1][1], h[2][2] - h[0][2], h[3][2] - h[1][2]) * TerrainZScale;
        const FLOAT slopeY = blend(h[1][2] - h[1][0], h[2][2] - h[2][0], h[1][3] - h[1][1], h[2][3] - h[2][1]) * TerrainZScale;
        const FVector alongSlope = SafeNormal(MakeVector(slopeY * slopeY + 1.f, -(slopeX * slopeY), slopeX));
        const FVector level = SafeNormal(TransformNormal(localToWorld, MakeVector(1.f, 0.f, 0.f)));
        const FLOAT amount = decoration.SlopeRotationBlend;
        const FLOAT slopeBlend = amount < 0.f ? 0.f : amount < 1.f ? amount : 1.f;
        const FVector direction = SafeNormal((alongSlope - level) * slopeBlend + level);

        const FLOAT s = instance.Scale;
        const FMatrix scale{{s, 0.f, 0.f, 0.f}, {0.f, s, 0.f, 0.f}, {0.f, 0.f, s, 0.f}, {0.f, 0.f, 0.f, 1.f}};
        FRotator yaw{};
        yaw.Yaw = instance.Yaw;
        FMatrix translation = MatrixIdentity;
        MatrixRow(translation, 3) = location;
        AttachOrMove(this, instance.Component,
                     MakeRotationMatrix(yaw) * MakeRotationMatrix(VectorRotation(direction)) * scale * translation);
    });
}

void ATerrain::UpdatePatchBounds(INT minX, INT minY, INT maxX, INT maxY)
{
    for (INT i = 0; i < TerrainComponents.Num(); i++) {
        UTerrainComponent* component = TerrainComponents(i);
        if (component && minX <= component->SectionBaseX + component->SectionSizeX && component->SectionBaseX <= maxX
            && minY <= component->SectionBaseY + component->SectionSizeY && component->SectionBaseY <= maxY)
            component->BuildPatchBounds();
    }
}

void ATerrain::CacheLighting(const FLightingCacheOptions& options)
{
    const auto text = [](const TCHAR* key) { return Localize(TEXT("UnrealEd"), key, TEXT("UnrealEd")); };
    const FString progress = text(TEXT("RaytracingTerrainF"));
    const auto update = [&](INT i) { GWarn->StatusUpdate(i, TerrainComponents.Num(), *Printf(*progress, i)); };
    UBOOL bCancelled = 0;
    GWarn->BeginSlowTask(*text(TEXT("RaytracingTerrain")), 1);
    update(0);
    for (INT i = 0; i < TerrainComponents.Num(); i++) {
        bCancelled = GEngine->GetMapBuildCancelled();
        if (bCancelled)
            break;
        update(i);
        if (TerrainComponents(i))
            TerrainComponents(i)->CacheLighting(options);
    }
    GWarn->EndSlowTask();
    if (bCancelled)
        return;

    GWarn->BeginSlowTask(*text(TEXT("CachingDecoLayerLighting")), 1);
    for (INT i = 0; i < DecoLayers.Num() && !GEngine->GetMapBuildCancelled(); i++) {
        GWarn->StatusUpdate(i, DecoLayers.Num(), *Printf(*text(TEXT("CachingDecoLayerLightingF")), i, DecoLayers.Num()));
        for (INT j = 0; j < DecoLayers(i).Decorations.Num(); j++)
            for (INT k = 0; k < DecoLayers(i).Decorations(j).Instances.Num(); k++)
                DecoLayers(i).Decorations(j).Instances(k).Component->CacheLighting(options);
    }
    GWarn->EndSlowTask();
}

void ATerrain::InvalidateLightingCache()
{
    FlushRendering();
    Super::InvalidateLightingCache();
    for (INT i = 0; i < TerrainComponents.Num(); i++)
        if (TerrainComponents(i))
            TerrainComponents(i)->InvalidateLightingCache();
    ForEachDecoration(this, [](FTerrainDecoration&, FTerrainDecorationInstance& instance) { instance.Component->InvalidateLightingCache(); });
}

// 824beb18: throws the decorations of this part away and scatters new ones. the seed keeps them in the same places.
void ATerrain::CacheDecorations(INT minX, INT minY, INT maxX, INT maxY)
{
    const auto isInside = [&](FLOAT x, FLOAT y) { return x >= minX && x <= maxX && y >= minY && y <= maxY; };
    for (INT i = 0; i < DecoLayers.Num(); i++) {
        FTerrainDecoLayer& layer = DecoLayers(i);
        for (INT j = 0; j < layer.Decorations.Num(); j++) {
            FTerrainDecoration& decoration = layer.Decorations(j);
            for (INT k = 0; k < decoration.Instances.Num(); k++)
                if (isInside(decoration.Instances(k).X, decoration.Instances(k).Y)) {
                    decoration.Instances(k).Component->ConditionalDetach();
                    decoration.Instances.Remove(k--);
                }
            if (!decoration.Factory || !decoration.Factory->FactoryIsValid())
                continue;

            DWORD seed = decoration.RandSeed; // 82bf7a78
            const auto random = [&seed] {
                seed = seed * 0xbb38435 + 0x3619636b;
                const DWORD bits = (seed & 0x7fffff) | 0x3f800000;
                FLOAT value;
                std::memcpy(&value, &bits, sizeof(value));
                return value - 1.f;
            };
            for (INT left = static_cast<INT>(NumPatchesY * NumPatchesX * decoration.Density); left; left--) {
                const FLOAT x = random() * NumVerticesX, y = random() * NumVerticesY;
                const FLOAT scale = random(), yaw = random() * 65536.f, chance = random() * 255.f;
                const INT column = static_cast<INT>(x), row = static_cast<INT>(y);
                if (!(chance <= Alpha(layer.AlphaMapIndex, column, row)) || !isInside(x, y) || IsHole(this, column, row))
                    continue;
                FTerrainDecorationInstance instance;
                instance.Component = decoration.Factory->CreatePrimitiveComponent(this);
                instance.X = x;
                instance.Y = y;
                instance.Scale = (decoration.MaxScale - decoration.MinScale) * scale + decoration.MinScale;
                instance.Yaw = static_cast<INT>(yaw);
                decoration.Instances.AddItem(instance);
            }
        }
    }
    UpdateDecorationComponents();
}
