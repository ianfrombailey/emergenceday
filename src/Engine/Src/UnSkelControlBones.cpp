// the bone controllers: single bone, look at, spline, two bone limb, foot placement and wheel.
#include <cmath>

#include "UnClass.h"
#include "UnInterpCurve.h"
#include "UnParticle.h"
#include "UnSkelControl.h"
#include "UnStaticMeshRender.h"
#include "UnWorld.h"

static constexpr FLOAT DegreesToRadians = 0.017453292f;

FVector AxisVector(BYTE axis, UBOOL bInvert)
{
    const FVector v = axis == AXIS_X ? MakeVector(1.f, 0.f, 0.f) : axis == AXIS_Y ? MakeVector(0.f, 1.f, 0.f) : MakeVector(0.f, 0.f, 1.f);
    return bInvert ? v * -1.f : v;
}

FMatrix MatrixFromAxes(BYTE axis1, const FVector& v1, BYTE axis2, const FVector& v2)
{
    const auto row = [](BYTE axis) { return axis == AXIS_X ? 0 : axis == AXIS_Y ? 1 : 2; };
    const INT row1 = row(axis1);
    // the second axis cannot be the first again
    INT row2 = row(axis2);
    if (row2 == row1)
        row2 = row1 == 2 ? 1 : 2;
    const INT row3 = 3 - row1 - row2;
    FMatrix m = MatrixIdentity;
    MatrixRow(m, row1) = v1;
    MatrixRow(m, row2) = v2;
    MatrixRow(m, row3) = (row1 + 1) % 3 == row2 ? Cross(v1, v2) : Cross(v2, v1);
    return m;
}

void FindAxesAcross(const FVector& v, FVector& axis1, FVector& axis2)
{
    const bool bMostlyZ = std::fabs(v.Z) > std::fabs(v.X) && std::fabs(v.Z) > std::fabs(v.Y);
    axis1 = bMostlyZ ? MakeVector(1.f, 0.f, 0.f) : MakeVector(0.f, 0.f, 1.f);
    axis1 = SafeNormal(axis1 - v * Dot(axis1, v));
    axis2 = Cross(axis1, v);
}

void AxisAndAngleBetween(const FVector& from, const FVector& to, FVector& axis, FLOAT& angle)
{
    axis = Cross(from, to);
    const FLOAT length = std::sqrt(Dot(axis, axis));
    angle = static_cast<FLOAT>(std::asin(static_cast<DOUBLE>(length < 1.f ? length : 1.f))); // rounding can pass 1
    NormalizeInPlace(axis);
    if (Dot(from, to) < 0.f)
        angle = 3.1415927f - angle;
}

FQuat QuatFromAxisAngle(const FVector& axis, FLOAT angle)
{
    const FLOAT sine = static_cast<FLOAT>(std::sin(static_cast<DOUBLE>(angle * 0.5f)));
    return MakeQuat(axis.X * sine, axis.Y * sine, axis.Z * sine, static_cast<FLOAT>(std::cos(static_cast<DOUBLE>(angle * 0.5f))));
}

// 82196390
FMatrix USkelControlBase::GetWidgetTM(INT widgetIndex, USkeletalMeshComponent* component, INT boneIndex) { return MatrixIdentity; }

// 823f8520
void USkelControlSingleBone::CalculateNewBoneTransforms(INT boneIndex, USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices)
{
    FMatrix bone = component->SpaceBases(boneIndex);
    if (bApplyRotation) {
        const FMatrix toFrame = component->CalcComponentToFrameMatrix(boneIndex, BoneRotationSpace, RotationSpaceBoneName);
        const FMatrix rotation = MakeRotationMatrix(BoneRotation) * MatrixInverse(toFrame);
        FMatrix turned = bAddRotation ? bone * (toFrame * rotation) : rotation;
        MatrixRow(turned, 3) = MatrixRow(bone, 3);
        bone = turned;
    }
    if (bApplyTranslation) {
        const FMatrix toFrame = component->CalcComponentToFrameMatrix(boneIndex, BoneTranslationSpace, TranslationSpaceBoneName);
        if (bAddTranslation)
            MatrixRow(bone, 3) = MatrixRow(bone, 3) + InverseTransformDirection(toFrame, BoneTranslation);
        else
            MatrixRow(bone, 3) = InverseTransformPoint(toFrame, BoneTranslation);
    }
    newMatrices.AddItem(bone);
}

