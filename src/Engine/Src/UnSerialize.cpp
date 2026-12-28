// the native data that components, actors, sounds, fonts and sequence actions keep in a package next to their properties.
#if defined(__ARM_NEON)
#include "PortNeon.h"
#endif
#include <cmath>
#include "EngineClasses.h"
#include "EngineEnums.h"
#include "UnLinker.h"
#include "UnMap.h"
#include "UnSoundPieces.h"

bool operator==(const FGuid& a, const FGuid& b) { return a.A == b.A && a.B == b.B && a.C == b.C && a.D == b.D; }

static FArchive& operator<<(FArchive& ar, FUIMouseCursor& cursor) // in 82363028
{
    ar << cursor.CursorStyle;
    return SerializeObject(ar, cursor.Cursor);
}
static FArchive& operator<<(FArchive& ar, FSoundNodeEditorData& data) { return ar << data.NodePosX << data.NodePosY; }
static FArchive& operator<<(FArchive& ar, FSavedTransform& transform) { return ar << transform.Location << transform.Rotation; }
static FArchive& operator<<(FArchive& ar, FFontCharacter& c)
{
    return ar << c.StartU << c.StartV << c.USize << c.VSize << c.TextureIndex; // 82527a50
}
static FArchive& operator<<(FArchive& ar, FWaveformSample& s)
{
    return ar << s.LeftAmplitude << s.RightAmplitude << s.LeftFunction << s.RightFunction << s.Duration; // 82527fd8
}

// 823fe0c8
void UPrimitiveComponent::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x111) {
        FGuid unused;
        ar << unused;
    }
    if (!ar.ArIsSaving && !ar.ArIsLoading)
        SerializeObject(ar, BodyInstance);
}

// 823961a8: controllers are no longer kept in a level
void AController::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0xfd) {
        bDeleteMe = 1;
        ObjectFlags |= RF_PendingKill;
    }
}

// 823a29d0
void ANavigationPoint::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer >= 0x108)
        return;
    DrawScale = static_cast<AActor*>(Class->GetDefaultObject())->DrawScale;
    for (INT i = 0; i < Components.Num(); i++) // 823b5dc8
        if (Components(i))
            Components(i)->bDirty = 1;
    bNetDirty = 1;
}

// 823229d0
void ABrush::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x100)
        PolyFlags &= 0xfffff1ff;
}

// 82323160
void ALevelStreamingVolume::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x170) {
        Usage = bMakeVisibleAfterLoad ? 1 : 0;
        bMakeVisibleAfterLoad = 0;
    }
}

// 82301488: the older alignments had a value for none in front
void UUIComp_AutoAlignment::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (!ar.ArIsLoading || ar.ArVer >= 0x151)
        return;
    HorzAlignment = (Horizontal ? Horizontal : 4) - 1;
    VertAlignment = (Vertical ? Vertical : 4) - 1;
}

// 8246f028
void USoundNodeWave::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << FileType;
    if (ar.ArVer < 0x10a)
        RawData.SerializeLazyArray(ar, this);
    else if (!LoadSoundPieces(ar, this))
        RawData.Serialize(ar, this);
    if (ar.ArVer > 0x146)
        CachedCookedXbox360Data.Serialize(ar, this);
    if (ar.ArIsLoading && ar.ArVer < 0xf4) {
        Volume = 0.75f;
        Pitch = 1.f;
    }
}

// 8246e418: the positions in the editor are read and thrown away
void USoundCue::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << EditorData;
    if (ar.ArIsLoading)
        EditorData.Empty();
}

// 824f3878
void APrefabInstance::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << ArchetypeToInstanceMap << PI_ObjectMap;
}

// 824077d0
void USeqAct_Interp::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer > 0x15e)
        ar << SavedActorTransforms;
}

// 8245be70
void UPhysicsAssetInstance::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << CollisionDisableTable;
}

// 82527360
void UFont::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << Characters << Textures << Kerning << CharRemap << IsRemapped;
}

// 825274d8
void UMultiFont::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << ResolutionTestTable;
}

// 82527cb8: on to the next sample when the time of this one is over
void UForceFeedbackManager::Tick(FLOAT deltaTime)
{
    ElapsedTime += deltaTime;
    const FLOAT duration = FFWaveform->Samples(CurrentSample).Duration;
    if (ElapsedTime < duration)
        return;
    ElapsedTime -= duration;
    if (++CurrentSample != FFWaveform->Samples.Num())
        return;
    if (!FFWaveform->bIsLooping) {
        FFWaveform = nullptr;
        return;
    }
    CurrentSample = 0;
    ElapsedTime = 0.f;
}

