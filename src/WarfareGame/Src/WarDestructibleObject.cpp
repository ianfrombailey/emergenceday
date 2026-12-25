// objects that break apart in steps: each part has a health of its own and a list of changes that
// are made to it when the health falls below a limit. what they change is saved first, to undo it.
#include "UnClass.h"
#include "UnComponentReattach.h"
#include "UnMatrix.h"
#include "UnNavigation.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"
#include "WarfareGameNames.h"

namespace {

void SendEvent(UObject* object, FName name, void* parms = nullptr) { object->ProcessEvent(object->FindFunctionChecked(name), parms); }

void SetCoverDisabled(ACoverLink* cover, UBOOL bDisabled)
{
    BITFIELD parms = bDisabled ? 1 : 0;
    SendEvent(cover, FName(TEXT("SetDisabled")), &parms);
}

void SetCoverSlotEnabled(ACoverLink* cover, INT slotIndex, UBOOL bEnabled)
{
    struct {
        INT SlotIndex;
        BITFIELD bEnable;
    } parms = { slotIndex, bEnabled ? 1u : 0u };
    SendEvent(cover, FName(TEXT("SetSlotEnabled")), &parms);
}

// a point given relative to the object, or to the mesh of one of its parts
FVector ToWorld(const AActor* actor, const FVector& point) { return actor->Location + TransformNormal(MakeRotationMatrix(actor->Rotation), point); }

FVector PartToWorld(const AActor* actor, const UStaticMeshComponent* mesh, const FVector& offset)
{
    return ToWorld(actor, mesh->Translation + TransformNormal(MakeRotationMatrix(mesh->Rotation), offset));
}

FRotator PartToWorld(const AActor* actor, const UStaticMeshComponent* mesh, const FRotator& rotation)
{
    return MatrixRotator(MakeRotationMatrix(mesh->Rotation) * MakeRotationMatrix(rotation) * MakeRotationMatrix(actor->Rotation));
}

// the way over the cover becomes a plain path once there is nothing left to climb over
void ReplaceMantlePaths(ANavigationPoint* marker)
{
    if (!marker)
        return;
    for (INT i = 0; i < marker->PathList.Num(); i++) {
        UMantleReachSpec* const mantle = Cast<UMantleReachSpec>(marker->PathList(i));
        if (!mantle)
            continue;
        UReachSpec* const path = static_cast<UReachSpec*>(UObject::StaticConstructObject(UReachSpec::StaticClass(), mantle->Outer));
        path->Start = mantle->Start;
        path->End = mantle->End;
        path->CollisionHeight = mantle->CollisionHeight;
        path->CollisionRadius = mantle->CollisionRadius;
        path->reachFlags = mantle->reachFlags;
        path->Distance = mantle->Distance;
        marker->PathList(i) = path;
    }
}

void DisableCover(ACoverLink* cover)
{
    SetCoverDisabled(cover, 1);
    for (INT i = 0; i < cover->Slots.Num(); i++)
        if (cover->Slots(i).bCanMantle)
            ReplaceMantlePaths(cover->Slots(i).SlotMarker);
}

void ChangeCoverSlot(FCoverSlot& slot, const FCoverModParams& change)
{
    if (change.NewCoverType != 0)
        slot.CoverType = change.NewCoverType;
    if (change.bUpdateCanMantle)
        slot.bCanMantle = change.bNewCanMantle;
    if (change.bUpdateCanCoverSlip_Left)
        slot.bCanCoverSlip_Left = change.bNewCanCoverSlip_Left;
    if (change.bUpdateCanCoverSlip_Right)
        slot.bCanCoverSlip_Right = change.bNewCanCoverSlip_Right;
    if (change.bUpdateCanSwatTurn_Left)
        slot.bCanSwatTurn_Left = change.bNewCanSwatTurn_Left;
    if (change.bUpdateCanSwatTurn_Right)
        slot.bCanSwatTurn_Right = change.bNewCanSwatTurn_Right;
    if (change.bUpdateAllowPopup)
        slot.bCanPopUp = change.bNewAllowPopup;
    if (change.bUpdateLeanLeft)
        slot.bLeanLeft = change.bNewLeanLeft;
    if (change.bUpdateLeanRight)
        slot.bLeanRight = change.bNewLeanRight;
    if (slot.SlotOwner)
        SendEvent(slot.SlotOwner, FName(TEXT("NotifyCoverAdjusted")));
}

void ChangeCover(AWarDestructibleObject* object, const FCoverModParams& change)
{
    if (change.AttachedCoverIndex < 0 || change.AttachedCoverIndex >= object->AttachedCover.Num())
        return;
    ACoverLink* const cover = object->AttachedCover(change.AttachedCoverIndex);
    if (!cover)
        return;
    if (change.bDisableCoverLink) {
        DisableCover(cover);
        return;
    }
    if (change.SlotIndex < 0 || change.SlotIndex >= cover->Slots.Num())
        return;
    if (change.bDisableSlot) {
        SetCoverSlotEnabled(cover, change.SlotIndex, 0);
        ReplaceMantlePaths(cover->Slots(change.SlotIndex).SlotMarker);
    } else {
        ChangeCoverSlot(cover->Slots(change.SlotIndex), change);
    }
}

void SpawnEffect(AWarDestructibleObject* object, const UStaticMeshComponent* mesh, const FDestroyedEffectParams& effect)
{
    AWarEmitter* const emitter = static_cast<AWarEmitter*>(GWorld->SpawnActor(AWarEmitter::StaticClass(), NAME_None,
        PartToWorld(object, mesh, effect.RelativeOffset), PartToWorld(object, mesh, effect.RelativeRotation)));
    if (!emitter)
        return;
    emitter->bKillDuringLevelTransition = 1;
    if (emitter->ParticleSystemComponent) {
        emitter->ParticleSystemComponent->bDirty = 1;
        emitter->ParticleSystemComponent->SetTemplate(effect.ParticleEffect);
    }
    emitter->bDestroyOnSystemFinish = 1;
}

// 821f6180: a partial change leaves out the sounds and effects, for one that a later change covers up
void ApplyModifier(AWarDestructibleObject* object, FDestructibleSubobject& part, FObjectDamageModifier& change, UBOOL bPartial,
    AController* instigator)
{
    if (change.NewMesh)
        object->SetSubObjectStaticMesh(part, change.NewMesh);

    for (INT i = 0; i < change.MaterialReplacements.Num(); i++)
        if (change.MaterialReplacements(i).NewMaterial)
            part.Mesh->SetMaterial(change.MaterialReplacements(i).MaterialIndex, change.MaterialReplacements(i).NewMaterial);
    for (INT i = 0; i < change.MaterialScalarParams.Num(); i++)
        if (change.MaterialScalarParams(i).MatInst)
            change.MaterialScalarParams(i).MatInst->SetScalarParameterValue(change.MaterialScalarParams(i).ParamName, change.MaterialScalarParams(i).ScalarVal);
    for (INT i = 0; i < change.MaterialVectorParams.Num(); i++)
        if (change.MaterialVectorParams(i).MatInst)
            change.MaterialVectorParams(i).MatInst->SetVectorParameterValue(change.MaterialVectorParams(i).ParamName, change.MaterialVectorParams(i).VectorVal);
    for (INT i = 0; i < change.MaterialTexParams.Num(); i++)
        if (change.MaterialTexParams(i).MatInst)
            change.MaterialTexParams(i).MatInst->SetTextureParameterValue(change.MaterialTexParams(i).ParamName, change.MaterialTexParams(i).NewTexture);

    if (change.bSelfDestruct) {
        FDestructibleSubobject parms = part;
        SendEvent(object, FName(TEXT("ShutDownSubObject")), &parms);
    }
    if (change.bStopAmbientSound && object->AmbientSoundComponent)
        object->AmbientSoundComponent->Stop();
    if (change.bForceDisableAttachedCover)
        for (INT i = 0; i < object->AttachedCover.Num(); i++)
            if (object->AttachedCover(i))
                DisableCover(object->AttachedCover(i));

    if (0.f < change.SplashDamage.BaseDamage) {
        struct {
            FVector HitLocation;
            FSplashDamageParams Params;
        } parms = { ToWorld(object, part.Mesh->Translation), change.SplashDamage };
        SendEvent(object, FName(TEXT("ApplySplashDamage")), &parms);
    }
    if (!bPartial) {
        for (INT i = 0; i < change.Sounds.Num(); i++)
            object->PlaySound(change.Sounds(i), 0, 0, 0, nullptr);
        for (INT i = 0; i < change.DestroyedEffects.Num(); i++)
            SpawnEffect(object, part.Mesh, change.DestroyedEffects(i));
    }
    for (INT i = 0; i < change.CoverMods.Num(); i++)
        ChangeCover(object, change.CoverMods(i));

    for (INT i = 0; i < change.ActorsToSpawn.Num(); i++) {
        const FActorSpawnParams& spawn = change.ActorsToSpawn(i);
        const FVector location = PartToWorld(object, part.Mesh, spawn.RelativeOffset);
        const FRotator rotation = PartToWorld(object, part.Mesh, spawn.RelativeRotation);
        AActor* const actor = spawn.Factory ? spawn.Factory->CreateActor(&location, &rotation, nullptr) : nullptr;
        if (actor) {
            actor->bKillDuringLevelTransition = 1;
            actor->LifeSpan = spawn.LifeTimeSeconds;
        }
    }
    for (INT i = 0; i < change.DependentSubObjs.Num(); i++) {
        const INT other = change.DependentSubObjs(i).DependentSubObjIdx;
        if (other < 0)
            continue;
        const INT damage = static_cast<INT>(object->SubObjectHealths(other) - change.DependentSubObjs(i).MaxHealthToAllow);
        if (damage > 0)
            object->DamageSubObject(other, damage, instigator, nullptr);
    }

    struct {
        FDestructibleSubobject SubObj;
        FObjectDamageModifier DamageMod;
        UBOOL ReturnValue;
    } parms = { part, change, 0 };
    SendEvent(object, FName(TEXT("TriggerDamageModAppliedEvent")), &parms);
    change.bApplied = 1;
}

// the parameters a list of changes sets, with the values they have now. the first change of one counts
template <class T, class ReadValue> void SaveParameters(TArray<T>& saved, const TArray<T>& changes, ReadValue readValue)
{
    for (INT i = 0; i < changes.Num(); i++) {
        UBOOL bSaved = 0;
        for (INT j = 0; j < saved.Num(); j++)
            if (saved(j).MatInst == changes(i).MatInst && saved(j).ParamName == changes(i).ParamName)
                bSaved = 1;
        if (bSaved)
            continue;
        T now = {};
        now.MatInst = changes(i).MatInst;
        now.ParamName = changes(i).ParamName;
        readValue(now);
        saved.AddItem(now);
    }
}

void SaveMaterials(FDestructibleSubobject& part, const TArray<FMaterialReplaceMod>& changes)
{
    TArray<FMaterialReplaceMod>& saved = part.UndoMod.MaterialReplacements;
    for (INT i = 0; i < changes.Num(); i++) {
        UBOOL bSaved = 0;
        for (INT j = 0; j < saved.Num(); j++)
            if (saved(j).MaterialIndex == changes(i).MaterialIndex)
                bSaved = 1;
        if (!bSaved)
            saved.AddItem({ part.Mesh->GetElementMaterial(changes(i).MaterialIndex), changes(i).MaterialIndex });
    }
}

void SaveCover(TArray<FCoverModParams>& saved, INT coverIndex, const FCoverSlot& slot, INT slotIndex)
{
    FCoverModParams now = {};
    now.AttachedCoverIndex = coverIndex;
    now.SlotIndex = slotIndex;
    now.NewCoverType = slot.CoverType;
    now.bUpdateCanMantle = now.bUpdateCanCoverSlip_Left = now.bUpdateCanCoverSlip_Right = 1;
    now.bUpdateCanSwatTurn_Left = now.bUpdateCanSwatTurn_Right = 1;
    now.bUpdateAllowPopup = now.bUpdateLeanLeft = now.bUpdateLeanRight = 1;
    now.bNewCanMantle = slot.bCanMantle;
    now.bNewCanCoverSlip_Left = slot.bCanCoverSlip_Left;
    now.bNewCanCoverSlip_Right = slot.bCanCoverSlip_Right;
    now.bNewCanSwatTurn_Left = slot.bCanSwatTurn_Left;
    now.bNewCanSwatTurn_Right = slot.bCanSwatTurn_Right;
    now.bNewAllowPopup = slot.bCanPopUp;
    now.bNewLeanLeft = slot.bLeanLeft;
    now.bNewLeanRight = slot.bLeanRight;
    saved.AddItem(now);
}

// 821f5750
void SaveUndoModifier(AWarDestructibleObject* object, FDestructibleSubobject& part)
{
    FObjectDamageModifier& undo = part.UndoMod;
    undo.NewMesh = part.Mesh->StaticMesh;
    for (INT i = 0; i < part.DamageMods.Num(); i++) {
        const FObjectDamageModifier& change = part.DamageMods(i);
        SaveMaterials(part, change.MaterialReplacements);
        SaveParameters(undo.MaterialScalarParams, change.MaterialScalarParams,
            [](FMaterialScalarParamMod& now) { now.MatInst->GetScalarParameterValue(now.ParamName, now.ScalarVal); });
        SaveParameters(undo.MaterialTexParams, change.MaterialTexParams,
            [](FMaterialTexParamMod& now) { now.MatInst->GetTextureParameterValue(now.ParamName, now.NewTexture); });
        SaveParameters(undo.MaterialVectorParams, change.MaterialVectorParams,
            [](FMaterialVectorParamMod& now) { now.MatInst->GetVectorParameterValue(now.ParamName, now.VectorVal); });
    }
    for (INT i = 0; i < object->AttachedCover.Num(); i++)
        if (const ACoverLink* const cover = object->AttachedCover(i))
            for (INT slot = 0; slot < cover->Slots.Num(); slot++)
                SaveCover(undo.CoverMods, i, cover->Slots(slot), slot);
}

INT FindSubObject(const AWarDestructibleObject* object, FName name)
{
    for (INT i = 0; i < object->SubObjects.Num(); i++)
        if (object->SubObjects(i).SubObjName == name)
            return i;
    return -1;
}

}