// a handle at a point of the component, with the axes of the space its value is in
static FMatrix WidgetMatrix(const USkeletalMeshComponent* component, const FMatrix& toFrame, const FVector& position)
{
    FMatrix m = MatrixInverse(toFrame) * component->LocalToWorld;
    MatrixRow(m, 3) = TransformPoint(component->LocalToWorld, position);
    return m;
}

// 823f8ad0
FMatrix USkelControlSingleBone::GetWidgetTM(INT widgetIndex, USkeletalMeshComponent* component, INT boneIndex)
{
    return WidgetMatrix(component, component->CalcComponentToFrameMatrix(boneIndex, BoneTranslationSpace, TranslationSpaceBoneName),
                        BoneOrigin(component->SpaceBases(boneIndex)));
}

// 823f8cd8
void USkelControlSingleBone::HandleWidgetDrag(INT widgetIndex, const FVector& drag) { BoneTranslation = BoneTranslation + drag; }

// 823f8d10
FLOAT USkelControlLookAt::GetControlAlpha() { return LookAtAlpha * ControlStrength; }

// 823f8d20
void USkelControlLookAt::TickSkelControl(FLOAT deltaSeconds, USkeletalMeshComponent* component)
{
    Super::TickSkelControl(deltaSeconds, component);
    const FLOAT delta = LookAtAlphaTarget - LookAtAlpha;
    if (!(LookAtAlphaBlendTimeToGo > 0.0001) && !(std::fabs(delta) > 0.0001))
        return;
    if (LookAtAlphaBlendTimeToGo <= deltaSeconds || std::fabs(delta) <= 0.0001) {
        LookAtAlpha = LookAtAlphaTarget;
        LookAtAlphaBlendTimeToGo = 0.f;
    } else {
        LookAtAlpha += delta / LookAtAlphaBlendTimeToGo * deltaSeconds;
        LookAtAlphaBlendTimeToGo -= deltaSeconds;
    }
}

// 823f84f0
void USkelControlLookAt::GetAffectedBones(INT boneIndex, USkeletalMeshComponent* component, TArray<INT>& bones) { bones.AddItem(boneIndex); }

