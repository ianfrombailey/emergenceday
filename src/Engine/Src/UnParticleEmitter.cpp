// particle systems, emitters and their levels of detail: loading, conversion of older packages and making the instances.
#include "UnParticle.h"
#include "UnLinker.h"
#include "UnStaticMesh.h"

constexpr INT LOWEST_LOD_SETTING = 100;
constexpr FLOAT DEGREES_TO_TURNS = 0.002777778f;
constexpr FLOAT DEFAULT_LOD_PERCENTAGE = 10.f; // 82bb8440, of the highest level's values
constexpr FLOAT DEFAULT_LOD_DISTANCE = 2500.f;

template<class T>
static T* DuplicateInPlace(T* source)
{
    return static_cast<T*>(UObject::StaticDuplicateObject(source, source, source->Outer, TEXT("None")));
}

// ---- levels of detail

// 8244a5a8
void UParticleLODLevel::UpdateModuleLists()
{
    SpawnModules.Empty();
    UpdateModules.Empty();
    INT typeDataIndex = -1;
    for (INT i = 0; i < Modules.Num(); i++) {
        UParticleModule* module = Modules(i);
        if (!module)
            continue;
        if (module->bSpawnModule)
            SpawnModules.AddItem(module);
        if (module->bUpdateModule)
            UpdateModules.AddItem(module);
        if (module->IsA(UParticleModuleTypeDataBase::StaticClass())) {
            TypeDataModule = module;
            if (!module->bSpawnModule && !module->bUpdateModule)
                typeDataIndex = i;
        }
    }
    if (typeDataIndex != -1)
        Modules.Remove(typeDataIndex);
}

// a copy of the module that belongs to the lower level only
static UBOOL CopyModule(UParticleModule*& result, UParticleModule* source, FLOAT percentage, UBOOL bGenerateModuleData)
{
    UParticleModule* copy = Cast<UParticleModule>(DuplicateInPlace(source));
    if (!copy)
        return 1;
    copy->bEditable = 0;
    result = copy;
    return !bGenerateModuleData || copy->GenerateLODModuleValues(source, percentage);
}

// 8244a778
UBOOL UParticleLODLevel::GenerateFromLODLevel(UParticleLODLevel* source, FLOAT percentage, UBOOL bGenerateModuleData)
{
    if (Modules.Num() > 0)
        return 0;
    UBOOL result = 1;
    Modules.AddZeroed(source->Modules.Num());
    UParticleModule* required = RequiredModule;
    if (!CopyModule(required, source->RequiredModule, percentage, bGenerateModuleData))
        result = 0;
    RequiredModule = static_cast<UParticleModuleRequired*>(required);
    if (source->TypeDataModule && !CopyModule(TypeDataModule, source->TypeDataModule, percentage, bGenerateModuleData))
        result = 0;
    for (INT i = 0; i < source->Modules.Num(); i++)
        if (source->Modules(i) && !CopyModule(Modules(i), source->Modules(i), percentage, bGenerateModuleData))
            result = 0;
    return result;
}

// 8244aca0: between a higher level and the lowest one
UBOOL UParticleLODLevel::GenerateFromBoundingLODLevels(UParticleLODLevel* high, UParticleLODLevel* low)
{
    if (Modules.Num() > 0)
        return 0;
    UBOOL result = 1;
    const FLOAT percentage = static_cast<FLOAT>(LevelSetting) / static_cast<FLOAT>(LOWEST_LOD_SETTING - high->LevelSetting) * 100.f;
    Modules.AddZeroed(high->Modules.Num());
    UParticleModule* required = RequiredModule;
    if (!CopyModule(required, high->RequiredModule, percentage, 1))
        result = 0;
    RequiredModule = static_cast<UParticleModuleRequired*>(required);
    for (INT i = 0; i < high->Modules.Num(); i++)
        if (!CopyModule(Modules(i), high->Modules(i), percentage, 1))
            result = 0;
    return result;
}

