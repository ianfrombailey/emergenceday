// the tracks of a matinee that move a number or a colour, and those that switch views and fire events.
#include "UnInterpCurve.h"
#include "UnInterpKeys.h"
#include "EngineNames.h"
#include "UnWorld.h"

// 82347248: only numbers and vectors can be animated
static UBOOL IsAnimatable(UProperty* property)
{
    if (property->IsA(UFloatProperty::StaticClass()))
        return 1;
    auto* const structProperty = Cast<UStructProperty>(property);
    return structProperty && structProperty->Struct->GetFName() == NAME_Vector;
}

static UActorComponent* FindActorComponent(AActor* actor, FName name)
{
    for (INT i = 0; i < actor->Components.Num(); i++)
        if (actor->Components(i) && actor->Components(i)->GetFName() == name)
            return actor->Components(i);
    TArray<UComponent*> components;
    actor->CollectComponents(components);
    for (INT i = 0; i < components.Num(); i++)
        if (TemplateNameOf(components(i)) == name)
            return static_cast<UActorComponent*>(components(i));
    return nullptr;
}

// 82347350: the path is a property, a member of a struct (Struct.Member) or a property of a component (Component.Property)
BYTE* FindPropertyContainer(INT& offset, AActor* actor, FName path)
{
    FString left, right;
    if (!path.ToString().Split(TEXT("."), &left, &right)) {
        UProperty* const property = actor->Class->FindField<UProperty, CLASS_IsAUProperty>(*path.ToString());
        if (!property || !IsAnimatable(property))
            return nullptr;
        offset = property->Offset;
        return reinterpret_cast<BYTE*>(actor);
    }

    if (auto* const structProperty = actor->Class->FindField<UStructProperty, 0>(*left)) {
        UProperty* const member = structProperty->Struct->FindField<UProperty, CLASS_IsAUProperty>(*right);
        if (!member || !IsAnimatable(member))
            return nullptr;
        offset = structProperty->Offset + member->Offset;
        return reinterpret_cast<BYTE*>(actor);
    }

    const FName componentName(*left), propertyName(*right);
    UActorComponent* const component = FindActorComponent(actor, componentName);
    if (!component)
        return nullptr;
    UProperty* const property = component->Class->FindField<UProperty, CLASS_IsAUProperty>(*propertyName.ToString());
    if (!property || !IsAnimatable(property))
        return nullptr;
    offset = property->Offset;
    return reinterpret_cast<BYTE*>(component);
}

// 824083e0
INT UInterpTrackFloatBase::GetNumKeyframes() { return FloatTrack.Points.Num(); }
// 8240a238
void UInterpTrackFloatBase::GetTimeRange(FLOAT& startTime, FLOAT& endTime) { GetCurveTimeRange(FloatTrack, startTime, endTime); }
// 8240a288
FLOAT UInterpTrackFloatBase::GetKeyframeTime(INT keyIndex) { return GetCurveKeyTime(FloatTrack, keyIndex); }

// 8240a2c0
INT UInterpTrackFloatBase::SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder)
{
    if (keyIndex < 0 || keyIndex >= FloatTrack.Points.Num())
        return keyIndex;
    if (bUpdateOrder)
        keyIndex = MoveCurvePoint(FloatTrack, keyIndex, newTime);
    else
        FloatTrack.Points(keyIndex).InVal = newTime;
    AutoSetTangents(FloatTrack, CurveTension);
    return keyIndex;
}

// 8240a350
void UInterpTrackFloatBase::RemoveKeyframe(INT keyIndex)
{
    if (keyIndex < 0 || keyIndex >= FloatTrack.Points.Num())
        return;
    FloatTrack.Points.Remove(keyIndex);
    AutoSetTangents(FloatTrack, CurveTension);
}

// 8240a3b8
INT UInterpTrackFloatBase::DuplicateKeyframe(INT keyIndex, FLOAT newTime)
{
    if (keyIndex < 0 || keyIndex >= FloatTrack.Points.Num())
        return -1;
    const INT added = DuplicateCurveKey(FloatTrack, keyIndex, newTime);
    AutoSetTangents(FloatTrack, CurveTension);
    return added;
}

// 8240a4a0
UBOOL UInterpTrackFloatBase::GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition)
{
    return GetClosestCurveKey(FloatTrack, position, ignoreKeys, snapPosition);
}