// 821f5350
void AWarDestructibleObject::SetupComponents()
{
    for (INT i = 0; i < SubObjects.Num(); i++)
        if (SubObjects(i).Mesh && !SubObjects(i).Mesh->bAttached)
            AttachComponent(SubObjects(i).Mesh);
    bComponentsSetUp = 1;
}

// 821f54a0
void AWarDestructibleObject::OneTimeInit()
{
    SetupComponents();
    for (INT i = 0; i < SubObjects.Num(); i++)
        SaveUndoModifier(this, SubObjects(i));
    for (INT i = 0; i < SubObjects.Num(); i++) {
        FDestructibleSubobject& part = SubObjects(i);
        for (INT j = 0; j < part.DamageMods.Num(); j++) {
            TArray<FObjDamageModifierDependency>& others = part.DamageMods(j).DependentSubObjs;
            for (INT k = 0; k < others.Num(); k++) {
                const INT other = FindSubObject(this, others(k).DependentSubObjName);
                if (other != -1)
                    others(k).DependentSubObjIdx = other;
            }
        }
        part.Mesh->SetLightEnvironment(LightEnvironment);
    }
}

// 821f5640: the light maps and baked shadows of the old mesh do not fit the new one
void AWarDestructibleObject::SetSubObjectStaticMesh(FDestructibleSubobject& subObj, UStaticMesh* SM)
{
    if (!SM || SM == subObj.Mesh->StaticMesh)
        return;
    if (subObj.Mesh->HasStaticShadowing())
        subObj.Mesh->CastShadow = 0;
    for (INT i = 0; i < subObj.Mesh->LODData.Num(); i++) {
        FStaticMeshComponentLODInfo& lod = subObj.Mesh->LODData(i);
        lod.LightMap = nullptr;
        lod.ShadowMaps.Empty();
        lod.ShadowVertexBuffers.Empty();
    }
    subObj.Mesh->SetStaticMesh(SM);
}

