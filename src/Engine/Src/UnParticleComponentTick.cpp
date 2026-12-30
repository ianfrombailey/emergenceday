// the life of a particle system component: making and resetting its emitter instances, activation, ticks and bounds.
#include "PortStages.h"
#include "PortCensus.h"
#include "UnParticle.h"
#include "UnParticleRender.h"
#include "EngineNames.h"
#include "UnAnim.h"
#include "UnRenderResource.h"
#include "UnRenderingThread.h"
#include "UnWorld.h"

UBOOL GIsAllowingParticles = 1; // 82bb7190, off when the machine shows none
// 82bbe720
FParticleDataManager GParticleDataManager;

constexpr FLOAT WARMUP_TICK = 0.02f;

static UBOOL IsTemplateObject(const UObject* object) { return IsTemplate(object, RF_ClassDefaultObject | RF_ArchetypeObject); }

// ---- what the renderer has to be told about

// 824e8890
void FParticleDataManager::Add(UParticleSystemComponent* component)
{
    if (!GIsCooking)
        Pending.Set(component, 1);
}
void FParticleDataManager::Remove(UParticleSystemComponent* component)
{
    if (GIsGame && !GIsCooking)
        Pending.Remove(component);
}
// 824e87d8
void FParticleDataManager::Update()
{
    CENSUS_SCOPE("game/particles", "effects handed to the renderer");
    STAGE_SCOPE("tick: effects to the renderer");
    for (INT i = 0; i < Pending.Num(); i++)
        if (UParticleSystemComponent* component = Pending.Pairs(i).Key)
            component->UpdateDynamicData();
    Pending.Empty();
}

// 82324778
void AddBox(FBox& box, const FBox& other)
{
    if (!box.IsValid || !other.IsValid) {
        if (other.IsValid)
            box = other;
        return;
    }
    const auto smaller = [](FLOAT a, FLOAT b) { return a - b >= 0.f ? b : a; };
    box.Min = MakeVector(smaller(box.Min.X, other.Min.X), smaller(box.Min.Y, other.Min.Y), smaller(box.Min.Z, other.Min.Z));
    box.Max = MakeVector(Larger(box.Max.X, other.Max.X), Larger(box.Max.Y, other.Max.Y), Larger(box.Max.Z, other.Max.Z));
}

// ---- the instances

// 8244da28: one instance for each emitter of the template, null for an empty place
void UParticleSystemComponent::InitParticles()
{
    if (IsTemplateObject(this) || !Template)
        return;
    WarmupTime = Template->WarmupTime;
    const TArray<UParticleEmitter*>& emitters = Template->Emitters;
    if (EmitterInstances.Num() == 0) {
        for (INT i = 0; i < emitters.Num(); i++)
            EmitterInstances.AddItem(emitters(i) ? emitters(i)->CreateInstance(this) : nullptr);
        bWasCompleted = 0;
        return;
    }

    while (EmitterInstances.Num() < emitters.Num()) {
        UParticleEmitter* emitter = emitters(EmitterInstances.Num());
        FEmitterInstance* instance = emitter ? emitter->CreateInstance(this) : nullptr;
        EmitterInstances.AddItem(instance);
        if (instance)
            instance->InitParameters(emitter, this);
    }
    INT level = LODLevel;
    for (INT i = 0; i < EmitterInstances.Num(); i++) {
        FEmitterInstance* instance = GetEmitterInstance(this, i);
        UParticleEmitter* emitter = i < emitters.Num() ? emitters(i) : nullptr;
        if (emitter) {
            if (!instance) {
                instance = emitter->CreateInstance(this);
                EmitterInstances(i) = instance;
            }
            instance->InitParameters(emitter, this, 0);
            instance->Init();
            if (level >= emitter->LODLevels.Num())
                level = emitter->LODLevels.Num() - 1;
        } else if (instance) {
            instance->RemovedFromScene();
            delete instance;
            EmitterInstances(i) = nullptr;
        }
    }
    LODLevel = level;
    for (INT i = 0; i < EmitterInstances.Num(); i++)
        if (FEmitterInstance* instance = GetEmitterInstance(this, i)) {
            instance->CurrentLODLevelIndex = LODLevel;
            instance->CurrentLODLevel = instance->SpriteTemplate->LODLevels(LODLevel);
        }
}