// 823f8dc0
void USkelControlLookAt::CalculateNewBoneTransforms(INT boneIndex, USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices)
{
    FMatrix bone = component->SpaceBases(boneIndex);
    const FVector lookDir = SafeNormal(TransformNormal(bone, AxisVector(LookAtAxis, bInvertLookAtAxis)));
    const FMatrix toFrame = component->CalcComponentToFrameMatrix(boneIndex, TargetLocationSpace, TargetSpaceBoneName);
    FVector desiredDir = SafeNormal(InverseTransformPoint(toFrame, TargetLocation) - BoneOrigin(bone));
    FVector axis;
    FLOAT angle, deadZone = 0.f;

    // the bone does not follow a target inside the dead zone, and stays behind it by that angle outside
    if (DeadZoneAngle > 0.f) {
        AxisAndAngleBetween(lookDir, desiredDir, axis, angle);
        deadZone = DeadZoneAngle * DegreesToRadians;
        const FLOAT turn = angle - deadZone < 0.f ? 0.f : angle - deadZone;
        desiredDir = RotateVector(QuatFromAxisAngle(axis, turn), lookDir);
    }
    if (bEnableLimit) {
        if (bLimitBasedOnRefPose) {
            const FMeshBone& refBone = RefSkeleton(component->SkeletalMesh)(boneIndex);
            const FMatrix refMatrix = MakeQuatMatrix(refBone.BonePos.Orientation, refBone.BonePos.Position) * component->SpaceBases(refBone.ParentIndex);
            LimitLookDir = SafeNormal(TransformNormal(refMatrix, AxisVector(LookAtAxis, bInvertLookAtAxis)));
        } else {
            LimitLookDir = lookDir;
        }
        AxisAndAngleBetween(LimitLookDir, desiredDir, axis, angle);
        const FLOAT maxAngle = MaxAngle * DegreesToRadians;
        if (angle > maxAngle) {
            if (bDisableBeyondLimit && LookAtAlphaTarget != 0.f) {
                LookAtAlphaTarget = 0.f;
                LookAtAlphaBlendTimeToGo = LookAtAlpha * BlendOutTime;
            }
            desiredDir = RotateVector(QuatFromAxisAngle(axis, maxAngle), LimitLookDir);
        } else if (bDisableBeyondLimit && angle < maxAngle - deadZone && LookAtAlphaTarget != 1.f) {
            LookAtAlphaTarget = 1.f;
            LookAtAlphaBlendTimeToGo = (1.f - LookAtAlpha) * BlendInTime;
        }
    }

    if (!bDefineUpAxis) {
        bone = TurnInPlace(bone, MakeQuatMatrix(FindQuatBetween(lookDir, desiredDir), FVector{}));
    } else {
        const FVector direction = bInvertLookAtAxis ? desiredDir * -1.f : desiredDir;
        FVector right = Cross(direction, InverseTransformDirection(component->LocalToWorld, MakeVector(0.f, 0.f, 1.f)));
        if (IsNearlyZero(right))
            right = MakeVector(0.f, 1.f, 0.f);
        else
            NormalizeInPlace(right);
        const FVector up = bInvertUpAxis ? Cross(right, direction) * -1.f : Cross(right, direction);
        if (CanBuildLimbFrame(direction, up)) {
            const FVector origin = BoneOrigin(bone);
            bone = MatrixFromAxes(LookAtAxis, direction, UpAxis, up);
            MatrixRow(bone, 3) = origin;
        }
    }
    newMatrices.AddItem(bone);
}

// 823f9828
FMatrix USkelControlLookAt::GetWidgetTM(INT widgetIndex, USkeletalMeshComponent* component, INT boneIndex)
{
    const FMatrix toFrame = component->CalcComponentToFrameMatrix(boneIndex, TargetLocationSpace, TargetSpaceBoneName);
    return WidgetMatrix(component, toFrame, InverseTransformPoint(toFrame, TargetLocation));
}

// 823f9a90
void USkelControlLookAt::HandleWidgetDrag(INT widgetIndex, const FVector& drag) { TargetLocation = TargetLocation + drag; }

static void DrawTarget(FPrimitiveDrawInterface* pdi, const USkeletalMeshComponent* component, const FMatrix& toFrame, const FVector& location, const FColor& color)
{
    FMatrix m = MatrixIdentity;
    MatrixRow(m, 3) = TransformPoint(component->LocalToWorld, InverseTransformPoint(toFrame, location));
    DrawWireDiamond(pdi, m, 3.f, color);
}

