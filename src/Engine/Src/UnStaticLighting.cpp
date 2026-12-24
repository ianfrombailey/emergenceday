// the samples of light and shadow maps, and the lights that are built into them.
#include "UnStaticLighting.h"
#include "UnSkeletalMesh.h"
#include "UnWorld.h"
#include <cmath>

const FVector LightMapBasis[NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS] = {
    MakeVector(0.f, std::sqrt(6.f) * (1.f / 3.f), 1.f / std::sqrt(3.f)),
    MakeVector(-1.f / std::sqrt(2.f), -1.f / std::sqrt(6.f), 1.f / std::sqrt(3.f)),
    MakeVector(1.f / std::sqrt(2.f), -1.f / std::sqrt(6.f), 1.f / std::sqrt(3.f)),
};
TIndirectArray<FShadowMapAllocation> PendingShadowMaps;

// 82528af8
void FLightSample::AddLight(const FLinearColor& intensity, const FVector& direction)
{
    constexpr FLOAT scale = 1.5f, maximum = 16.f;
    const auto add = [](FLOAT& value, FLOAT light, FLOAT weight) {
        value = weight * light + value;
        if (value - maximum >= 0.f)
            value = maximum;
    };
    for (INT i = 0; i < NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS; i++) {
        const FLOAT dot = Dot(LightMapBasis[i], direction);
        const FLOAT weight = -dot >= 0.f ? 0.f : dot;
        add(Coefficients[i].X, intensity.R * scale, weight);
        add(Coefficients[i].Y, intensity.G * scale, weight);
        add(Coefficients[i].Z, intensity.B * scale, weight);
    }
}

FLightMapData2D::FLightMapData2D(INT sizeX, INT sizeY) : SizeX(sizeX), SizeY(sizeY) { Data.AddZeroed(sizeX * sizeY); }

FShadowMapData2D::FShadowMapData2D(INT sizeX, INT sizeY) : SizeX(sizeX), SizeY(sizeY) { Data.AddZeroed(sizeX * sizeY); }

UShadowMap2D* CreateShadowMap2D(UObject* outer, const FShadowMapData2D& data, const FGuid& lightGuid, const UMaterialInstance* material)
{
    auto* const shadowMap = static_cast<UShadowMap2D*>(UObject::StaticConstructObject(UShadowMap2D::StaticClass(), outer));
    shadowMap->LightGuid = lightGuid;

    FShadowMapAllocation& allocation = PendingShadowMaps.Add();
    allocation.ShadowMap = shadowMap;
    allocation.Material = material;
    allocation.Outer = shadowMap->Outer;
    allocation.LightGuid = lightGuid;
    allocation.SizeX = data.SizeX;
    allocation.SizeY = data.SizeY;
    allocation.Data.Empty(data.SizeX * data.SizeY);
    for (INT i = 0; i < data.SizeX * data.SizeY; i++) {
        const FShadowSample& sample = data.Data(i);
        // shadows are kept with a gamma of 2.2
        const INT visibility = static_cast<INT>(static_cast<FLOAT>(std::pow(static_cast<double>(sample.Visibility), 1. / 2.2)) * 255.f);
        allocation.Data.AddItem({static_cast<BYTE>(visibility < 0 ? 0 : visibility < 255 ? visibility : 255),
            static_cast<BYTE>(sample.bIsMapped ? 255 : 0)});
    }
    return shadowMap;
}

FLightMap* CreateLightMap1D(UObject* owner, FLightMapData1D& data)
{
    auto* const lightMap = new FLightMap1D;
    lightMap->Owner = owner;
    lightMap->LightGuids = data.LightGuids;

    const auto getChannels = [](FLightSample& sample) { return &sample.Coefficients[0].X; };
    constexpr INT numChannels = NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS * 3;
    FLOAT maximums[numChannels] = {}, scales[numChannels];
    for (INT i = 0; i < data.Data.Num(); i++)
        for (INT k = 0; k < numChannels; k++) {
            FLOAT& channel = getChannels(data.Data(i))[k];
            channel = static_cast<FLOAT>(std::pow(static_cast<double>(channel), 1. / 2.2));
            maximums[k] = maximums[k] - channel >= 0.f ? maximums[k] : channel;
        }
    for (INT k = 0; k < numChannels; k++)
        scales[k] = 255.f / maximums[k];
    for (INT i = 0; i < NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS; i++)
        lightMap->ScaleVectors[i] = MakeVector(maximums[3 * i], maximums[3 * i + 1], maximums[3 * i + 2]);

    // a channel without light gives nan, which the console packs as 0
    const auto pack = [](FLOAT value) { return value == value ? static_cast<BYTE>(static_cast<INT>(value)) : static_cast<BYTE>(0); };
    auto& bulkData = lightMap->DirectionalSamples;
    bulkData.Lock();
    auto* const samples = static_cast<FQuantizedDirectionalLightSample*>(bulkData.Realloc(data.Data.Num()));
    for (INT i = 0; i < data.Data.Num(); i++)
        for (INT k = 0; k < NUM_DIRECTIONAL_LIGHTMAP_COEFFICIENTS; k++) {
            const FVector& coefficient = data.Data(i).Coefficients[k];
            FColor& color = samples[i].Coefficients[k];
            color.R = pack(coefficient.X * scales[3 * k]);
            color.G = pack(coefficient.Y * scales[3 * k + 1]);
            color.B = pack(coefficient.Z * scales[3 * k + 2]);
            color.A = 0;
        }
    bulkData.Unlock();
    lightMap->InitResources();
    return lightMap;
}

UShadowMap1D* CreateShadowMap1D(UObject* outer, const FGuid& lightGuid, const TArray<FLOAT>&)
{
    auto* const shadowMap = static_cast<UShadowMap1D*>(UObject::StaticConstructObject(UShadowMap1D::StaticClass(), outer));
    shadowMap->LightGuid = lightGuid;
    BeginInitResource(shadowMap);
    return shadowMap;
}

void GetRelevantLights(UPrimitiveComponent* primitive, UBOOL bOnlyStatic, TArray<ULightComponent*>& lights)
{
    const auto isInWorld = [](AActor* actor) {
        for (INT i = 0; i < GWorld->Levels.Num(); i++)
            for (INT k = 0; k < GWorld->Levels(i)->Actors.Num(); k++)
                if (GWorld->Levels(i)->Actors(k) == actor)
                    return true;
        return false;
    };
    for (FObjectIterator it(ULightComponent::StaticClass()); it; ++it) {
        auto* const light = static_cast<ULightComponent*>(*it);
        const bool bInWorld = light->Owner && isInWorld(light->Owner);
        const bool bStatic = (light->UseDirectLightMap || light->HasProjectedShadowing(primitive)) && light->HasStaticShadowing();
        if (bInWorld && light->AffectsPrimitive(primitive) && (!bOnlyStatic || bStatic) && !light->IsA(USkyLightComponent::StaticClass()))
            lights.AddItem(light);
    }
}