// 8244dd98: the instances stay for the next start in the game, unless they do not fit the template
void UParticleSystemComponent::ResetParticles(UBOOL bEmptyInstances)
{
    for (INT i = 0; i < EmitterInstances.Num(); i++)
        if (FEmitterInstance* instance = GetEmitterInstance(this, i)) {
            instance->RemovedFromScene();
            instance->SpriteTemplate = nullptr;
            instance->Component = nullptr;
        }
    bIsActive = 0;
    if (GIsGame && !bEmptyInstances)
        return;
    DeleteInstances();
    EmitterInstances.Empty();
    SMComponents.Empty();
}
void UParticleSystemComponent::DeleteInstances()
{
    for (INT i = 0; i < EmitterInstances.Num(); i++) {
        delete GetEmitterInstance(this, i);
        EmitterInstances(i) = nullptr;
    }
}

// 8244e458: the instances from the start, with the warm up behind them
void UParticleSystemComponent::InitializeSystem()
{
    if (!GIsAllowingParticles || IsTemplateObject(this))
        return;
    InitParticles();
    if (!bAttached)
        return;
    if (WarmupTime != 0.f) {
        const UBOOL savedSkip = bSkipUpdateDynamicDataDuringTick;
        bSkipUpdateDynamicDataDuringTick = 1;
        for (INT i = 0; i < EmitterInstances.Num(); i++)
            if (FEmitterInstance* instance = GetEmitterInstance(this, i))
                instance->ResetBurstList();
        for (FLOAT elapsed = 0.f; elapsed < WarmupTime; elapsed += WARMUP_TICK)
            Tick(WARMUP_TICK);
        WarmupTime = 0.f;
        bSkipUpdateDynamicDataDuringTick = savedSkip;
    }
    AccumLODDistanceCheckTime = 0.f;
}

// a component without a scene, or one that has changed, takes the place of its owner now
void UParticleSystemComponent::UpdatePlace()
{
    if (!SceneInfo)
        bDirty = 1;
    if (!bDirty || !Owner)
        return;
    if (bAttached)
        ConditionalUpdateTransform(Owner->LocalToWorld());
    else
        ConditionalAttach(GWorld->Scene, Owner, Owner->LocalToWorld());
    bDirty = 0;
}

// 8244e098
void UParticleSystemComponent::ActivateSystem()
{
    if (GIsAllowingParticles) {
        bWasCompleted = 0;
        bSuppressSpawning = 0;
        bWasDeactivated = 0;
        bIsActive = 1;
        UpdatePlace();
        if (EmitterInstances.Num() == 0 || GIsGame)
            InitializeSystem();
        else
            RewindEmitterInstances();
    }
    GParticleDataManager.Add(this);
    LastRenderTime = GWorld->GetTimeSeconds();
}

// 8244df38
void UParticleSystemComponent::SetTemplate(UParticleSystem* newTemplate)
{
    if (!GIsAllowingParticles) {
        Template = nullptr;
        return;
    }
    UpdatePlace();
    const UBOOL wasActive = bIsActive;
    bWasCompleted = 0;
    ResetParticles(newTemplate != Template);
    Template = newTemplate;
    WarmupTime = Template ? Template->WarmupTime : 0.f;
    bAcceptsLights = Template ? Template->bLit : 0;
    InitializeSystem();
    if (bAutoActivate || wasActive)
        ActivateSystem();
}

// 8244e2c0: after a change of the template in the editor
void UParticleSystemComponent::UpdateInstances()
{
    ResetParticles();
    InitializeSystem();
    if (bAutoActivate)
        ActivateSystem();
    if (Template && Template->bUseFixedRelativeBoundingBox && bAttached)
        UpdateTransform();
}

// 8244e350: instances that end on their own go away here
UBOOL UParticleSystemComponent::HasCompleted()
{
    UBOOL completed = 1;
    for (INT i = 0; i < EmitterInstances.Num(); i++) {
        FEmitterInstance* instance = GetEmitterInstance(this, i);
        if (!instance || !instance->CurrentLODLevel || !instance->CurrentLODLevel->bEnabled)
            continue;
        if (bWasDeactivated && bSuppressSpawning) {
            if (instance->ActiveParticles != 0)
                completed = 0;
        } else if (!instance->HasCompleted()) {
            completed = 0;
        } else if (instance->bKillOnCompleted) {
            instance->RemovedFromScene();
            delete instance;
            EmitterInstances(i) = nullptr;
        }
    }
    return completed;
}

// ---- object and component