// 8244a990: how many particles can be alive at once, from the rate, the bursts and the longest life
INT UParticleLODLevel::CalculateMaxActiveParticleCount()
{
    const UParticleModuleRequired& required = *RequiredModule;
    FLOAT duration = required.EmitterDuration;
    if (required.bEmitterDurationUseRange) {
        duration = (duration - required.EmitterDurationLow) + required.EmitterDurationLow;
        if (required.EmitterLoops == 0 && !required.bDelayFirstLoopOnly)
            duration = required.EmitterDelay + duration;
    }

    FLOAT lifetime = 0.f;
    for (INT i = 0; i < Modules.Num(); i++)
        if (UParticleModuleLifetime* module = Cast<UParticleModuleLifetime>(Modules(i)))
            lifetime += module->GetMaxLifetime();
    for (INT i = 0; i < Modules.Num(); i++)
        if (const UParticleModuleUberRainDrops* rain = Cast<UParticleModuleUberRainDrops>(Modules(i)))
            lifetime += rain->LifetimeMax;

    FLOAT minRate = 0.f, maxRate = 0.f;
    if (required.SpawnRate.LookupTable.Num() == 0) {
        required.SpawnRate.Distribution->GetOutRange(minRate, maxRate);
    } else {
        // the first two numbers of a baked table are its range
        minRate = required.SpawnRate.LookupTable(0);
        maxRate = required.SpawnRate.LookupTable(1);
    }
    INT burst = 0;
    for (INT i = 0; i < required.BurstList.Num(); i++)
        burst += required.BurstList(i).Count;

    FLOAT time = duration;
    if (required.EmitterLoops < 1) {
        if (lifetime > 0.f)
            time = lifetime;
    } else if (lifetime > 0.f && duration < lifetime) {
        time = static_cast<FLOAT>(required.EmitterLoops) * duration;
    }
    PeakActiveParticles = appTrunc(static_cast<FLOAT>(std::floor(static_cast<DOUBLE>(maxRate * time)))) + burst + 2;
    return PeakActiveParticles;
}

// ---- emitters

// 8244ae58
void UParticleEmitter::UpdateModuleLists()
{
    for (INT i = 0; i < LODLevels.Num(); i++)
        if (LODLevels(i))
            LODLevels(i)->UpdateModuleLists();
}
// 8244b990
UBOOL UParticleEmitter::CalculateMaxActiveParticleCount()
{
    for (INT i = 0; i < LODLevels.Num(); i++)
        if (LODLevels(i))
            LODLevels(i)->CalculateMaxActiveParticleCount();
    return 1;
}
// 8244b6c0: the levels on both sides of a setting, the same one twice when it has the setting
void UParticleEmitter::GetLODLevels(INT setting, UParticleLODLevel*& level, UParticleLODLevel*& lower) const
{
    INT below = LOWEST_LOD_SETTING + 1, above = LOWEST_LOD_SETTING + 1;
    level = nullptr;
    lower = nullptr;
    for (INT i = 0; i < LODLevels.Num(); i++) {
        UParticleLODLevel* candidate = LODLevels(i);
        if (!candidate)
            continue;
        const INT difference = candidate->LevelSetting - setting;
        if (difference == 0) {
            level = lower = candidate;
            below = above = 0;
        } else if (difference < 0) {
            if (-difference < below) {
                level = candidate;
                below = -difference;
            }
        } else if (difference < above) {
            lower = candidate;
            above = difference;
        }
    }
}

// 8244b760: gives an emitter with one level the lowest one
UBOOL UParticleEmitter::AutogenerateLowestLODLevel(UBOOL bDuplicateHighest)
{
    for (INT i = 0; i < LODLevels.Num(); i++)
        if (LODLevels(i) && LODLevels(i)->LevelSetting == LOWEST_LOD_SETTING)
            return 1;
    if (LODLevels.Num() != 1)
        return 0;
    LODLevels.AddZeroed(1);
    UParticleLODLevel* level = static_cast<UParticleLODLevel*>(StaticConstructObject(UParticleLODLevel::StaticClass(), this));
    LODLevels(1) = level;
    level->Level = 1;
    level->LevelSetting = LOWEST_LOD_SETTING;
    level->PeakActiveParticles = 0;
    level->ConvertedModules = 1;

    UParticleLODLevel* highest = LODLevels(0);
    // beams and trails keep all their values
    const UObject* typeData = highest->TypeDataModule;
    const UBOOL keepValues = bDuplicateHighest == 1
        || (typeData && (typeData->IsA(UParticleModuleTypeDataTrail2::StaticClass()) || typeData->IsA(UParticleModuleTypeDataBeam2::StaticClass())));
    return level->GenerateFromLODLevel(highest, keepValues ? 100.f : DEFAULT_LOD_PERCENTAGE) != 0;
}

