// script natives that do their work themselves.
#include <cstdint>
#include <cstring>
#include "EngineClasses.h"
#include "EngineEnums.h"
#include "UnCanvas.h"
#include "UnClass.h"
#include "UnParticle.h"
#include "UnScript.h"
#include "UnStaticMesh.h"
#include "UnWorld.h"

// 82298bf0
void UActorComponent::execSetTickGroup(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(newTickGroup);
    P_FINISH;
    TickGroup = newTickGroup;
}

// 822a27d8
void ACoverLink::execIsEdgeSlot(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_GET_UBOOL_OPTX(bIgnoreLeans, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = !bCircular && !bLooped && (IsLeftEdgeSlot(slotIdx, bIgnoreLeans) || IsRightEdgeSlot(slotIdx, bIgnoreLeans));
}

// 822a2180
void ACoverLink::execGetSlotRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_FINISH;
    *static_cast<FRotator*>(Result) = GetSlotRotation(slotIdx);
}

// 822a2098
void ACoverLink::execGetSlotLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetSlotLocation(slotIdx);
}

// 822a2010
void ADroppedPickup::execRemoveFromNavigation(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    if (PickupCache && PickupCache->InventoryCache == this)
        PickupCache->InventoryCache = nullptr;
}

// 821d7dc0
void AFileWriter::execLogf(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(logString);
    P_FINISH;
}

// 822a1c40
void AFileWriter::execOpenFile(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(inFilename);
    P_GET_OPTX(BYTE, inFileType, 0);
    P_GET_OPTX(FString, inExtension, FString());
    P_GET_UBOOL_OPTX(bUnique, 0);
    P_GET_UBOOL_OPTX(bIncludeTimeStamp, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = 0;
}

// 822a1730
void AGameInfo::execDoNavFearCostFallOff(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    INT total = 0;
    for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint)
        if (nav->FearCost > 0) {
            nav->FearCost = static_cast<INT>(nav->FearCost * FearCostFallOff);
            total += nav->FearCost;
        }
    bDoFearCostFallOff = total > 0;
}

// 822a1460
void UHeightFogComponent::execSetEnabled(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bSetEnabled);
    P_FINISH;
    if (bEnabled != bSetEnabled) {
        bEnabled = bSetEnabled;
        bDirty = 1;
    }
}

// 822a1278
void AHUD::execDraw2DLine(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(x1);
    P_GET_INT(y1);
    P_GET_INT(x2);
    P_GET_INT(y2);
    P_GET_STRUCT(FColor, lineColor);
    P_FINISH;
    DrawLine2D(static_cast<FCanvas*>(Canvas->Canvas), FVector2D{static_cast<FLOAT>(x1), static_cast<FLOAT>(y1)}, FVector2D{static_cast<FLOAT>(x2), static_cast<FLOAT>(y2)}, MakeLinearColor(lineColor));
}

// 822a1110
void AHUD::execDraw3DLine(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, start);
    P_GET_STRUCT(FVector, end);
    P_GET_STRUCT(FColor, lineColor);
    P_FINISH;
    GWorld->LineBatcher->DrawLine(start, end, lineColor, GWorld->LineBatcher->DefaultLifeTime, SDPG_World);
}

// 8229ca78
void APlayerReplicationInfo::execAreUniqueNetIdsEqual(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APlayerReplicationInfo, other);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = other && !memcmp(&UniqueId, &other->UniqueId, sizeof(UniqueId));
}

// 823ff760
void UPrimitiveComponent::execSetAbsolute(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bNewTranslation, AbsoluteTranslation);
    P_GET_UBOOL_OPTX(bNewRotation, AbsoluteRotation);
    P_GET_UBOOL_OPTX(bNewScale, AbsoluteScale);
    P_FINISH;
    AbsoluteTranslation = bNewTranslation;
    AbsoluteRotation = bNewRotation;
    AbsoluteScale = bNewScale;
    if (bAttached)
        UpdateTransform();
}