// what an instance holds, with a guess at what the renderer needs for a full copy
static void CountInstance(const FEmitterInstance& instance, INT instanceBytes, INT dataBytes, INT vertexBytes, INT& used, INT& allocated)
{
    const INT particleBytes = instance.ParticleStride + static_cast<INT>(sizeof(WORD));
    const INT capacity = instance.MaxActiveParticles * particleBytes;
    const INT dynamicData = capacity + instance.MaxActiveParticles * vertexBytes + dataBytes;
    used = instanceBytes + instance.ActiveParticles * particleBytes + dynamicData;
    allocated = instanceBytes + capacity + dynamicData;
}
// 8246cde0
void FEmitterInstance::GetAllocatedSize(INT& used, INT& allocated)
{
    CountInstance(*this, sizeof(*this), sizeof(FDynamicSpriteEmitterData), 0x40, used, allocated);
}
// 8246cc20: the vertices are those of the mesh
void FParticleMeshEmitterInstance::GetAllocatedSize(INT& used, INT& allocated)
{
    CountInstance(*this, sizeof(*this), sizeof(FDynamicMeshEmitterData), 0, used, allocated);
}
// 8246cd68
void FParticleSubUVEmitterInstance::GetAllocatedSize(INT& used, INT& allocated)
{
    CountInstance(*this, sizeof(*this), sizeof(FDynamicSubUVEmitterData), 0x58, used, allocated);
}

// 8244c660
void UParticleSystemComponent::PostLoad()
{
    UPrimitiveComponent::PostLoad();
    InitializeSystem();
}
// 8244c728
void UParticleSystemComponent::BeginDestroy()
{
    UPrimitiveComponent::BeginDestroy();
    ResetParticles(1);
}
// 8244c760
void UParticleSystemComponent::FinishDestroy()
{
    DeleteInstances();
    UPrimitiveComponent::FinishDestroy();
}
// 8244c698
void UParticleSystemComponent::Serialize(FArchive& ar)
{
    UPrimitiveComponent::Serialize(ar);
    for (INT i = 0; i < EmitterInstances.Num(); i++)
        if (FEmitterInstance* instance = GetEmitterInstance(this, i)) {
            INT used = 0, allocated = 0;
            instance->GetAllocatedSize(used, allocated);
            ar.CountBytes(used, allocated);
        }
}
// 8244cd18
void UParticleSystemComponent::PreEditChange(UProperty* property)
{
    ResetParticles();
    UPrimitiveComponent::PreEditChange(property);
}
// 8244cd60
void UParticleSystemComponent::PostEditChange(UProperty* property)
{
    InitializeSystem();
    if (bAutoActivate)
        ActivateSystem();
    UPrimitiveComponent::PostEditChange(property);
}

static UBOOL HasAsyncCollision(const UParticleSystem& system)
{
    for (INT i = 0; i < system.Emitters.Num(); i++) {
        const UParticleEmitter* emitter = system.Emitters(i);
        for (INT j = 0; emitter && j < emitter->LODLevels.Num(); j++) {
            const UParticleLODLevel* level = emitter->LODLevels(j);
            for (INT k = 0; level && k < level->Modules.Num(); k++) {
                const UParticleModuleCollision* collision = Cast<UParticleModuleCollision>(level->Modules(k));
                if (collision && collision->bApplyPhysics)
                    return 1;
            }
        }
    }
    return 0;
}

// 8244c7f8
void UParticleSystemComponent::Attach()
{
    if (!GIsAllowingParticles)
        Template = nullptr;
    if (Template) {
        bAcceptsLights = Template->bLit;
        // particles that push bodies have to run before the physics
        if (HasAsyncCollision(*Template)) {
            TickGroup = TG_PreAsyncWork;
            if (AEmitter* emitter = Cast<AEmitter>(Owner))
                emitter->TickGroup = TG_PreAsyncWork;
        }
        bDirty = 1;
    }
    UPrimitiveComponent::Attach();
    if (Template && bAutoActivate && (EmitterInstances.Num() == 0 || bResetOnDetach)) {
        InitializeSystem();
        ActivateSystem();
    }
    if (Template)
        GParticleDataManager.Add(this);
    bJustAttached = 1;
}
// 8244c9c8
void UParticleSystemComponent::UpdateTransform()
{
    UPrimitiveComponent::UpdateTransform();
    if (bIsActive)
        GParticleDataManager.Add(this);
}
// 8244ca18
void UParticleSystemComponent::Detach()
{
    if (bResetOnDetach) {
        ResetParticles();
    } else {
        for (INT i = 0; i < EmitterInstances.Num(); i++)
            if (FEmitterInstance* instance = GetEmitterInstance(this, i))
                instance->RemovedFromScene();
    }
    GParticleDataManager.Remove(this);
    UPrimitiveComponent::Detach();
}