template<class T>
static void ScaleCurve(T* curve, const FLOAT (&scale)[3])
{
    const INT keys = curve->GetNumKeys();
    const INT subCurves = curve->GetNumSubCurves();
    for (INT key = 0; key < keys; key++)
        for (INT sub = 0; sub < subCurves; sub++) {
            const FLOAT value = curve->GetKeyOut(sub, key);
            FLOAT arrive, leave;
            curve->GetTangents(sub, key, arrive, leave);
            const FLOAT factor = scale[sub == 1 || sub == 2 ? sub : 0];
            curve->SetKeyOut(sub, key, value * factor);
            curve->SetTangents(sub, key, factor * arrive, factor * leave);
        }
}
// 82449d98
static void ScaleDistribution(UDistributionVector* distribution, const FLOAT (&scale)[3])
{
    const FVector factor = MakeVector(scale[0], scale[1], scale[2]);
    if (UDistributionVectorConstant* constant = Cast<UDistributionVectorConstant>(distribution)) {
        constant->Constant = Multiply(constant->Constant, factor);
    } else if (UDistributionVectorUniform* uniform = Cast<UDistributionVectorUniform>(distribution)) {
        uniform->Min = Multiply(uniform->Min, factor);
        uniform->Max = Multiply(uniform->Max, factor);
    } else if (UDistributionVectorConstantCurve* curve = Cast<UDistributionVectorConstantCurve>(distribution)) {
        ScaleCurve(curve, scale);
    }
}
// 82449b50
static void ScaleDistribution(UDistributionFloat* distribution, const FLOAT (&scale)[3])
{
    if (UDistributionFloatConstant* constant = Cast<UDistributionFloatConstant>(distribution)) {
        constant->Constant *= scale[0];
    } else if (UDistributionFloatUniform* uniform = Cast<UDistributionFloatUniform>(distribution)) {
        uniform->Min *= scale[0];
        uniform->Max *= scale[0];
    } else if (UDistributionFloatConstantCurve* curve = Cast<UDistributionFloatConstantCurve>(distribution)) {
        ScaleCurve(curve, scale);
    }
}

// 8244a088: old packages have rotations in degrees and a type data module for sub images
void UParticleEmitter::ConvertOldModules()
{
    if (ConvertedModules)
        return;
    const INT version = GetLinkerVersion();
    if (version < 0xb7) {
        constexpr FLOAT toTurns[3] = {DEGREES_TO_TURNS, DEGREES_TO_TURNS, DEGREES_TO_TURNS};
        for (INT i = 0; i < Modules.Num(); i++) {
            UParticleModule* module = Modules(i);
            if (UParticleModuleRotation* rotation = Cast<UParticleModuleRotation>(module))
                ScaleDistribution(rotation->StartRotation.Distribution, toTurns);
            else if (UParticleModuleMeshRotation* meshRotation = Cast<UParticleModuleMeshRotation>(module))
                ScaleDistribution(meshRotation->StartRotation.Distribution, toTurns);
            else if (UParticleModuleRotationRate* rate = Cast<UParticleModuleRotationRate>(module))
                ScaleDistribution(rate->StartRotationRate.Distribution, toTurns);
            else if (UParticleModuleMeshRotationRate* meshRate = Cast<UParticleModuleMeshRotationRate>(module))
                ScaleDistribution(meshRate->StartRotationRate.Distribution, toTurns);
            else if (UParticleModuleRotationOverLifetime* overLife = Cast<UParticleModuleRotationOverLifetime>(module))
                ScaleDistribution(overLife->RotationOverLife.Distribution, toTurns);
        }
    }
    if (version > 0xbd)
        return;
    const UParticleModuleTypeDataSubUV* subUV = Cast<UParticleModuleTypeDataSubUV>(TypeDataModule);
    if (!subUV)
        return;
    if (subUV->InterpolationMethod < 4)
        InterpolationMethod = subUV->InterpolationMethod + 1;
    SubImages_Horizontal = subUV->SubImages_Horizontal;
    SubImages_Vertical = subUV->SubImages_Vertical;
    DirectUV = subUV->DirectUV;
    TypeDataModule = nullptr;
    MarkPackageDirty();
}