// 8240a558
void UInterpTrackFloatBase::PostEditChange(UProperty* property)
{
    AutoSetTangents(FloatTrack, CurveTension);
    UObject::PostEditChange(property);
}

// 824083e0
INT UInterpTrackVectorBase::GetNumKeyframes() { return VectorTrack.Points.Num(); }
// 824083e8
void UInterpTrackVectorBase::GetTimeRange(FLOAT& startTime, FLOAT& endTime) { GetCurveTimeRange(VectorTrack, startTime, endTime); }
// 8240a5a8
FLOAT UInterpTrackVectorBase::GetKeyframeTime(INT keyIndex) { return GetCurveKeyTime(VectorTrack, keyIndex); }

// 8240a5d8
INT UInterpTrackVectorBase::SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder)
{
    if (keyIndex < 0 || keyIndex >= VectorTrack.Points.Num())
        return keyIndex;
    if (bUpdateOrder)
        keyIndex = MoveCurvePoint(VectorTrack, keyIndex, newTime);
    else
        VectorTrack.Points(keyIndex).InVal = newTime;
    AutoSetTangents(VectorTrack, CurveTension);
    return keyIndex;
}

// 8240a660
void UInterpTrackVectorBase::RemoveKeyframe(INT keyIndex)
{
    if (keyIndex < 0 || keyIndex >= VectorTrack.Points.Num())
        return;
    VectorTrack.Points.Remove(keyIndex);
    AutoSetTangents(VectorTrack, CurveTension);
}

// 8240a6c8
INT UInterpTrackVectorBase::DuplicateKeyframe(INT keyIndex, FLOAT newTime)
{
    if (keyIndex < 0 || keyIndex >= VectorTrack.Points.Num())
        return -1;
    const INT added = DuplicateCurveKey(VectorTrack, keyIndex, newTime);
    AutoSetTangents(VectorTrack, CurveTension);
    return added;
}

// 8240a790
UBOOL UInterpTrackVectorBase::GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition)
{
    return GetClosestCurveKey(VectorTrack, position, ignoreKeys, snapPosition);
}

// 8240a848
void UInterpTrackVectorBase::PostEditChange(UProperty* property)
{
    AutoSetTangents(VectorTrack, CurveTension);
    UObject::PostEditChange(property);
}

// 8240a898: a key with the value the property has now
INT UInterpTrackFloatProp::AddKeyframe(FLOAT time, UInterpTrackInst* trackInst)
{
    if (!static_cast<UInterpTrackInstFloatProp*>(trackInst)->FloatProp)
        return -1;
    const INT index = AddCurvePoint(FloatTrack, time, {});
    FloatTrack.Points(index).InterpMode = CIM_CurveAuto;
    UpdateKeyframe(index, trackInst);
    AutoSetTangents(FloatTrack, CurveTension);
    return index;
}
// 8240a930
void UInterpTrackFloatProp::UpdateKeyframe(INT keyIndex, UInterpTrackInst* trackInst)
{
    const auto* const value = static_cast<FLOAT*>(static_cast<UInterpTrackInstFloatProp*>(trackInst)->FloatProp);
    if (!value || keyIndex < 0 || keyIndex >= FloatTrack.Points.Num())
        return;
    FloatTrack.Points(keyIndex).OutVal = *value;
    AutoSetTangents(FloatTrack, CurveTension);
}
// 8240de38
void UInterpTrackFloatProp::PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) { UpdateTrack(newPosition, trackInst, 0); }
// 8240a980
void UInterpTrackFloatProp::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL)
{
    AActor* const actor = GetTrackActor(trackInst);
    auto* const value = static_cast<FLOAT*>(static_cast<UInterpTrackInstFloatProp*>(trackInst)->FloatProp);
    if (!actor || !value)
        return;
    *value = EvalCurve(FloatTrack, newPosition, *value);
    actor->ForceUpdateComponents(0);
}