// ---- ticks

// the enabled level that the instance runs, null when it does not run
static UParticleLODLevel* GetRunningLevel(FEmitterInstance* instance)
{
    if (!instance || !instance->SpriteTemplate)
        return nullptr;
    UParticleLODLevel* level = instance->SpriteTemplate->GetCurrentLODLevel(instance);
    return level && level->bEnabled ? level : nullptr;
}

static UBOOL IsStrictlyInside(const FBoxSphereBounds& bounds, const FVector& point)
{
    const FVector low = bounds.Origin - bounds.BoxExtent;
    const FVector high = bounds.Origin + bounds.BoxExtent;
    return low.X < point.X && point.X < high.X && low.Y < point.Y && point.Y < high.Y && low.Z < point.Z && point.Z < high.Z;
}

// what both ticks do after the particles have moved: the end of the system, the bounds and the velocity
void UParticleSystemComponent::FinishTick(FLOAT deltaTime, UBOOL bDetachPooled)
{
    bJustAttached = 0;
    const UBOOL completed = HasCompleted();
    if (completed && !bWasCompleted) {
        if (__OnSystemFinished__Delegate.FunctionName != FName(NAME_None)) {
            UParticleSystemComponent* parameter = this;
            ProcessDelegate(ENGINE_OnSystemFinished, &__OnSystemFinished__Delegate, &parameter);
        }
        if (bIsCachedInPool) {
            if (bDetachPooled)
                ConditionalDetach();
            SetHidden(1);
        } else {
            ResetParticles();
        }
    }
    bWasCompleted = completed;

    if (!completed && !Template->bUseFixedRelativeBoundingBox) {
        const FVector origin = GetOrigin(this);
        FBox box = {origin, origin, 1};
        for (INT i = 0; i < EmitterInstances.Num(); i++) {
            FEmitterInstance* instance = GetEmitterInstance(this, i);
            if (GetRunningLevel(instance))
                AddBox(box, instance->GetBoundingBox());
        }
        if (!(IsStrictlyInside(Bounds, box.Min) && IsStrictlyInside(Bounds, box.Max)) && bAttached)
            UpdateTransform();
    }

    const FVector origin = GetOrigin(this);
    PartSysVelocity = (origin - OldPosition) * (1.f / deltaTime);
    OldPosition = origin;
}

// 8244d070
#if defined(__vita__)
#include <cstdlib>
#include <unordered_map>
// ticks asked for and ticks of things that take turns, for the line in UnGameViewportDraw.cpp (0 skeletal meshes, 1 particle systems)
struct FPortTurns {
    DWORD Asked, Later;
};
extern FPortTurns GPortTurns[2];
namespace {
// a thing ticked once in so many ticks, for the time of all of them: false for a tick that is passed over (its time is kept),
// true with deltaTime made the sum. no time is lost: at a low frame rate its turn comes as soon as a tenth of a second is kept.
// things that begin together get their turns in different ticks
bool TakeTurn(const UObject* who, FLOAT& deltaTime, INT every)
{
    GPortTurns[1].Asked++;
    GPortTurns[1].Later += every > 1;
    struct FPending {
        FLOAT Time = 0.f;
        INT Ticks = 0;
        INT Index = -1; // whose it is, with the name: an address is used again
        FName Name;
        bool IsOf(const UObject* object) const { return Index == object->Index && Name == object->GetFName(); }
    };
    static std::unordered_map<const UObject*, FPending> pending;
    if (every <= 1) {
        if (pending.empty())
            return true;
        if (const auto found = pending.find(who); found != pending.end()) {
            if (found->second.IsOf(who))
                deltaTime += found->second.Time;
            pending.erase(found);
        }
        return true;
    }
    // (things that are gone stay in the list, so a long one is emptied: what is there loses a tenth of a second at most)
    if (pending.size() >= 1024)
        pending.clear();
    FPending& kept = pending[who];
    if (!kept.IsOf(who)) {
        kept = {};
        kept.Index = who->Index;
        kept.Name = who->GetFName();
        kept.Ticks = static_cast<INT>((reinterpret_cast<std::uintptr_t>(who) >> 6) % static_cast<DWORD>(every));
    }
    kept.Time += deltaTime;
    if (++kept.Ticks < every && kept.Time < 0.1f)
        return false;
    // (kept in the list: its next turn is a whole round away)
    deltaTime = kept.Time;
    kept.Time = 0.f;
    kept.Ticks = 0;
    return true;
}
}
#endif
extern FVector GPortViewOrigin; // UnGameViewportDraw.cpp
extern UBOOL GPortHasView;

