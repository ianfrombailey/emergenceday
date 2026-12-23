// particle modules: which part of a texture with several images a particle shows, and the axis sprites are locked to.
#include "UnParticle.h"
#include "EngineEnums.h"
#include <cmath>

// in every particle at SubUVDataOffset of the instance. with bDirectUV the images are a position and a size in the texture.
struct FSubUVSpritePayload {
    FLOAT Interp; // the share of the second image
    FLOAT ImageH, ImageV;
    FLOAT Image2H, Image2V;
    FLOAT RandomImageTime; // when the last random image was picked
};
struct FSubUVMeshPayload {
    FLOAT OffsetU, OffsetV;
};

template<class Payload>
static Payload& SubUVPayload(const FEmitterInstance* owner, FBaseParticle& particle)
{
    return *reinterpret_cast<Payload*>(reinterpret_cast<BYTE*>(&particle) + owner->SubUVDataOffset);
}
static UParticleModuleRequired* RequiredModule(FEmitterInstance* owner)
{
    return owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule;
}
static bool IsRandom(BYTE method) { return method == PSUVIM_Random || method == PSUVIM_Random_Blend; }
static bool IsLinear(BYTE method) { return method == PSUVIM_Linear || method == PSUVIM_Linear_Blend; }

template<class F>
static void ForEachLiveParticle(FEmitterInstance* owner, F f)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        if (!(particle.RelativeTime > 1.f))
            f(particle);
    });
}

// how the images are shown: sprites and meshes keep different payloads, other types none
enum ESubUVTarget { SUBUV_None, SUBUV_Sprite, SUBUV_Mesh };
static ESubUVTarget GetTarget(FEmitterInstance* owner)
{
    const UParticleLODLevel* level = owner->SpriteTemplate->GetCurrentLODLevel(owner);
    if (level->RequiredModule->InterpolationMethod == PSUVIM_None)
        return SUBUV_None;
    if (!level->TypeDataModule)
        return SUBUV_Sprite;
    return Cast<UParticleModuleTypeDataMesh>(level->TypeDataModule) ? SUBUV_Mesh : SUBUV_None;
}

// the image after h, v in rows from the left
static void SetImages(FSubUVSpritePayload& payload, const UParticleModuleRequired& required, INT h, INT v, bool next)
{
    INT h2 = h, v2 = v;
    if (next) {
        if (h == required.SubImages_Horizontal - 1) {
            h2 = 0;
            v2 = v == required.SubImages_Vertical - 1 ? 0 : v + 1;
        } else
            h2 = h + 1;
    }
    payload.ImageH = static_cast<FLOAT>(h);
    payload.ImageV = static_cast<FLOAT>(v);
    payload.Image2H = static_cast<FLOAT>(h2);
    payload.Image2V = static_cast<FLOAT>(v2);
}

// ---- the image by its index