// the emitter's own values and modules become its first level of detail
void UParticleEmitter::ConvertToLODLevels()
{
    for (INT i = Modules.Num() - 1; i >= 0; i--)
        if (!Modules(i))
            Modules.Remove(i);
    UParticleLODLevel* level = static_cast<UParticleLODLevel*>(StaticConstructObject(UParticleLODLevel::StaticClass(), this));
    LODLevels.InsertItem(level, 0);
    level->Level = 0;
    level->LevelSetting = 0;
    level->ConvertedModules = 1;
    level->PeakActiveParticles = PeakActiveParticles;

    UParticleModuleRequired* required =
        static_cast<UParticleModuleRequired*>(StaticConstructObject(UParticleModuleRequired::StaticClass(), Outer));
    level->RequiredModule = required;
    UDistributionFloat* rate = SpawnRate.Distribution;
    rate->Linker->Preload(rate);
    required->SpawnRate.Distribution = Cast<UDistributionFloat>(StaticDuplicateObject(rate, rate, required, TEXT("None")));
    required->bUseLocalSpace = UseLocalSpace;
    required->bKillOnDeactivate = KillOnDeactivate;
    required->bKillOnCompleted = bKillOnCompleted;
    required->EmitterDuration = EmitterDuration;
    required->EmitterLoops = EmitterLoops;
    required->ParticleBurstMethod = ParticleBurstMethod;
    required->BurstList.Empty();
    for (INT i = 0; i < BurstList.Num(); i++)
        required->BurstList.AddItem(BurstList(i));
    required->ModuleEditorColor = MakeRandomColor();
    required->InterpolationMethod = InterpolationMethod;
    required->SubImages_Horizontal = SubImages_Horizontal < 1 ? 1 : SubImages_Horizontal;
    required->SubImages_Vertical = SubImages_Vertical < 1 ? 1 : SubImages_Vertical;
    required->bScaleUV = ScaleUV;
    required->RandomImageTime = RandomImageTime;
    required->RandomImageChanges = RandomImageChanges;
    required->bDirectUV = DirectUV;
    required->EmitterRenderMode = EmitterRenderMode;
    required->EmitterEditorColor = EmitterEditorColor;
    required->bEnabled = 1;

    level->TypeDataModule = TypeDataModule;
    for (INT i = 0; i < Modules.Num(); i++) {
        Modules(i)->Linker->Preload(Modules(i));
        level->Modules.AddItem(Modules(i));
    }
    level->UpdateModuleLists();
    MarkPackageDirty();
}

static UBOOL HasEditableModule(const UParticleLODLevel& level)
{
    if (level.RequiredModule->bEditable)
        return 1;
    for (INT i = 0; i < level.Modules.Num(); i++)
        if (level.Modules(i) && level.Modules(i)->bEditable)
            return 1;
    return 0;
}

// 8244aeb8
void UParticleEmitter::PostLoad()
{
    UObject::PostLoad();
    const INT version = GetLinkerVersion();
    if (version < 0xe9)
        ConvertedModules = 0;
    if (version < 0xe9 || LODLevels.Num() == 0)
        ConvertToLODLevels();
    ConvertedModules = 1;

    // a generated level that nobody has changed is made again
    if (!GIsGame && version < 0x139 && LODLevels.Num() == 2 && LODLevels(1) && !HasEditableModule(*LODLevels(1)))
        LODLevels.Remove(1);
    if (AutogenerateLowestLODLevel(0))
        UpdateModuleLists();

    for (INT i = 0; i < LODLevels.Num(); i++) {
        UParticleLODLevel* level = LODLevels(i);
        if (version <= 0x108)
            level->RequiredModule->bEnabled = bEnabled;
        level->bEnabled = level->RequiredModule->bEnabled;
    }
    if (version < 0x169) {
        CalculateMaxActiveParticleCount();
        MarkPackageDirty();
    }
}