// 8240aa40
void UInterpTrackInstFloatProp::SaveActorState(UInterpTrack*)
{
    if (GetTrackActor(this) && FloatProp)
        ResetFloat = *static_cast<FLOAT*>(FloatProp);
}
// 8240aa78
void UInterpTrackInstFloatProp::RestoreActorState(UInterpTrack*)
{
    AActor* const actor = GetTrackActor(this);
    if (!actor || !FloatProp)
        return;
    *static_cast<FLOAT*>(FloatProp) = ResetFloat;
    actor->ConditionalUpdateComponents(0);
}
// 8240aac8
void UInterpTrackInstFloatProp::InitTrackInst(UInterpTrack* track)
{
    AActor* const actor = GetTrackActor(this);
    if (!actor)
        return;
    INT offset = 0;
    BYTE* const container = FindPropertyContainer(offset, actor, Cast<UInterpTrackFloatProp>(track)->PropertyName);
    FloatProp = container ? container + offset : nullptr;
}

// 8240ab80: a key with the value the property has now
INT UInterpTrackVectorProp::AddKeyframe(FLOAT time, UInterpTrackInst* trackInst)
{
    if (!static_cast<UInterpTrackInstVectorProp*>(trackInst)->VectorProp)
        return -1;
    const INT index = AddCurvePoint(VectorTrack, time, {});
    VectorTrack.Points(index).InterpMode = CIM_CurveAuto;
    UpdateKeyframe(index, trackInst);
    AutoSetTangents(VectorTrack, CurveTension);
    return index;
}
// 8240ac28
void UInterpTrackVectorProp::UpdateKeyframe(INT keyIndex, UInterpTrackInst* trackInst)
{
    const auto* const value = static_cast<FVector*>(static_cast<UInterpTrackInstVectorProp*>(trackInst)->VectorProp);
    if (!value || keyIndex < 0 || keyIndex >= VectorTrack.Points.Num())
        return;
    VectorTrack.Points(keyIndex).OutVal = *value;
    AutoSetTangents(VectorTrack, CurveTension);
}
// 8240de38
void UInterpTrackVectorProp::PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) { UpdateTrack(newPosition, trackInst, 0); }
// 8240ac88
void UInterpTrackVectorProp::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL)
{
    AActor* const actor = GetTrackActor(trackInst);
    auto* const value = static_cast<FVector*>(static_cast<UInterpTrackInstVectorProp*>(trackInst)->VectorProp);
    if (!actor || !value)
        return;
    *value = EvalCurve(VectorTrack, newPosition, *value);
    actor->ForceUpdateComponents(0);
}

// 8240ad60
void UInterpTrackInstVectorProp::SaveActorState(UInterpTrack*)
{
    if (GetTrackActor(this) && VectorProp)
        ResetVector = *static_cast<FVector*>(VectorProp);
}
// 8240adb0
void UInterpTrackInstVectorProp::RestoreActorState(UInterpTrack*)
{
    AActor* const actor = GetTrackActor(this);
    if (!actor || !VectorProp)
        return;
    *static_cast<FVector*>(VectorProp) = ResetVector;
    actor->ConditionalUpdateComponents(0);
}
// 8240ae18
void UInterpTrackInstVectorProp::InitTrackInst(UInterpTrack* track)
{
    AActor* const actor = GetTrackActor(this);
    if (!actor)
        return;
    INT offset = 0;
    BYTE* const container = FindPropertyContainer(offset, actor, Cast<UInterpTrackVectorProp>(track)->PropertyName);
    VectorProp = container ? container + offset : nullptr;
}

// 8240db90
static INT AddAutoKey(FInterpCurveFloat& curve, FLOAT time, FLOAT tension)
{
    const INT index = AddCurvePoint(curve, time, 0.f);
    curve.Points(index).InterpMode = CIM_CurveAuto;
    AutoSetTangents(curve, tension);
    return index;
}
static INT AddAutoKey(FInterpCurveVector& curve, FLOAT time, FLOAT tension, const FVector& value)
{
    const INT index = AddCurvePoint(curve, time, value);
    curve.Points(index).InterpMode = CIM_CurveAuto;
    AutoSetTangents(curve, tension);
    return index;
}
INT UInterpTrackFade::AddKeyframe(FLOAT time, UInterpTrackInst*) { return AddAutoKey(FloatTrack, time, CurveTension); }
INT UInterpTrackSlomo::AddKeyframe(FLOAT time, UInterpTrackInst*) { return AddAutoKey(FloatTrack, time, CurveTension); }
INT UInterpTrackFloatParticleParam::AddKeyframe(FLOAT time, UInterpTrackInst*) { return AddAutoKey(FloatTrack, time, CurveTension); }
INT UInterpTrackFloatMaterialParam::AddKeyframe(FLOAT time, UInterpTrackInst*) { return AddAutoKey(FloatTrack, time, CurveTension); }
// 8240ddc8
INT UInterpTrackVectorMaterialParam::AddKeyframe(FLOAT time, UInterpTrackInst*) { return AddAutoKey(VectorTrack, time, CurveTension, {}); }
// 8240e0c0
INT UInterpTrackColorScale::AddKeyframe(FLOAT time, UInterpTrackInst*)
{
    return AddAutoKey(VectorTrack, time, CurveTension, MakeVector(1.f, 1.f, 1.f));
}