// 82527e40: the flag is the top bit of a whole word in the file
void UForceFeedbackWaveform::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    DWORD flags = bIsLooping ? 0x80000000 : 0;
    ar << flags;
    bIsLooping = flags >> 31;
    ar << Samples;
}

// 82528200: older files kept other values than 1 in the hide flag of a curve
void UInterpCurveEdSetup::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (!ar.ArIsLoading || !Linker || Linker->ArVer >= 0xcb)
        return;
    for (INT tab = 0; tab < Tabs.Num(); tab++)
        for (INT i = Tabs(tab).Curves.Num() - 1; i >= 0; i--) {
            FCurveEdEntry& curve = Tabs(tab).Curves(i);
            if (curve.bHideCurve)
                curve.bHideCurve = 1;
        }
}

// the waves of a playing sound are not objects. only what they refer to is visited.
static void SerializeWave(FArchive& ar, FWaveInstance* wave) // 822e4ca8
{
    if (ar.ArIsLoading || ar.ArIsSaving || !wave)
        return;
    SerializeObject(ar, wave->WaveData);
    SerializeObject(ar, wave->NotifyBufferFinishedHook);
    SerializeObject(ar, wave->AudioComponent);
}
static void SerializeWaveMap(FArchive& ar, TMap<USoundNode*, FWaveInstance*>& map) // 822e7a78
{
    using FPair = TMap<USoundNode*, FWaveInstance*>::FPair;
    ar.CountBytes(map.Pairs.ArrayNum * sizeof(FPair), map.Pairs.ArrayMax * sizeof(FPair));
    INT count = map.Num();
    ar << count;
    for (INT i = 0; i < map.Num(); i++) {
        SerializeObject(ar, map.Pairs(i).Key);
        SerializeWave(ar, map.Pairs(i).Value);
    }
}

// 822e59e0: the state of a playing sound is never in a file
void UAudioComponent::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArIsLoading || ar.ArIsSaving)
        return;
    SerializeObject(ar, CueFirstNode);
    ar.CountBytes(WaveInstances.ArrayNum * sizeof(FWaveInstance*), WaveInstances.ArrayMax * sizeof(FWaveInstance*));
    INT count = WaveInstances.Num();
    ar << count;
    for (INT i = 0; i < WaveInstances.Num(); i++)
        SerializeWave(ar, WaveInstances(i));
    ar << SoundNodeOffsetMap;
    SerializeWaveMap(ar, SoundNodeWaveMap);
    SerializeWaveMap(ar, SoundNodeResetWaveMap);
    SerializeObject(ar, CurrentNotifyBufferFinishedHook);
}

// 82360250: the older key was the class of the state instead of its default object
void UUIStyle::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer >= 0xff || !ar.ArIsLoading) {
        ar << StateDataMap;
        return;
    }
    TMap<UClass*, UUIStyle_Data*> older;
    ar << older;
    for (INT i = 0; i < older.Num(); i++)
        if (UObject* state = older.Pairs(i).Key->GetDefaultObject())
            StateDataMap.Set(static_cast<UUIState*>(state), older.Pairs(i).Value);
}

// 8235fe18
void UUISkin::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArIsLoading && ar.ArVer < 0x112) {
        MarkPackageDirty();
        TMap<FGuid, FGuid> unused;
        ar << unused;
    }
    if (!ar.ArIsLoading || ar.ArVer > 0x104)
        ar << CursorMap;
}

static FArchive& operator<<(FArchive& ar, FInputKeyAction& action) // 822f6cb0
{
    ar << action.InputKeyName << action.InputKeyState;
    if (!ar.ArIsLoading || ar.ArVer > 0x11d)
        return ar << action.ActionsToExecute;
    action.ActionsToExecute.Empty();
    UUIAction* single = nullptr;
    SerializeObject(ar, single);
    if (single)
        action.ActionsToExecute.AddItem(single);
    return ar;
}

// 8233a7b8: the older map had one action for a key, which ran when the key was released
void UUIEvent_ProcessInput::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (!ar.ArIsLoading || ar.ArVer > 0x100) {
        if (!ar.ArIsPersistent)
            ar << ActionMap;
        return;
    }
    TMap<FName, UUIAction*> older;
    ar << older;
    for (INT i = 0; i < older.Num(); i++) {
        FInputKeyAction action{};
        action.InputKeyName = older.Pairs(i).Key;
        action.InputKeyState = 1;
        if (older.Pairs(i).Value)
            action.ActionsToExecute.AddItem(older.Pairs(i).Value);
        TArray<FInputKeyAction> known;
        ActionMap.MultiFind(action.InputKeyName, known);
        UBOOL found = 0;
        for (INT k = 0; k < known.Num(); k++) // 822f7ee0, the actions are not compared
            found |= known(k).InputKeyName == action.InputKeyName && known(k).InputKeyState == action.InputKeyState;
        if (!found)
            ActionMap.AddPair(action.InputKeyName, action);
    }
}