void UParticleSystemComponent::Tick(FLOAT deltaTime)
{
    // (before the clocks are read: most of the pooled effects are idle)
    if ((!bIsActive && !bAutoActivate) || !Template || EmitterInstances.Num() == 0)
        return;
    CENSUS_SCOPE("game/particles", "particle systems ticked");
    STAGE_SCOPE("tick: particle systems");
#if defined(__vita__)
    // an effect that is not on screen is ticked every fourth tick, a far one every second or third, for the time of all of
    // them (not the ones with a fixed step). EDAY_FAR_PARTICLES=0: every tick
    static const bool lessOften = !std::getenv("EDAY_FAR_PARTICLES") || std::atoi(std::getenv("EDAY_FAR_PARTICLES")) != 0;
    if (lessOften && GIsGame && Template->SystemUpdateMode != EPSUM_FixedTime) {
        INT every = 1;
        if (LastRenderTime > 0.f && LastRenderTime + 0.3f < GWorld->GetWorldInfo()->TimeSeconds) {
            every = 4;
        } else if (GPortHasView) {
            const FLOAT x = Bounds.Origin.X - GPortViewOrigin.X, y = Bounds.Origin.Y - GPortViewOrigin.Y, z = Bounds.Origin.Z - GPortViewOrigin.Z;
            const FLOAT distance = x * x + y * y + z * z;
            every = distance > 6000.f * 6000.f ? 3 : distance > 2500.f * 2500.f ? 2 : 1;
        }
        if (!TakeTurn(this, deltaTime, every))
            return;
    }
#endif
    const AWorldInfo* worldInfo = GWorld->GetWorldInfo();
    if (!bUpdateOnDedicatedServer && worldInfo->NetMode == NM_DedicatedServer)
        return;
    // an effect that nobody has seen for a while stands still
    const FLOAT secondsBeforeInactive = Larger(SecondsBeforeInactive, Template->SecondsBeforeInactive);
    if (secondsBeforeInactive > 0.f && GIsGame && LastRenderTime > 0.f && LastRenderTime + secondsBeforeInactive < worldInfo->TimeSeconds)
        return;
    AccumLODDistanceCheckTime += deltaTime;
    if (Template->SystemUpdateMode == EPSUM_FixedTime)
        deltaTime = Template->UpdateTime_Delta;
    for (INT i = 0; i < EmitterInstances.Num(); i++) {
        FEmitterInstance* instance = GetEmitterInstance(this, i);
        if (GetRunningLevel(instance))
            instance->Tick(deltaTime, bSuppressSpawning);
    }
    FinishTick(deltaTime, 1);
    GParticleDataManager.Add(this);
}

// 8244d4c8: the editor's tick at a place between two levels of detail
void UParticleSystemComponent::UpdateLODTick(FLOAT deltaTime)
{
    if (Template->SystemUpdateMode == EPSUM_FixedTime)
        deltaTime = Template->UpdateTime_Delta;
    for (INT i = 0; i < EmitterInstances.Num(); i++) {
        FEmitterInstance* instance = GetEmitterInstance(this, i);
        if (!instance || !instance->SpriteTemplate)
            continue;
        const INT setting = Template->EditorLODSetting < 0 ? 0 : Template->EditorLODSetting;
        UParticleLODLevel* level = nullptr;
        UParticleLODLevel* lower = nullptr;
        instance->SpriteTemplate->GetLODLevels(setting, level, lower);
        if (!level || !lower || (!level->bEnabled && !lower->bEnabled))
            continue;
        const INT range = lower->LevelSetting - level->LevelSetting;
        const FLOAT multiplier = range > 0 ? static_cast<FLOAT>(lower->LevelSetting - setting) / static_cast<FLOAT>(range) : 1.f;
        instance->TickLOD(level, lower, multiplier, deltaTime, bSuppressSpawning);
    }
    FinishTick(deltaTime, 0);

    if (Template->bShouldResetPeakCounts) {
        for (INT i = 0; i < Template->Emitters.Num(); i++) {
            const TArray<UParticleLODLevel*>& levels = Template->Emitters(i)->LODLevels;
            for (INT j = 0; j < levels.Num(); j++)
                if (levels(j) && levels(j)->bEnabled)
                    levels(j)->PeakActiveParticles = 0;
        }
        Template->CalculateMaxActiveParticleCounts();
        Template->bShouldResetPeakCounts = 0;
    }
    GParticleDataManager.Add(this);
}

