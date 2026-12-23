// the track of a matinee that moves an actor.
#include "UnAnim.h"
#include "UnMatrix.h"
#include "UnInterpCurve.h"
#include "UnMisc.h"

// 82408678: the space the actor moves in, that of its base or of the bone it hangs on
static FMatrix GetMoveReferenceFrame(const AActor* actor)
{
    FMatrix frame = MatrixIdentity;
    if (actor->Base) {
        const USkeletalMeshComponent* const component = actor->BaseSkelComponent;
        const INT bone = component ? component->MatchRefBone(actor->BaseBoneName) : -1;
        frame = bone == -1 ? MakeRotationTranslationMatrix(actor->Base->Rotation, actor->Base->Location) : component->GetBoneMatrix(bone);
    }
    RemoveScaling(frame);
    return frame;
}

// 82409eb8: where the actor would be if the track stood at its origin, from where the actor is now
void UInterpTrackInstMove::CalcInitialTransform(UInterpTrackMove* track, UBOOL bAtStart)
{
    const auto* const group = static_cast<UInterpGroupInst*>(Outer);
    const auto* const action = static_cast<USeqAct_Interp*>(group->Outer);
    const AActor* const actor = group->GroupActor;
    if (!actor || actor->bDeleteMe)
        return;

    FMatrix actorMatrix = MakeRotationTranslationMatrix(actor->Rotation, actor->Location);
    if (actor->Base)
        actorMatrix = actorMatrix * MatrixInverse(GetMoveReferenceFrame(actor));

    FVector position;
    FRotator rotation;
    track->GetKeyTransformAtTime(bAtStart ? 0.f : action->Position, position, rotation);
    InitialTM = MatrixInverse(MakeRotationTranslationMatrix(rotation, position)) * actorMatrix;
    RemoveScaling(InitialTM);
    InitialQuat = MatrixQuat(InitialTM);
}

static FRotator EulerToRotator(const FVector& euler)
{
    constexpr FLOAT units = 65536.f / 360.f;
    return MakeRotator(static_cast<INT>(euler.Y * units), static_cast<INT>(euler.Z * units), static_cast<INT>(euler.X * units));
}
static FRotator QuatToRotator(const FQuat& q) { return MatrixRotator(MakeQuatMatrix(q, MakeVector(0.f, 0.f, 0.f))); }
static FVector MatrixToEuler(const FMatrix& m)
{
    const FRotator r = MatrixRotator(MakeQuatMatrix(MatrixQuat(m), MakeVector(0.f, 0.f, 0.f)));
    constexpr FLOAT degrees = 360.f / 65536.f;
    return MakeVector(r.Roll * degrees, r.Pitch * degrees, r.Yaw * degrees);
}
// 8238b5b8
static FQuat EulerToQuat(const FVector& euler)
{
    return MatrixQuat(MakeRotationTranslationMatrix(EulerToRotator(euler), MakeVector(0.f, 0.f, 0.f)));
}

// 8238b128: one angle as whole turns and what is left, between -0x8000 and 0x8000
static void SplitAngle(INT angle, INT& winding, INT& remainder)
{
    remainder = angle & 0xffff;
    winding = angle - remainder;
    if (remainder > 0x8000) {
        winding += 0x10000;
        remainder -= 0x10000;
    }
}
static void GetWindingAndRemainder(const FRotator& r, FRotator& winding, FRotator& remainder)
{
    SplitAngle(r.Pitch, winding.Pitch, remainder.Pitch);
    SplitAngle(r.Yaw, winding.Yaw, remainder.Yaw);
    SplitAngle(r.Roll, winding.Roll, remainder.Roll);
}

// 82408568: whole turns as degrees
static FVector TurnsToEuler(const FVector& turns)
{
    const auto round = [](FLOAT v) { return static_cast<INT>(std::floor(v + 0.5f)) * 360.f; };
    return MakeVector(round(turns.X), round(turns.Y), round(turns.Z));
}
// the whole turns of a rotation seen in an other space, as degrees
static FVector TransformWinding(const FMatrix& m, const FRotator& winding)
{
    constexpr FLOAT turns = 1.f / 65536.f;
    return TurnsToEuler(TransformNormal(m, MakeVector(winding.Roll * turns, winding.Pitch * turns, winding.Yaw * turns)));
}

static AActor* GetLiveGroupActor(const UInterpTrackInst* trackInst)
{
    AActor* const actor = static_cast<UInterpGroupInst*>(trackInst->Outer)->GroupActor;
    return actor && !actor->bDeleteMe ? actor : nullptr;
}

// 824083e0
INT UInterpTrackMove::GetNumKeyframes() { return PosTrack.Points.Num(); }
// 824083e8
void UInterpTrackMove::GetTimeRange(FLOAT& startTime, FLOAT& endTime) { GetCurveTimeRange(PosTrack, startTime, endTime); }
// 8240a5a8
FLOAT UInterpTrackMove::GetKeyframeTime(INT keyIndex) { return GetCurveKeyTime(PosTrack, keyIndex); }
// 8240a790
UBOOL UInterpTrackMove::GetClosestSnapPosition(FLOAT position, TArray<INT>& ignoreKeys, FLOAT& snapPosition)
{
    return GetClosestCurveKey(PosTrack, position, ignoreKeys, snapPosition);
}
// 824083d0
void UInterpTrackMove::SetTrackToSensibleDefault() { MoveFrame = IMF_RelativeToInitial; }