// 8244b588
void UParticleEmitter::PreEditChange(UProperty* property) { UObject::PreEditChange(property); }
// 8244b590
void UParticleEmitter::PostEditChange(UProperty* property)
{
    for (INT i = 0; i < LODLevels.Num(); i++)
        if (LODLevels(i))
            LODLevels(i)->PeakActiveParticles = 1;
    UpdateModuleLists();
    for (FObjectIterator it(UParticleSystemComponent::StaticClass()); it; ++it) {
        UParticleSystemComponent* component = static_cast<UParticleSystemComponent*>(*it);
        for (INT i = 0; component->Template && i < component->Template->Emitters.Num(); i++)
            if (component->Template->Emitters(i) == this)
                component->UpdateInstances();
    }
    UObject::PostEditChange(property);
    CalculateMaxActiveParticleCount();
}

// ---- sprite emitters

// 8244baf0: the type data module makes the instance when there is one
FEmitterInstance* UParticleSpriteEmitter::CreateInstance(UParticleSystemComponent* component)
{
    ConvertOldModules();
    const UParticleLODLevel* level = LODLevels.Num() < 1 ? nullptr : LODLevels(0);
    FEmitterInstance* instance = nullptr;
    if (level->TypeDataModule) {
        instance = static_cast<UParticleModuleTypeDataBase*>(level->TypeDataModule)->CreateInstance(this, component);
    } else if (level->RequiredModule->InterpolationMethod != PSUVIM_None) {
        instance = new FParticleSubUVEmitterInstance;
        instance->InitParameters(this, component);
    }
    if (!instance) {
        instance = new FParticleSpriteEmitterInstance;
        instance->InitParameters(this, component);
    }
    instance->CurrentLODLevelIndex = 0;
    instance->CurrentLODLevel = LODLevels(0);
    instance->Init();
    return instance;
}

template<class T>
static T* AddModule(UParticleEmitter* emitter, UParticleLODLevel* level)
{
    T* module = static_cast<T*>(UObject::StaticConstructObject(T::StaticClass(), emitter->Outer));
    level->Modules.AddItem(module);
    return module;
}
static void SetUniform(UDistributionVector* distribution, const FVector& min, const FVector& max)
{
    if (UDistributionVectorUniform* uniform = Cast<UDistributionVectorUniform>(distribution)) {
        uniform->Min = min;
        uniform->Max = max;
        uniform->bIsDirty = 1;
    }
}
// 8244bc40: what a new emitter of the editor starts with
void UParticleSpriteEmitter::SetToSensibleDefaults()
{
    PreEditChange(nullptr);
    UParticleLODLevel* level = LODLevels(0);
    if (UDistributionFloatConstant* rate = Cast<UDistributionFloatConstant>(level->RequiredModule->SpawnRate.Distribution))
        rate->Constant = 20.f;
    UParticleModuleLifetime* lifetime = AddModule<UParticleModuleLifetime>(this, level);
    if (UDistributionFloatUniform* uniform = Cast<UDistributionFloatUniform>(lifetime->Lifetime.Distribution)) {
        uniform->Min = 1.f;
        uniform->Max = 1.f;
        uniform->bIsDirty = 1;
    }
    UParticleModuleSize* size = AddModule<UParticleModuleSize>(this, level);
    SetUniform(size->StartSize.Distribution, MakeVector(1.f, 1.f, 1.f), MakeVector(1.f, 1.f, 1.f));
    UParticleModuleVelocity* velocity = AddModule<UParticleModuleVelocity>(this, level);
    SetUniform(velocity->StartVelocity.Distribution, MakeVector(-10.f, -10.f, 50.f), MakeVector(10.f, 10.f, 100.f));
    PostEditChange(nullptr);
}

// 8244ba08
void UParticleSpriteEmitter::PostLoad()
{
    UParticleEmitter::PostLoad();
    if (Material)
        if (UMaterial* material = Material->GetMaterial())
            material->ConditionalPostLoad();
}
// 8244ba60: the mode with this number stays only for mesh emitters
void UParticleSpriteEmitter::PostEditChange(UProperty* property)
{
    if (EmitterRenderMode == ERM_None && LODLevels.Num() > 0) {
        const UParticleModuleTypeDataBase* typeData = Cast<UParticleModuleTypeDataBase>(LODLevels(0)->TypeDataModule);
        if (!typeData || !typeData->IsAMeshEmitter())
            EmitterRenderMode = ERM_Normal;
    }
    UParticleEmitter::PostEditChange(property);
}