// the camera of the player the group works on
static ACamera* GetTrackCamera(const UInterpTrackInst* trackInst)
{
    const auto* const player = Cast<APlayerController>(GetTrackActor(trackInst));
    return player && player->PlayerCamera && !player->PlayerCamera->bDeleteMe ? player->PlayerCamera : nullptr;
}
// the same without a look at the actor being deleted
static ACamera* GetTrackCameraAtEnd(const UInterpTrackInst* trackInst)
{
    const auto* const player = Cast<APlayerController>(static_cast<UInterpGroupInst*>(trackInst->Outer)->GroupActor);
    return player && player->PlayerCamera && !player->PlayerCamera->bDeleteMe ? player->PlayerCamera : nullptr;
}

// 8240bd38
void UInterpTrackFade::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL)
{
    ACamera* const camera = GetTrackCamera(trackInst);
    if (!camera)
        return;
    camera->bEnableFading = 1;
    const FLOAT amount = EvalCurve(FloatTrack, newPosition);
    camera->FadeAmount = amount >= 0.f ? (amount < 1.f ? amount : 1.f) : 0.f;
}
// 8240be30
void UInterpTrackInstFade::TermTrackInst(UInterpTrack*)
{
    if (ACamera* const camera = GetTrackCameraAtEnd(this)) {
        camera->bEnableFading = 0;
        camera->FadeAmount = 0.f;
    }
}

// 8240e130
void UInterpTrackColorScale::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL)
{
    if (ACamera* const camera = GetTrackCamera(trackInst)) {
        camera->bEnableColorScaling = 1;
        camera->ColorScale = EvalCurve(VectorTrack, newPosition);
    }
}
// 8240e220
void UInterpTrackColorScale::SetTrackToSensibleDefault()
{
    VectorTrack.Points.Empty();
    AddCurvePoint(VectorTrack, 0.f, MakeVector(1.f, 1.f, 1.f));
}
// 8240e2a8
void UInterpTrackInstColorScale::TermTrackInst(UInterpTrack*)
{
    if (ACamera* const camera = GetTrackCameraAtEnd(this)) {
        camera->bEnableColorScaling = 0;
        camera->ColorScale = MakeVector(1.f, 1.f, 1.f);
    }
}

// the clients hear of the new speed at once
static void ReplicateTimeDilation(AWorldInfo* info)
{
    info->NetUpdateTime = info->TimeSeconds - 1.f;
    info->bNetDirty = 1;
}
// 8240bea0
void UInterpTrackSlomo::UpdateTrack(FLOAT newPosition, UInterpTrackInst*, UBOOL)
{
    AWorldInfo* const info = GWorld->GetWorldInfo();
    if (info->NetMode == NM_Client)
        return;
    const FLOAT speed = EvalCurve(FloatTrack, newPosition);
    ReplicateTimeDilation(info);
    info->TimeDilation = SelectMax(speed, 0.1f);
}
// 8240bf40
void UInterpTrackSlomo::SetTrackToSensibleDefault()
{
    FloatTrack.Points.Empty();
    AddCurvePoint(FloatTrack, 0.f, 1.f);
}
// 8240bfa8
void UInterpTrackInstSlomo::SaveActorState(UInterpTrack*) { OldTimeDilation = GWorld->GetWorldInfo()->TimeDilation; }
// 8240bfc8
void UInterpTrackInstSlomo::RestoreActorState(UInterpTrack*) { GWorld->GetWorldInfo()->TimeDilation = OldTimeDilation; }
// 8240bfe8
void UInterpTrackInstSlomo::InitTrackInst(UInterpTrack*)
{
    const AWorldInfo* const info = GWorld->GetWorldInfo();
    if (info->NetMode != NM_Client)
        OldTimeDilation = info->TimeDilation;
}
// 8240c018
void UInterpTrackInstSlomo::TermTrackInst(UInterpTrack*)
{
    AWorldInfo* const info = GWorld->GetWorldInfo();
    if (info->NetMode == NM_Client)
        return;
    info->TimeDilation = OldTimeDilation;
    ReplicateTimeDilation(info);
}