// 823f9ac8
void USkelControlLookAt::DrawSkelControl3D(const FSceneView* view, FPrimitiveDrawInterface* pdi, USkeletalMeshComponent* component, INT boneIndex)
{
    DrawTarget(pdi, component, component->CalcComponentToFrameMatrix(boneIndex, TargetLocationSpace, TargetSpaceBoneName), TargetLocation, FColor{255, 255, 128, 255});
    if (!bEnableLimit || !bShowLimit || !component->SkeletalMesh)
        return;
    FMatrix cone = MatrixIdentity;
    FVector axis1, axis2;
    FindAxesAcross(LimitLookDir, axis1, axis2);
    constexpr FLOAT coneLength = 30.f;
    MatrixRow(cone, 0) = LimitLookDir * coneLength;
    MatrixRow(cone, 1) = axis1 * coneLength;
    MatrixRow(cone, 2) = axis2 * coneLength;
    MatrixRow(cone, 3) = BoneOrigin(component->SpaceBases(boneIndex));
    const FLOAT angle = MaxAngle * DegreesToRadians;
    UObject* package = nullptr;
    FString name(TEXT("EditorMaterials.PhAT_JointLimitMaterial"));
    UObject::ResolveName(package, name, 1, 1);
    const UMaterialInstance* const material = static_cast<UMaterialInstance*>(
        UObject::StaticFindObjectFast(UMaterialInstance::StaticClass(), package, FName(*name, 0, FNAME_Add, 1), 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading));
    DrawCone(pdi, cone * component->LocalToWorld, angle, angle, FColor{64, 255, 64, 255}, material->GetInstance(0), SDPG_World);
}

// 821a1738: a chain that would go above the root is no chain
void USkelControlSpline::GetAffectedBones(INT boneIndex, USkeletalMeshComponent* component, TArray<INT>& bones)
{
    if (SplineLength < 2)
        return;
    bones.AddZeroed(SplineLength);
    for (INT i = SplineLength - 1;; i--) {
        bones(i) = boneIndex;
        if (i == 0)
            return;
        if (boneIndex == 0) {
            bones.Empty();
            return;
        }
        boneIndex = RefSkeleton(component->SkeletalMesh)(boneIndex).ParentIndex;
    }
}

static FVector InterpVector(const FVector& p0, const FVector& t0, const FVector& p1, const FVector& t1, FLOAT alpha)
{
    return MakeVector(CubicInterp(p0.X, t0.X, p1.X, t1.X, alpha), CubicInterp(p0.Y, t0.Y, p1.Y, t1.Y, alpha), CubicInterp(p0.Z, t0.Z, p1.Z, t1.Z, alpha));
}

// 823fc7f0
static FVector InterpTangent(const FVector& p0, const FVector& t0, const FVector& p1, const FVector& t1, FLOAT alpha)
{
    const FVector a = p0 * 6.f + t0 * 3.f + t1 * 3.f - p1 * 6.f;
    const FVector b = p0 * -6.f - t0 * 4.f - t1 * 2.f + p1 * 6.f;
    return a * (alpha * alpha) + b * alpha + t0;
}

// 823fa078: puts the bones of a chain on a curve from the bone above it to its end
void USkelControlSpline::CalculateNewBoneTransforms(INT boneIndex, USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices)
{
    if (SplineLength < 2)
        return;
    const TArray<FMeshBone>& skeleton = RefSkeleton(component->SkeletalMesh);
    INT startBone = boneIndex;
    for (INT i = 0; i < SplineLength; i++)
        startBone = skeleton(startBone).ParentIndex;
    const FMatrix &start = component->SpaceBases(startBone), &end = component->SpaceBases(boneIndex);
    const FVector axis = AxisVector(SplineBoneAxis, bInvertSplineBoneAxis);
    const FVector startPos = BoneOrigin(start), endPos = BoneOrigin(end);
    const FVector startTangent = TransformNormal(start, axis) * StartSplineTension;
    const FVector endTangent = TransformNormal(end, axis) * EndSplineTension;

    const INT first = newMatrices.AddZeroed(SplineLength);
    newMatrices(first + SplineLength - 1) = end;
    INT bone = skeleton(boneIndex).ParentIndex;
    for (INT i = 1; i < SplineLength; i++) {
        const FLOAT alpha = 1.f - static_cast<FLOAT>(i) / static_cast<FLOAT>(SplineLength);
        FMatrix& m = newMatrices(SplineLength - i - 1);
        if (BoneRotMode == SCR_AlongSpline) {
            m = component->SpaceBases(bone);
            FVector tangent = InterpTangent(startPos, startTangent, endPos, endTangent, alpha);
            if (NormalizeInPlace(tangent))
                m = TurnInPlace(m, MakeQuatMatrix(FindQuatBetween(SafeNormal(TransformNormal(m, axis)), tangent), FVector{}));
        } else {
            m = MakeQuatMatrix(SlerpQuat(MatrixQuat(start), MatrixQuat(end), alpha), FVector{});
        }
        MatrixRow(m, 3) = InterpVector(startPos, startTangent, endPos, endTangent, alpha);
        bone = skeleton(bone).ParentIndex;
    }
}