// 823ff618
void UPrimitiveComponent::execSetScale3D(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newScale3D);
    P_FINISH;
    if (newScale3D != Scale3D) {
        Scale3D = newScale3D;
        ConditionalUpdateTransform();
    }
}

// 823ff548
void UPrimitiveComponent::execSetScale(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newScale);
    P_FINISH;
    if (newScale != Scale) {
        Scale = newScale;
        if (bAttached)
            UpdateTransform();
    }
}

// 823ff460
void UPrimitiveComponent::execSetRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, newRotation);
    P_FINISH;
    if (newRotation.Pitch != Rotation.Pitch || newRotation.Yaw != Rotation.Yaw || newRotation.Roll != Rotation.Roll) {
        Rotation = newRotation;
        if (bAttached)
            UpdateTransform();
    }
}

// 823ff368
void UPrimitiveComponent::execSetTranslation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newTranslation);
    P_FINISH;
    if (newTranslation != Translation) {
        Translation = newTranslation;
        if (bAttached)
            UpdateTransform();
    }
}

// 823fe558
void UPrimitiveComponent::execSetTraceBlocking(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewBlockZeroExtent);
    P_GET_UBOOL(bNewBlockNonZeroExtent);
    P_FINISH;
    BlockZeroExtent = bNewBlockZeroExtent;
    BlockNonZeroExtent = bNewBlockNonZeroExtent;
}

// 8229aa50
void USettings::execGetSettingsDataDateTime(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_GET_INT_REF(out1);
    P_GET_INT_REF(out2);
    P_FINISH;
    const UBOOL bIsDate = data->Type == SDT_DateTime;
    *out1 = bIsDate ? data->Value1 : 0;
    *out2 = bIsDate ? static_cast<INT>(reinterpret_cast<std::intptr_t>(data->Value2)) : 0;
}

// 8229a868
void USettings::execGetSettingsDataBlob(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_GET_STRUCT_REF(TArray<BYTE>, outBlob);
    P_FINISH;
    outBlob->Empty(data->Type == SDT_Blob ? data->Value1 : 0);
    if (data->Type == SDT_Blob) {
        outBlob->AddZeroed(data->Value1);
        std::memcpy(outBlob->GetData(), data->Value2, data->Value1);
    }
}

// 8229a760
void USettings::execGetSettingsDataInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_FINISH;
    *static_cast<INT*>(Result) = data->GetInt();
}

// 8229a650
void USettings::execGetSettingsDataFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = data->GetFloat();
}

// 8229a4f0
void USettings::execGetSettingsDataString(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_FINISH;
    *static_cast<FString*>(Result) = FString(data->GetString());
}

// 8229a3e0
void USettings::execEmptySettingsData(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_FINISH;
    data->Empty();
}

// 8229a258
void USettings::execSetSettingsData(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_GET_STRUCT_REF(FSettingsData, source);
    P_FINISH;
    *data = *source;
}

// 8229a0e0
void USettings::execSetSettingsDataBlob(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_GET_STRUCT_REF(TArray<BYTE>, inBlob);
    P_FINISH;
    data->SetData(static_cast<DWORD>(inBlob->Num()), inBlob->GetData());
}

// 82299f60
void USettings::execSetSettingsDataDateTime(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_GET_INT(in1);
    P_GET_INT(in2);
    P_FINISH;
    data->Empty();
    data->Value1 = in1;
    data->Value2 = reinterpret_cast<void*>(static_cast<std::intptr_t>(in2));
    data->Type = SDT_DateTime;
}

// 82299e38
void USettings::execSetSettingsDataInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_GET_INT(value);
    P_FINISH;
    data->SetData(value);
}

// 82299d08
void USettings::execSetSettingsDataFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_GET_FLOAT(value);
    P_FINISH;
    data->SetData(value);
}

// 82299b90
void USettings::execSetSettingsDataString(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FSettingsData, data);
    P_GET_STR(value);
    P_FINISH;
    data->SetData(*value);
}