// 824d7dc0
void UParticleModuleSubUV::Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime)
{
    const ESubUVTarget target = GetTarget(owner);
    if (target == SUBUV_Sprite)
        SpawnSprite(owner, offset, spawnTime);
    else if (target == SUBUV_Mesh)
        SpawnMesh(owner, offset, spawnTime);
}
// 824d8028
void UParticleModuleSubUV::Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime)
{
    const UParticleModuleRequired* required = RequiredModule(owner);
    if (IsRandom(required->InterpolationMethod) && required->RandomImageChanges == 0)
        return;
    const ESubUVTarget target = GetTarget(owner);
    if (target == SUBUV_Sprite)
        UpdateSprite(owner, offset, deltaTime);
    else if (target == SUBUV_Mesh)
        UpdateMesh(owner, offset, deltaTime);
}
void UParticleModuleSubUV::SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT)
{
    Spawn(owner, offset, spawnTime);
}
void UParticleModuleSubUV::UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT)
{
    Update(owner, offset, deltaTime);
}
// 824d8570: true when the image goes over into the next one. interp stays as it was when no new random image is due.
UBOOL UParticleModuleSubUV::DetermineImageIndex(FEmitterInstance* owner, FBaseParticle& particle, BYTE method, INT& image, FLOAT& interp)
{
    const UParticleModuleRequired* required = RequiredModule(owner);
    FSubUVSpritePayload& payload = SubUVPayload<FSubUVSpritePayload>(owner, particle);
    const INT count = required->SubImages_Vertical * required->SubImages_Horizontal;
    image = appTrunc(payload.ImageV * required->SubImages_Horizontal + payload.ImageH);
    if (IsLinear(method)) {
        const FLOAT position = GetValue(SubImageIndex, particle.RelativeTime, owner->Component);
        image = appTrunc(position);
        image = image < 0 ? 0 : image < count - 1 ? image : count - 1;
        const FLOAT whole = static_cast<FLOAT>(image);
        interp = method == PSUVIM_Linear ? 0.f : position <= whole ? whole - position : position - whole;
        return 1;
    }
    if (IsRandom(method)) {
        if (required->RandomImageTime == 0.f || required->RandomImageTime < particle.RelativeTime - payload.RandomImageTime
            || payload.RandomImageTime == 0.f) {
            payload.RandomImageTime = particle.RelativeTime;
            interp = DistributionRand();
            image = appTrunc(count * interp);
        }
        if (method == PSUVIM_Random)
            interp = 0.f;
        return 0;
    }
    interp = 0.f;
    image = 0;
    return 1;
}
// 824d7e78
void UParticleModuleSubUV::SpawnSprite(FEmitterInstance* owner, INT, FLOAT)
{
    UParticleModuleRequired* required = RequiredModule(owner);
    required->bDirectUV = 0;
    FBaseParticle& particle = *owner->GetNewParticle();
    INT image;
    FLOAT interp = 0.f;
    const UBOOL next = DetermineImageIndex(owner, particle, required->InterpolationMethod, image, interp);
    FSubUVSpritePayload& payload = SubUVPayload<FSubUVSpritePayload>(owner, particle);
    payload.Interp = interp;
    SetImages(payload, *required, image % required->SubImages_Horizontal, image / required->SubImages_Horizontal, next);
}
// 824d8100
void UParticleModuleSubUV::UpdateSprite(FEmitterInstance* owner, INT, FLOAT)
{
    UParticleModuleRequired* required = RequiredModule(owner);
    required->bDirectUV = 0;
    const BYTE method = required->InterpolationMethod;
    FLOAT interp = 0.f;
    ForEachLiveParticle(owner, [&](FBaseParticle& particle) {
        INT image;
        const UBOOL next = DetermineImageIndex(owner, particle, method, image, interp);
        FSubUVSpritePayload& payload = SubUVPayload<FSubUVSpritePayload>(owner, particle);
        payload.Interp = interp;
        SetImages(payload, *required, image % required->SubImages_Horizontal, image / required->SubImages_Horizontal, next);
    });
}
// 824d8300
void UParticleModuleSubUV::UpdateMesh(FEmitterInstance* owner, INT, FLOAT)
{
    UParticleModuleRequired* required = RequiredModule(owner);
    required->bDirectUV = 0;
    const BYTE method = required->InterpolationMethod;
    const INT count = required->SubImages_Horizontal * required->SubImages_Vertical;
    const FLOAT width = 1.f / required->SubImages_Horizontal;
    const FLOAT height = 1.f / required->SubImages_Vertical;
    ForEachLiveParticle(owner, [&](FBaseParticle& particle) {
        INT image = 0;
        if (IsLinear(method)) {
            image = appTrunc(GetValue(SubImageIndex, particle.RelativeTime, owner->Component));
            image = image < 0 ? 0 : image < count - 1 ? image : count - 1;
        } else if (IsRandom(method))
            image = appTrunc(DistributionRand() * count);
        FSubUVMeshPayload& payload = SubUVPayload<FSubUVMeshPayload>(owner, particle);
        payload.OffsetV = (image / required->SubImages_Horizontal) * height;
        payload.OffsetU = (image % required->SubImages_Horizontal) * width;
    });
}

// ---- a position and a size in the texture