// the part 823fa7e0 and the game's leg controller have in common
FLimbSolution SolveLimb(const FVector& root, const FVector& target, const FVector& toJointTarget, FLOAT upperLength, FLOAT lowerLength)
{
    FLimbSolution limb;
    FVector direction = target - root;
    FLOAT distance = std::sqrt(Dot(direction, direction));
    if (distance >= 0.0001) {
        direction = direction * (1.f / distance);
    } else {
        direction = MakeVector(1.f, 0.f, 0.f);
        distance = 0.0001f;
    }

    // the way the joint bends
    FVector bend = MakeVector(0.f, 1.f, 0.f);
    limb.JointAxis = MakeVector(0.f, 0.f, 1.f);
    if (std::sqrt(Dot(toJointTarget, toJointTarget)) >= 0.0001) {
        limb.JointAxis = Cross(direction, toJointTarget);
        if (std::sqrt(Dot(limb.JointAxis, limb.JointAxis)) >= 0.0001) {
            NormalizeInPlace(limb.JointAxis);
            bend = toJointTarget - direction * Dot(toJointTarget, direction);
            NormalizeInPlace(bend);
        } else {
            FindAxesAcross(direction, limb.JointAxis, bend);
        }
    }

    const FLOAT maxLength = upperLength + lowerLength;
    if (distance > maxLength) {
        limb.End = root + direction * maxLength;
        limb.Joint = root + direction * upperLength;
        return limb;
    }
    const FLOAT upperSquared = upperLength * upperLength;
    const FLOAT cosine = (distance * distance + upperSquared - lowerLength * lowerLength) / (upperLength * distance * 2.f);
    if (cosine > 1.f || cosine < -1.f) {
        // one bone is too long for the distance: they lie on each other
        if (upperLength <= lowerLength) {
            limb.Joint = root - direction * upperLength;
            limb.End = limb.Joint + direction * lowerLength;
        } else {
            limb.Joint = root + direction * upperLength;
            limb.End = limb.Joint - direction * lowerLength;
        }
        return limb;
    }
    const FLOAT angle = static_cast<FLOAT>(std::acos(static_cast<DOUBLE>(cosine)));
    const FLOAT height = static_cast<FLOAT>(std::sin(static_cast<DOUBLE>(angle))) * upperLength;
    FLOAT along = std::sqrt(upperSquared - height * height);
    if (cosine < 0.f)
        along = -along;
    limb.Joint = root + direction * along + bend * height;
    limb.End = target;
    return limb;
}

// 823fa750
void USkelControlLimb::GetAffectedBones(INT boneIndex, USkeletalMeshComponent* component, TArray<INT>& bones)
{
    const TArray<FMeshBone>& skeleton = RefSkeleton(component->SkeletalMesh);
    const INT joint = skeleton(boneIndex).ParentIndex;
    if (boneIndex == 0 || joint == 0)
        return;
    bones.AddItem(skeleton(joint).ParentIndex);
    bones.AddItem(joint);
    bones.AddItem(boneIndex);
}