// 822c0d60
void UUIDataStore_GameResource::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArIsPersistent)
        return;
    for (INT i = 0; i < ListElementProviders.Num(); i++) {
        UUIResourceDataProvider* provider = ListElementProviders.Pairs(i).Value;
        SerializeObject(ar, provider);
    }
}

// 825a5020: each four planes become a row of x, y, z and w. the first plane of the last group fills up what is missing.
UBOOL FConvexVolume::IntersectBox(const FVector& origin, const FVector& extent) const
{
#if defined(__ARM_NEON)
    const FPlane* row = PermutedPlanes.GetData();
    for (INT i = 0; i < PermutedPlanes.Num(); i += 4, row += 4) {
        const float32x4_t x = vld1q_f32(&row[0].X), y = vld1q_f32(&row[1].X), z = vld1q_f32(&row[2].X);
        const float32x4_t distance = vsubq_f32(vaddq_f32(vaddq_f32(vmulq_n_f32(x, origin.X), vmulq_n_f32(y, origin.Y)), vmulq_n_f32(z, origin.Z)), vld1q_f32(&row[3].X));
        const float32x4_t reach =
            vaddq_f32(vaddq_f32(vmulq_n_f32(vabsq_f32(x), extent.X), vmulq_n_f32(vabsq_f32(y), extent.Y)), vmulq_n_f32(vabsq_f32(z), extent.Z));
        const uint32x4_t outside = port::Above(distance, reach);
        if (vget_lane_u64(vreinterpret_u64_u32(vorr_u32(vget_low_u32(outside), vget_high_u32(outside))), 0))
            return 0;
    }
    return 1;
#else
    for (INT i = 0; i < PermutedPlanes.Num(); i += 4)
        for (INT k = 0; k < 4; k++) {
            const FLOAT x = (&PermutedPlanes(i).X)[k], y = (&PermutedPlanes(i + 1).X)[k], z = (&PermutedPlanes(i + 2).X)[k];
            const FLOAT distance = origin.X * x + origin.Y * y + origin.Z * z - (&PermutedPlanes(i + 3).X)[k];
            const FLOAT reach = extent.X * std::fabs(x) + extent.Y * std::fabs(y) + extent.Z * std::fabs(z);
            if (distance > reach)
                return 0;
        }
    return 1;
#endif
}
void FConvexVolume::Init()
{
    PermutedPlanes.Empty((Planes.Num() + 3) / 4 * 4);
    for (INT first = 0; first < Planes.Num(); first += 4) {
        const FPlane* p[4];
        for (INT k = 0; k < 4; k++)
            p[k] = &Planes(first + k < Planes.Num() ? first + k : first);
        PermutedPlanes.AddItem(FPlane{{p[0]->X, p[1]->X, p[2]->X}, p[3]->X});
        PermutedPlanes.AddItem(FPlane{{p[0]->Y, p[1]->Y, p[2]->Y}, p[3]->Y});
        PermutedPlanes.AddItem(FPlane{{p[0]->Z, p[1]->Z, p[2]->Z}, p[3]->Z});
        PermutedPlanes.AddItem(FPlane{{p[0]->W, p[1]->W, p[2]->W}, p[3]->W});
    }
}
FArchive& operator<<(FArchive& ar, FConvexVolume& volume) // 825a5e38
{
    ar << volume.Planes << volume.PermutedPlanes;
    if (ar.ArIsLoading && ar.ArVer < 0x150)
        volume.Init();
    return ar;
}

// 8250ea58
void ULightComponent::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer > 0x125)
        ar << InclusionConvexVolumes << ExclusionConvexVolumes;
}

// cooked shapes of the physics library, one block of bytes for each convex part
FArchive& operator<<(FArchive& ar, FKCachedConvexDataElement& element) { return ar << element.ConvexElementData; }
FArchive& operator<<(FArchive& ar, FKCachedConvexData& data) { return ar << data.CachedConvexElements; } // 82442d10

// 824595f8
void URB_BodySetup::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer > 0x165)
        ar << PreCachedPhysData; // 82441828
}