// 824094b0
void UInterpTrackMove::PostEditChange(UProperty* property)
{
    AutoSetTangents(PosTrack, LinCurveTension);
    AutoSetTangents(EulerTrack, AngCurveTension);
    UObject::PostEditChange(property);
}

// 82408430: a key where the actor is now
INT UInterpTrackMove::AddKeyframe(FLOAT time, UInterpTrackInst* trackInst)
{
    if (!GetLiveGroupActor(trackInst))
        return -1;
    const INT index = AddCurvePoint(PosTrack, time, {});
    PosTrack.Points(index).InterpMode = CIM_CurveAuto;
    EulerTrack.Points(AddCurvePoint(EulerTrack, time, {})).InterpMode = CIM_CurveAuto;
    // the first key of a relative track stays at its origin
    if (MoveFrame == IMF_World || index != 0)
        UpdateKeyframe(index, trackInst);
    AutoSetTangents(PosTrack, LinCurveTension);
    AutoSetTangents(EulerTrack, AngCurveTension);
    return index;
}

// 824087d0
void UInterpTrackMove::UpdateKeyframe(INT keyIndex, UInterpTrackInst* trackInst)
{
    if (keyIndex < 0 || keyIndex >= EulerTrack.Points.Num())
        return;
    const AActor* const actor = GetLiveGroupActor(trackInst);
    if (!actor || (MoveFrame == IMF_RelativeToInitial && keyIndex == 0))
        return;

    const FMatrix baseFrame = GetMoveReferenceFrame(actor);
    if (bDisableMovement)
        return;
    FRotator winding, remainder;
    GetWindingAndRemainder(actor->Rotation, winding, remainder);
    const FMatrix actorMatrix = MakeRotationTranslationMatrix(remainder, actor->Location);
    FVector& position = PosTrack.Points(keyIndex).OutVal;
    FVector& euler = EulerTrack.Points(keyIndex).OutVal;

    if (MoveFrame == IMF_World && !actor->Base) {
        constexpr FLOAT degrees = 360.f / 65536.f;
        position = actor->Location;
        euler = MakeVector(actor->Rotation.Roll * degrees, actor->Rotation.Pitch * degrees, actor->Rotation.Yaw * degrees);
    } else if (MoveFrame == IMF_World || MoveFrame == IMF_RelativeToInitial) {
        FMatrix frame = baseFrame;
        if (MoveFrame == IMF_RelativeToInitial) {
            frame = static_cast<UInterpTrackInstMove*>(trackInst)->InitialTM;
            if (actor->Base)
                frame = frame * baseFrame;
        }
        const FMatrix toFrame = MatrixInverse(frame);
        const FMatrix key = actorMatrix * toFrame;
        const FVector turns = TransformWinding(toFrame, winding);
        position = MatrixRow(key, 3);
        euler = MatrixToEuler(key) + turns;
    } else {
        appMsgf(0, TEXT("%s"), *Localize(TEXT("UnrealEd"), TEXT("Error_UnknownInterpolationType"), TEXT("UnrealEd")));
        position = {};
        euler = {};
    }
    AutoSetTangents(PosTrack, LinCurveTension);
    AutoSetTangents(EulerTrack, AngCurveTension);
}

// 824090a0
INT UInterpTrackMove::SetKeyframeTime(INT keyIndex, FLOAT newTime, UBOOL bUpdateOrder)
{
    if (keyIndex < 0 || keyIndex >= PosTrack.Points.Num())
        return keyIndex;
    if (bUpdateOrder) {
        const INT moved = MoveCurvePoint(PosTrack, keyIndex, newTime);
        MoveCurvePoint(EulerTrack, keyIndex, newTime);
        keyIndex = moved;
    } else {
        PosTrack.Points(keyIndex).InVal = newTime;
        EulerTrack.Points(keyIndex).InVal = newTime;
    }
    AutoSetTangents(PosTrack, LinCurveTension);
    AutoSetTangents(EulerTrack, AngCurveTension);
    return keyIndex;
}

// 82409158
void UInterpTrackMove::RemoveKeyframe(INT keyIndex)
{
    if (keyIndex < 0 || keyIndex >= PosTrack.Points.Num())
        return;
    if (MoveFrame == IMF_RelativeToInitial && keyIndex == 0) {
        appMsgf(0, *Localize(TEXT("UnrealEd"), TEXT("CannotRemoveFirstMoveKey"), TEXT("UnrealEd")));
        return;
    }
    PosTrack.Points.Remove(keyIndex);
    EulerTrack.Points.Remove(keyIndex);
    AutoSetTangents(PosTrack, LinCurveTension);
    AutoSetTangents(EulerTrack, AngCurveTension);
}