// 823fa7e0
void USkelControlLimb::CalculateNewBoneTransforms(INT boneIndex, USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices)
{
    const TArray<FMeshBone>& skeleton = RefSkeleton(component->SkeletalMesh);
    const INT jointBone = skeleton(boneIndex).ParentIndex;
    const INT rootBone = skeleton(jointBone).ParentIndex;
    const FVector root = BoneOrigin(component->SpaceBases(rootBone));
    const FVector target = InverseTransformPoint(component->CalcComponentToFrameMatrix(boneIndex, EffectorLocationSpace, EffectorSpaceBoneName), EffectorLocation);
    const FVector jointTarget =
        InverseTransformPoint(component->CalcComponentToFrameMatrix(boneIndex, JointTargetLocationSpace, JointTargetSpaceBoneName), JointTargetLocation);
    const FVector &upper = skeleton(jointBone).BonePos.Position, &lower = skeleton(boneIndex).BonePos.Position;
    const FLimbSolution limb = SolveLimb(root, target, jointTarget - root, std::sqrt(Dot(upper, upper)), std::sqrt(Dot(lower, lower)));

    const FVector jointAxis = bInvertJointAxis ? limb.JointAxis * -1.f : limb.JointAxis;
    const auto buildFrame = [&](const FVector& from, const FVector& to, INT bone) {
        const FVector direction = SafeNormal(to - from) * (bInvertBoneAxis ? -1.f : 1.f);
        if (!CanBuildLimbFrame(direction, jointAxis))
            return component->SpaceBases(bone);
        FMatrix m = MatrixFromAxes(BoneAxis, direction, JointAxis, jointAxis);
        MatrixRow(m, 3) = from;
        return m;
    };
    newMatrices.AddItem(buildFrame(root, limb.Joint, rootBone));
    newMatrices.AddItem(buildFrame(limb.Joint, limb.End, jointBone));
    FMatrix end = component->SpaceBases(boneIndex);
    if (bMaintainEffectorRelRot)
        end = end * MatrixInverse(component->SpaceBases(jointBone)) * newMatrices(1);
    MatrixRow(end, 3) = limb.End;
    newMatrices.AddItem(end);
}

// 823fb460
FMatrix USkelControlLimb::GetWidgetTM(INT widgetIndex, USkeletalMeshComponent* component, INT boneIndex)
{
    const FMatrix toFrame = widgetIndex == 0 ? component->CalcComponentToFrameMatrix(boneIndex, EffectorLocationSpace, EffectorSpaceBoneName)
                                             : component->CalcComponentToFrameMatrix(boneIndex, JointTargetLocationSpace, JointTargetSpaceBoneName);
    return WidgetMatrix(component, toFrame, InverseTransformPoint(toFrame, widgetIndex == 0 ? EffectorLocation : JointTargetLocation));
}

// 823fb7e0
void USkelControlLimb::HandleWidgetDrag(INT widgetIndex, const FVector& drag)
{
    FVector& location = widgetIndex == 0 ? EffectorLocation : JointTargetLocation;
    location = location + drag;
}

// 823fb828
void USkelControlLimb::DrawSkelControl3D(const FSceneView* view, FPrimitiveDrawInterface* pdi, USkeletalMeshComponent* component, INT boneIndex)
{
    DrawTarget(pdi, component, component->CalcComponentToFrameMatrix(boneIndex, EffectorLocationSpace, EffectorSpaceBoneName), EffectorLocation, FColor{255, 128, 128, 255});
    DrawTarget(pdi, component, component->CalcComponentToFrameMatrix(boneIndex, JointTargetLocationSpace, JointTargetSpaceBoneName), JointTargetLocation,
               FColor{128, 128, 255, 255});
}