// 8240de38
void UInterpTrackFloatParticleParam::PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) { UpdateTrack(newPosition, trackInst, 0); }
// 8240d9c8
void UInterpTrackFloatParticleParam::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL)
{
    if (const auto* const emitter = Cast<AEmitter>(GetTrackActor(trackInst)))
        emitter->ParticleSystemComponent->SetFloatParameter(ParamName, EvalCurve(FloatTrack, newPosition));
}
// 8240da78
void UInterpTrackInstFloatParticleParam::SaveActorState(UInterpTrack* track)
{
    const auto* const emitter = Cast<AEmitter>(GetTrackActor(this));
    if (emitter && !emitter->ParticleSystemComponent->GetFloatParameter(static_cast<UInterpTrackFloatParticleParam*>(track)->ParamName, ResetFloat))
        ResetFloat = 0.f;
}
// 8240db08
void UInterpTrackInstFloatParticleParam::RestoreActorState(UInterpTrack* track)
{
    if (const auto* const emitter = Cast<AEmitter>(GetTrackActor(this)))
        emitter->ParticleSystemComponent->SetFloatParameter(static_cast<UInterpTrackFloatParticleParam*>(track)->ParamName, ResetFloat);
}

static UMaterialInstanceConstant* GetTrackMaterial(const UInterpTrackInst* trackInst)
{
    const auto* const actor = Cast<AMaterialInstanceActor>(GetTrackActor(trackInst));
    return actor ? actor->MatInst : nullptr;
}
static FLinearColor MakeOpaque(const FVector& v)
{
    FLinearColor color;
    color.R = v.X;
    color.G = v.Y;
    color.B = v.Z;
    color.A = 1.f;
    return color;
}

void UInterpTrackFloatMaterialParam::PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) { UpdateTrack(newPosition, trackInst, 0); }
// 8240dbf0
void UInterpTrackFloatMaterialParam::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL)
{
    if (UMaterialInstanceConstant* const material = GetTrackMaterial(trackInst))
        material->SetScalarParameterValue(ParamName, EvalCurve(FloatTrack, newPosition));
}
// 8240dca0
void UInterpTrackInstFloatMaterialParam::SaveActorState(UInterpTrack* track)
{
    UMaterialInstanceConstant* const material = GetTrackMaterial(this);
    if (material && !material->GetScalarParameterValue(static_cast<UInterpTrackFloatMaterialParam*>(track)->ParamName, ResetFloat))
        ResetFloat = 0.f;
}
// 8240dd48
void UInterpTrackInstFloatMaterialParam::RestoreActorState(UInterpTrack* track)
{
    if (UMaterialInstanceConstant* const material = GetTrackMaterial(this))
        material->SetScalarParameterValue(static_cast<UInterpTrackFloatMaterialParam*>(track)->ParamName, ResetFloat);
}

void UInterpTrackVectorMaterialParam::PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst) { UpdateTrack(newPosition, trackInst, 0); }
// 8240de50
void UInterpTrackVectorMaterialParam::UpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst, UBOOL)
{
    if (UMaterialInstanceConstant* const material = GetTrackMaterial(trackInst))
        material->SetVectorParameterValue(ParamName, MakeOpaque(EvalCurve(VectorTrack, newPosition)));
}
// 8240df38
void UInterpTrackInstVectorMaterialParam::SaveActorState(UInterpTrack* track)
{
    UMaterialInstanceConstant* const material = GetTrackMaterial(this);
    if (!material)
        return;
    FLinearColor color;
    ResetVector = material->GetVectorParameterValue(static_cast<UInterpTrackVectorMaterialParam*>(track)->ParamName, color)
        ? MakeVector(color.R, color.G, color.B) : MakeVector(0.f, 0.f, 0.f);
}
// 8240e018
void UInterpTrackInstVectorMaterialParam::RestoreActorState(UInterpTrack* track)
{
    if (UMaterialInstanceConstant* const material = GetTrackMaterial(this))
        material->SetVectorParameterValue(static_cast<UInterpTrackVectorMaterialParam*>(track)->ParamName, MakeOpaque(ResetVector));
}