// ---- bounds and the renderer

// 8244cde8
void UParticleSystemComponent::UpdateBounds()
{
    const FVector origin = GetOrigin(this);
    FBox box;
    if (Template && Template->bUseFixedRelativeBoundingBox) {
        box = Template->FixedRelativeBoundingBox;
        box.Min = box.Min + origin;
        box.Max = box.Max + origin;
    } else {
        box = {origin, origin, 1};
        for (INT i = 0; i < EmitterInstances.Num(); i++) {
            const FEmitterInstance* instance = GetEmitterInstance(this, i);
            if (instance && instance->ActiveParticles > 0)
                AddBox(box, instance->GetBoundingBox());
        }
        // room to move before the bounds have to change
        const FVector extent = (box.Max - box.Min) * 0.5f;
        const FLOAT border = std::sqrt(Dot(extent, extent)) * 0.1f;
        const FVector grow = MakeVector(border, border, border);
        box.Min = box.Min - grow;
        box.Max = box.Max + grow;
    }
    Bounds = BoxBounds(box);
}

// 8244cb50
void UParticleSystemComponent::UpdateDynamicData()
{
    if (SceneInfo)
        UpdateDynamicData(static_cast<FParticleSystemSceneProxy*>(static_cast<FPrimitiveSceneInfo*>(SceneInfo)->Proxy));
}
// 8244cb78: picks the level of detail for the distance of the last frame and hands the particles to the renderer
void UParticleSystemComponent::UpdateDynamicData(FParticleSystemSceneProxy* proxy)
{
    if (!proxy)
        return;
    INT live = 0;
    if (EmitterInstances.Num() > 0) {
        const BYTE method = bOverrideLODMethod ? LODMethod : Template ? Template->LODMethod : BYTE(PARTICLESYSTEMLODMETHOD_DirectSet);
        if (method == PARTICLESYSTEMLODMETHOD_Automatic) {
            const TArray<FLOAT>& distances = Template->LODDistances;
            INT level = 0;
            while (level + 1 < distances.Num() && !(distances(level + 1) > proxy->PendingLODDistance))
                level++;
            if (level != LODLevel)
                SetLODLevel(level);
        }
        for (INT i = 0; i < EmitterInstances.Num(); i++) {
            const FEmitterInstance* instance = GetEmitterInstance(this, i);
            if (instance && instance->ActiveParticles > 0)
                live++;
        }
    }
    if (live > 0) {
        FParticleDynamicData* data = new FParticleDynamicData(this);
        proxy->LastDynamicData = proxy->DynamicData;
        proxy->UpdateData(data);
    } else {
        proxy->UpdateData(nullptr);
    }
}
// 82588cd0
FParticleDynamicData::FParticleDynamicData(UParticleSystemComponent* component)
{
    for (INT i = 0; i < component->EmitterInstances.Num(); i++)
        if (FEmitterInstance* instance = GetEmitterInstance(component, i)) {
            const UBOOL selected = component->Owner && IsSelectedActor(component->Owner);
            if (FDynamicEmitterDataBase* data = instance->GetDynamicData(selected))
                Emitters.AddItem(data);
        }
}
// 82590fa0
FParticleDynamicData::~FParticleDynamicData()
{
    for (INT i = 0; i < Emitters.Num(); i++)
        delete Emitters(i);
}

struct FUpdateParticleDataCommand final : FRenderCommand {
    FUpdateParticleDataCommand(FParticleSystemSceneProxy* proxy, FParticleDynamicData* data) : Proxy(proxy), Data(data) {}
    DWORD Execute() override
    {
        Proxy->SetDynamicData(Data);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("ParticleUpdateDataCommand"); }
    FParticleSystemSceneProxy* Proxy;
    FParticleDynamicData* Data;
};
// 8258a758
void FParticleSystemSceneProxy::UpdateData(FParticleDynamicData* data)
{
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FUpdateParticleDataCommand>(this, data);
    else
        SetDynamicData(data);
}