// 823fbb80: looks for the ground along the leg, and puts the foot on it
void USkelControlFootPlacement::CalculateNewBoneTransforms(INT boneIndex, USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices)
{
    const TArray<FMeshBone>& skeleton = RefSkeleton(component->SkeletalMesh);
    const FMatrix& toWorld = component->LocalToWorld;
    const FVector hip = TransformPoint(toWorld, BoneOrigin(component->SpaceBases(skeleton(skeleton(boneIndex).ParentIndex).ParentIndex)));
    const FVector foot = TransformPoint(toWorld, BoneOrigin(component->SpaceBases(boneIndex)));
    const FVector legDir = SafeNormal(foot - hip);
    const FVector checkEnd = foot + legDir * (MaxDownAdjustment + FootOffset + 100.f);
    FVector hitLocation, hitNormal;
    UBOOL bHit = component->LegLineCheck(hip, checkEnd, hitLocation, hitNormal);
    const FLOAT groundDistance = bHit ? Dot(hitLocation - foot, legDir) : 0.f;
    if (bHit && FootOffset + MaxDownAdjustment < groundDistance)
        bHit = 0;
    FLOAT adjustment = MaxDownAdjustment;
    if (bHit) {
        const FLOAT wanted = groundDistance - FootOffset;
        adjustment = wanted < -MaxUpAdjustment ? -MaxUpAdjustment : wanted < MaxDownAdjustment ? wanted : MaxDownAdjustment;
    }
    if (bOnlyEnableForUpAdjustment && (!bHit || adjustment >= 0.f))
        return;
    EffectorLocation = foot + legDir * adjustment;
    EffectorLocationSpace = BCS_WorldSpace;
    Super::CalculateNewBoneTransforms(boneIndex, component, newMatrices);

    if (!bOrientFootToGround || !bHit)
        return;
    // only a foot that reached its place turns to the ground
    FMatrix& footMatrix = newMatrices(2);
    const FVector miss = TransformPoint(toWorld, BoneOrigin(footMatrix)) - EffectorLocation;
    if (!(std::sqrt(Dot(miss, miss)) < 1.f))
        return;
    const FVector footUp = SafeNormal(TransformNormal(MakeRotationMatrix(FootRotOffset) * footMatrix, AxisVector(FootUpAxis, bInvertFootUpAxis)));
    const FQuat turn = FindQuatBetween(footUp, InverseTransformDirection(toWorld, hitNormal));
    const FLOAT maxAngle = MaxFootOrientAdjust * DegreesToRadians;
    const FLOAT angle = static_cast<FLOAT>(std::acos(static_cast<DOUBLE>(turn.W))) * 2.f;
    const FLOAT sine = std::sqrt(1.f - turn.W * turn.W);
    const FVector axis = sine >= 0.0001 ? MakeVector(turn.X, turn.Y, turn.Z) * (1.f / sine) : MakeVector(1.f, 0.f, 0.f);
    const FLOAT limited = angle < -maxAngle ? -maxAngle : angle < maxAngle ? angle : maxAngle;
    footMatrix = TurnInPlace(footMatrix, MakeQuatMatrix(QuatFromAxisAngle(axis, limited), FVector{}));
}

// 823fc510
void USkelControlWheel::CalculateNewBoneTransforms(INT boneIndex, USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices)
{
    FLOAT scale = component->Scale3D.X * component->Scale;
    if (const AActor* const owner = component->Owner)
        scale *= owner->DrawScale * owner->DrawScale3D.X;
    const FLOAT displacement = WheelDisplacement / scale;
    BoneTranslation = MakeVector(0.f, 0.f, 1.f) * (displacement - WheelMaxRenderDisplacement < 0.f ? displacement : WheelMaxRenderDisplacement);
    const FQuat roll = QuatFromAxisAngle(AxisVector(WheelRollAxis, bInvertWheelRoll), WheelRoll * DegreesToRadians);
    const FQuat steer = QuatFromAxisAngle(AxisVector(WheelSteeringAxis, bInvertWheelSteering), WheelSteering * DegreesToRadians);
    BoneRotation = MatrixRotator(MakeQuatMatrix(steer * roll, FVector{}));
    Super::CalculateNewBoneTransforms(boneIndex, component, newMatrices);
}