// 821f5f30
void AWarDestructibleObject::UnDestroy()
{
    for (INT i = 0; i < SubObjects.Num(); i++) {
        FDestructibleSubobject& part = SubObjects(i);
        ApplyModifier(this, part, part.UndoMod, 0, nullptr);
        part.UndoMod.bApplied = 0;
        for (INT j = 0; j < part.DamageMods.Num(); j++)
            part.DamageMods(j).bApplied = 0;
        SubObjectHealths(i) = part.DefaultHealth;
    }
    for (INT i = 0; i < GeneratedEvents.Num(); i++)
        if (GeneratedEvents(i))
            GeneratedEvents(i)->TriggerCount = 0;
    SendEvent(this, FName(TEXT("UnShutDownObject")));
    if (AmbientSoundComponent)
        AmbientSoundComponent->Play();
    for (INT i = 0; i < AttachedCover.Num(); i++) {
        ACoverLink* const cover = AttachedCover(i);
        if (!cover)
            continue;
        SetCoverDisabled(cover, 0);
        for (INT slot = 0; slot < cover->Slots.Num(); slot++)
            SetCoverSlotEnabled(cover, slot, 1);
    }
    for (INT i = 0; i < 32; i++) {
        ProcessedMods[i] = 0;
        ReplicatedDamageMods[i].objIdx = 0xff;
        ReplicatedDamageMods[i].ModIdx = 0xff;
    }
}