// 82299418
void AWorldInfo::execIsMapChangeReady(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    *static_cast<UBOOL*>(Result) = engine && engine->LevelsToLoadForPendingMapChange.Num() > 0
        && engine->LevelsToLoadForPendingMapChange.Num() == engine->LoadedLevelsForPendingMapChange.Num();
}

// 82299380
void AWorldInfo::execIsPreparingMapChange(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    *static_cast<UBOOL*>(Result) = engine && engine->LevelsToLoadForPendingMapChange.Num() > 0;
}

// 82299280
void AWorldInfo::execPrepareMapChange(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(TArray<FName>, levelNames);
    P_FINISH;
    if (UGameEngine* const engine = Cast<UGameEngine>(GEngine))
        engine->PrepareMapChange(*levelNames);
}

// 82298f80
void AWorldInfo::execForceGarbageCollection(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    GWorld->TimeSinceGarbageCollection = GEngine->TimeBetweenPurgingPendingKillObjects + 1.f;
}

// 82298f10
void AWorldInfo::execIsConsoleBuild(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = 1;
}

// 82298d48
void AWorldInfo::execGetGameSequence(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const TArray<USequence*>& sequences = GWorld->CurrentLevel->GameSequences;
    *static_cast<USequence**>(Result) = sequences.Num() ? sequences(0) : nullptr;
}

// 822443d8
void UTerrainLayerSetup::execSetMaterials(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(TArray<FTerrainFilteredMaterial>, newMaterials);
    P_FINISH;
}

// 82244d50
void AKActor::execGetKActorPhysMaterial(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    UPhysicalMaterial* material = StaticMeshComponent->PhysMaterialOverride;
    const UStaticMesh* const mesh = StaticMeshComponent->StaticMesh;
    if (!material && mesh && mesh->BodySetup)
        material = mesh->BodySetup->PhysMaterial;
    *static_cast<UPhysicalMaterial**>(Result) = material ? material : GEngine->DefaultPhysMaterial;
}

// 8224ade0
void USequence::execSetEnabled(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bInEnabled);
    P_FINISH;
    bEnabled = bInEnabled;
}

// 8224a638
void USequenceObject::execGetWorldInfo(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<AWorldInfo**>(Result) = GWorld ? GWorld->GetWorldInfo() : nullptr;
}

// 8224a520
void USequenceObject::execScriptLog(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(logText);
    P_GET_UBOOL_OPTX(bWarning, 1);
    P_FINISH;
}

// 822572f8
void UParticleSystemComponent::execGetSkipUpdateDynamicDataDuringTick(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = bSkipUpdateDynamicDataDuringTick;
}

// 82257240
void UParticleSystemComponent::execSetSkipUpdateDynamicDataDuringTick(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bInSkip);
    P_FINISH;
    bSkipUpdateDynamicDataDuringTick = bInSkip;
}

// 822f0080
void UInteraction::execInputChar(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(controllerId);
    P_GET_STR(unicode);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = InputChar(controllerId, (*unicode)[0]);
}

// 822a7bd8
void UEngine::execGetAdditionalFont(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(additionalFontIndex);
    P_FINISH;
    *static_cast<UFont**>(Result) = GEngine->AdditionalFonts(additionalFontIndex);
}

// 822a7b60
void UEngine::execGetLargeFont(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UFont**>(Result) = GEngine->LargeFont;
}

// 822a7ae8
void UEngine::execGetMediumFont(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UFont**>(Result) = GEngine->MediumFont;
}

// 822a7a70
void UEngine::execGetSmallFont(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UFont**>(Result) = GEngine->SmallFont;
}

// 822a79f8
void UEngine::execGetTinyFont(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UFont**>(Result) = GEngine->TinyFont;
}

// 822a7978
void UEngine::execGetCurrentWorldInfo(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<AWorldInfo**>(Result) = GWorld->GetWorldInfo();
}

// 82429020
void UGameEngine::execGetOnlineSubsystem(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    *static_cast<UOnlineSubsystem**>(Result) = engine ? engine->OnlineSubsystem : nullptr;
}