// ---- systems

// 8244c5e8
UBOOL UParticleSystem::CalculateMaxActiveParticleCounts()
{
    UBOOL result = 1;
    for (INT i = 0; i < Emitters.Num(); i++)
        if (Emitters(i) && !Emitters(i)->CalculateMaxActiveParticleCount())
            result = 0;
    return result;
}

// the material that says if the emitter needs light: that of the mesh, or else its own
static UMaterial* LoadMaterial(UParticleSpriteEmitter& emitter)
{
    UParticleLODLevel* level = emitter.LODLevels(0);
    level->ConditionalPostLoad();
    UMaterial* result = nullptr;
    const UParticleModuleTypeDataMesh* typeData = Cast<UParticleModuleTypeDataMesh>(level->TypeDataModule);
    if (typeData && typeData->Mesh)
        for (INT i = 0; i < typeData->Mesh->LODModels.Num(); i++) {
            const TArray<FStaticMeshElement>& elements = typeData->Mesh->LODModels(i).Elements;
            for (INT j = 0; j < elements.Num(); j++)
                if (UMaterialInstance* material = elements(j).Material) {
                    material->ConditionalPostLoad();
                    result = material->GetMaterial();
                }
        }
    if (!result && emitter.Material) {
        emitter.Material->ConditionalPostLoad();
        result = emitter.Material->GetMaterial();
    }
    return result;
}

// 8244c260
void UParticleSystem::PostLoad()
{
    UObject::PostLoad();
    UBOOL removed = 0;
    UBOOL lit = 0;
    for (INT i = Emitters.Num() - 1; i >= 0; i--) {
        UParticleEmitter* emitter = Emitters(i);
        if (!emitter)
            continue;
        emitter->ConditionalPostLoad();
        // the emitter classes of old packages are gone, sprite emitters do their work
        if (emitter->IsA(UParticleSpriteSubUVEmitter::StaticClass()) || emitter->IsA(UParticleMeshEmitter::StaticClass())) {
            Emitters.Remove(i);
            MarkPackageDirty();
            removed = 1;
        }
        if (UParticleSpriteEmitter* sprite = Cast<UParticleSpriteEmitter>(emitter)) {
            const UMaterial* material = LoadMaterial(*sprite);
            if (material && material->LightingModel != MLM_Unlit)
                lit = 1;
        }
    }
    bLit = lit;
    const INT version = GetLinkerVersion();
    if ((removed || version < 0xcc) && CurveEdSetup)
        CurveEdSetup->ResetTabs();
    if ((version < 0xf3 || LODDistances.Num() == 0) && Emitters.Num() > 0 && Emitters(0)) {
        LODDistances.AddZeroed(Emitters(0)->LODLevels.Num());
        for (INT i = 0; i < LODDistances.Num(); i++)
            LODDistances(i) = static_cast<FLOAT>(i) * DEFAULT_LOD_DISTANCE;
    }
}

// 8244bf40
void UParticleSystem::PostEditChange(UProperty* property)
{
    UpdateTime_Delta = 1.f / UpdateTime_FPS;
    for (FObjectIterator it(UParticleSystemComponent::StaticClass()); it; ++it) {
        UParticleSystemComponent* component = static_cast<UParticleSystemComponent*>(*it);
        if (component->Template == this)
            component->UpdateInstances();
    }
    if (property) {
        if (property->GetName() == TEXT("LODCount")) {
            if (LODCount < 1)
                LODCount = 1;
            for (INT i = 0; i < Emitters.Num(); i++)
                Emitters(i)->SetLODCount(LODCount);
        }
        if (property->GetName() == TEXT("PreviewLODSetting")) {
            if (PreviewLODSetting > LODCount - 1)
                PreviewLODSetting = LODCount - 1;
            else if (PreviewLODSetting < 0)
                PreviewLODSetting = 0;
        }
    }
    UObject::PostEditChange(property);
}