// 82409258
INT UInterpTrackMove::DuplicateKeyframe(INT keyIndex, FLOAT newTime)
{
    if (keyIndex < 0 || keyIndex >= PosTrack.Points.Num())
        return -1;
    const INT added = DuplicateCurveKey(PosTrack, keyIndex, newTime);
    DuplicateCurveKey(EulerTrack, keyIndex, newTime);
    AutoSetTangents(PosTrack, LinCurveTension);
    AutoSetTangents(EulerTrack, AngCurveTension);
    return added;
}

// 82409398
void UInterpTrackMove::PreviewUpdateTrack(FLOAT newPosition, UInterpTrackInst* trackInst)
{
    AActor* const actor = GetLiveGroupActor(trackInst);
    if (!actor)
        return;
    if (bDisableMovement)
        newPosition = 0.f;
    FVector position = actor->Location;
    FRotator rotation = actor->Rotation;
    GetLocationAtTime(trackInst, newPosition, position, rotation);
    actor->Location = position;
    actor->Rotation = rotation;
    actor->InvalidateLightingCache();
    actor->ConditionalUpdateComponents(0);
    static_cast<UInterpGroupInst*>(trackInst->Outer)->UpdateAttachedActors();
}

// 82409508: the key in the space of the track. quaternions go the short way between two keys, whatever their mode.
void UInterpTrackMove::GetKeyTransformAtTime(FLOAT time, FVector& pos, FRotator& rot)
{
    if (!bUseQuatInterpolation) {
        rot = EulerToRotator(EvalCurve(EulerTrack, time));
    } else {
        const auto& points = EulerTrack.Points;
        const INT count = points.Num();
        FQuat quat = MakeQuat(0.f, 0.f, 0.f, 1.f);
        if (count > 0) {
            if (count < 2 || time <= points(0).InVal) {
                quat = EulerToQuat(points(0).OutVal);
            } else if (time >= points(count - 1).InVal) {
                quat = EulerToQuat(points(count - 1).OutVal);
            } else {
                for (INT i = 1; i < count; i++) {
                    if (!(time < points(i).InVal))
                        continue;
                    const FLOAT alpha = (time - points(i - 1).InVal) / (points(i).InVal - points(i - 1).InVal);
                    const FLOAT clamped = alpha >= 0.f ? (alpha < 1.f ? alpha : 1.f) : 0.f;
                    quat = SlerpQuat(EulerToQuat(points(i - 1).OutVal), EulerToQuat(points(i).OutVal), clamped);
                    break;
                }
            }
        }
        rot = QuatToRotator(quat);
    }
    pos = EvalCurve(PosTrack, time);
}

// 82409c58: the space of the keys. the original returns the identity for an unknown frame.
FMatrix UInterpTrackMove::GetMoveRefFrame(UInterpTrackInstMove* trackInst)
{
    const AActor* const actor = GetLiveGroupActor(trackInst);
    const FMatrix baseFrame = actor ? GetMoveReferenceFrame(actor) : MatrixIdentity;
    if (MoveFrame == IMF_World)
        return baseFrame;
    if (MoveFrame == IMF_RelativeToInitial)
        return trackInst->InitialTM * baseFrame;
    return MatrixIdentity;
}

// 824097d0: where the track puts its actor in the world
void UInterpTrackMove::GetLocationAtTime(UInterpTrackInst* trackInst, FLOAT time, FVector& pos, FRotator& rot)
{
    if (EulerTrack.Points.Num() == 0)
        return;
    FVector keyPosition;
    FRotator keyRotation, winding, remainder;
    GetKeyTransformAtTime(time, keyPosition, keyRotation);
    GetWindingAndRemainder(keyRotation, winding, remainder);
    const FMatrix frame = GetMoveRefFrame(static_cast<UInterpTrackInstMove*>(trackInst));
    const FMatrix result = MakeRotationTranslationMatrix(remainder, keyPosition) * frame;
    pos = MatrixRow(result, 3);
    rot = MatrixRotator(result) + EulerToRotator(TransformWinding(frame, winding));

    if (RotMode != IMR_LookAtGroup || LookAtGroupName == NAME_None)
        return;
    const auto* const group = static_cast<UInterpGroupInst*>(trackInst->Outer);
    const AActor* const actor = GetLiveGroupActor(trackInst);
    const UInterpGroupInst* const lookAtGroup = static_cast<USeqAct_Interp*>(group->Outer)->FindFirstGroupInstByName(LookAtGroupName);
    if (!actor || !lookAtGroup || !lookAtGroup->GroupActor || lookAtGroup->GroupActor->bDeleteMe)
        return;
    AActor* target = lookAtGroup->GroupActor;
    if (const auto* const player = Cast<APlayerController>(target); player && player->Pawn)
        target = player->Pawn;
    rot = VectorRotation(SafeNormal(target->Location - actor->Location));
}

// 8240a230
void UInterpTrackInstMove::InitTrackInst(UInterpTrack* track) { CalcInitialTransform(static_cast<UInterpTrackMove*>(track), 0); }