// 821f78a8
void AWarDestructibleObject::ApplyDamageMod(INT objIdx, INT modIdx, UBOOL bPartial, AController* damageInstigator)
{
    if (Role == ROLE_Authority) {
        struct {
            INT ObjIdx;
            INT ModIdx;
            BITFIELD bPartial;
        } parms = { objIdx, modIdx, bPartial ? 1u : 0u };
        SendEvent(this, FName(TEXT("ReplicateDamageMod")), &parms);
    }
    ApplyModifier(this, SubObjects(objIdx), SubObjects(objIdx).DamageMods(modIdx), bPartial, damageInstigator);
}

// 821f7960: of all changes that are due only the one with the lowest limit is made in full
void AWarDestructibleObject::DamageSubObject(INT objIdx, INT damage, AController* eventInstigator, UClass* damType)
{
    if (!(0.f < SubObjectHealths(objIdx)))
        return;
    if (damType && bLimitDamageTypes) {
        UBOOL bVulnerable = 0;
        for (INT i = 0; i < VulnerableToDamageType.Num() && !bVulnerable; i++)
            bVulnerable = damType->IsChildOf(VulnerableToDamageType(i));
        if (!bVulnerable)
            return;
    }

    SubObjectHealths(objIdx) -= static_cast<FLOAT>(damage);
    TempDamageCache(objIdx) += static_cast<FLOAT>(damage);

    FDestructibleSubobject& part = SubObjects(objIdx);
    INT lowest = -1;
    for (INT i = 0; i < part.DamageMods.Num(); i++) {
        const FLOAT threshold = part.DamageMods(i).HealthThreshold;
        if (part.DamageMods(i).bApplied || SubObjectHealths(objIdx) > threshold)
            continue;
        if (lowest < 0) {
            lowest = i;
        } else if (threshold < part.DamageMods(lowest).HealthThreshold) {
            ApplyDamageMod(objIdx, lowest, 1, nullptr);
            lowest = i;
        } else {
            ApplyDamageMod(objIdx, i, 1, nullptr);
        }
    }
    if (lowest >= 0)
        ApplyDamageMod(objIdx, lowest, 0, nullptr);

    if (SubObjectHealths(objIdx) > 0.f)
        return;
    for (INT i = 0; i < SubObjects.Num(); i++)
        if (SubObjectHealths(i) > 0.f)
            return;
    SendEvent(this, FName(TEXT("TriggerDestroyedEvent")), &eventInstigator);
}

// 821f53c8
void AWarDestructibleObject::ResetHealths()
{
    SubObjectHealths.Empty();
    for (INT i = 0; i < SubObjects.Num(); i++)
        SubObjectHealths.AddItem(SubObjects(i).DefaultHealth);
}

// 821f55e8
void AWarDestructibleObject::PostEditChange(UProperty* property)
{
    SetupComponents();
    ResetHealths();
    Super::PostEditChange(property);
}

// 823bbda0
UBOOL AWarDestructibleObject::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags)
{
    if (traceFlags & TRACE_ComplexCollision)
        return 0;
    return (traceFlags & TRACE_Movers) || AActor::ShouldTrace(primitive, source, traceFlags);
}