void UParticleModuleSubUVDirect::Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime)
{
    const ESubUVTarget target = GetTarget(owner);
    if (target == SUBUV_Sprite)
        UpdateSprite(owner, offset, deltaTime);
    else if (target == SUBUV_Mesh)
        UpdateMesh(owner, offset, deltaTime);
}
void UParticleModuleSubUVDirect::UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT)
{
    Update(owner, offset, deltaTime);
}
// 824d8d40
void UParticleModuleSubUVDirect::UpdateSprite(FEmitterInstance* owner, INT, FLOAT)
{
    RequiredModule(owner)->bDirectUV = 1;
    ForEachLiveParticle(owner, [&](FBaseParticle& particle) {
        const FVector position = GetValue(SubUVPosition, particle.RelativeTime, owner->Component);
        const FVector size = GetValue(SubUVSize, particle.RelativeTime, owner->Component);
        FSubUVSpritePayload& payload = SubUVPayload<FSubUVSpritePayload>(owner, particle);
        payload.Interp = 0.f;
        payload.ImageH = position.X;
        payload.ImageV = position.Y;
        payload.Image2H = size.X;
        payload.Image2V = size.Y;
    });
}
// 824d8e58
void UParticleModuleSubUVDirect::UpdateMesh(FEmitterInstance* owner, INT, FLOAT)
{
    UParticleModuleRequired* required = RequiredModule(owner);
    required->bDirectUV = 1;
    const FLOAT width = 1.f / required->SubImages_Horizontal;
    const FLOAT height = 1.f / required->SubImages_Vertical;
    ForEachLiveParticle(owner, [&](FBaseParticle& particle) {
        const FVector position = GetValue(SubUVPosition, particle.RelativeTime, owner->Component);
        // the size is taken from the distribution but meshes do not use it, a random one still moves the seed
        GetValue(SubUVSize, particle.RelativeTime, owner->Component);
        FSubUVMeshPayload& payload = SubUVPayload<FSubUVMeshPayload>(owner, particle);
        payload.OffsetU = position.X * width;
        payload.OffsetV = position.Y * height;
    });
}

// ---- the image by its column and row

void UParticleModuleSubUVSelect::Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime)
{
    const ESubUVTarget target = GetTarget(owner);
    if (target == SUBUV_Sprite)
        UpdateSprite(owner, offset, deltaTime);
    else if (target == SUBUV_Mesh)
        UpdateMesh(owner, offset, deltaTime);
}
void UParticleModuleSubUVSelect::UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT)
{
    Update(owner, offset, deltaTime);
}
// the column and the row. a random one of both is out of all the images, as in the original
static void SelectImage(const FRawDistributionVector& select, FEmitterInstance* owner, const FBaseParticle& particle, BYTE method,
                        INT count, INT& h, INT& v)
{
    h = v = 0;
    if (IsLinear(method)) {
        const FVector image = GetValue(select, particle.RelativeTime, owner->Component);
        h = appTrunc(image.X);
        v = appTrunc(image.Y);
    } else if (IsRandom(method)) {
        h = appTrunc(DistributionRand() * count);
        v = appTrunc(DistributionRand() * count);
    }
}
// 824d87c8
void UParticleModuleSubUVSelect::UpdateSprite(FEmitterInstance* owner, INT, FLOAT)
{
    UParticleModuleRequired* required = RequiredModule(owner);
    required->bDirectUV = 0;
    const BYTE method = required->InterpolationMethod;
    const INT count = required->SubImages_Horizontal * required->SubImages_Vertical;
    ForEachLiveParticle(owner, [&](FBaseParticle& particle) {
        INT h, v;
        SelectImage(SubImageSelect, owner, particle, method, count, h, v);
        FSubUVSpritePayload& payload = SubUVPayload<FSubUVSpritePayload>(owner, particle);
        payload.Interp = 0.f;
        SetImages(payload, *required, h, v, true);
    });
}
// 824d8a90
void UParticleModuleSubUVSelect::UpdateMesh(FEmitterInstance* owner, INT, FLOAT)
{
    UParticleModuleRequired* required = RequiredModule(owner);
    required->bDirectUV = 0;
    const BYTE method = required->InterpolationMethod;
    const INT count = required->SubImages_Horizontal * required->SubImages_Vertical;
    const FLOAT width = 1.f / required->SubImages_Horizontal;
    const FLOAT height = 1.f / required->SubImages_Vertical;
    ForEachLiveParticle(owner, [&](FBaseParticle& particle) {
        INT h, v;
        SelectImage(SubImageSelect, owner, particle, method, count, h, v);
        FSubUVMeshPayload& payload = SubUVPayload<FSubUVMeshPayload>(owner, particle);
        payload.OffsetU = h * width;
        payload.OffsetV = v * height;
    });
}

// ---- orientation

// 824d6368
void UParticleModuleOrientationAxisLock::SetLockAxis(BYTE lockFlags) { LockAxisFlags = lockFlags; }

// 824d8f90: one empty function for sprites and meshes in the original
void UParticleModuleSubUVDirect::UpdateSpriteLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule*, FLOAT)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
}
void UParticleModuleSubUVDirect::UpdateMeshLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule*, FLOAT)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
}

// 824d8d08: one empty function for sprites and meshes in the original
void UParticleModuleSubUVSelect::UpdateSpriteLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule*, FLOAT)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
}
void UParticleModuleSubUVSelect::UpdateMeshLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule*, FLOAT)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
}
