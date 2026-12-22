// the nodes that bend the upper body to where the pawn aims: offsets per bone and direction, or four animations.
#include "Decomp.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnScript.h"

// 8245cf80: the message box of the pc is gone, the answer is always 1
INT appMsgf(INT type, const TCHAR* format, ...) { return 1; }

static FLOAT WrapAim(FLOAT aim)
{
    while (aim > 2.f)
        aim -= 4.f;
    while (aim < -2.f)
        aim += 4.f;
    return aim;
}

// NaN gives 1
static FLOAT ClampAim(FLOAT aim) { return aim < -1.f ? -1.f : aim < 1.f ? aim : 1.f; }

static FLOAT ScaleAim(FLOAT aim, const FVector2D& range)
{
    if (range.X != 0.f && aim < 0.f)
        aim = aim / std::fabs(range.X);
    if (range.Y != 0.f && aim > 0.f)
        aim = aim / range.Y;
    return ClampAim(aim);
}

FVector2D NormalizeAim(FVector2D aim, const FVector2D& angleOffset, const FVector2D& horizontalRange, const FVector2D& verticalRange)
{
    if (angleOffset.X != 0.f)
        aim.X = WrapAim(aim.X - angleOffset.X);
    if (angleOffset.Y != 0.f)
        aim.Y = WrapAim(aim.Y - angleOffset.Y);
    return {ScaleAim(aim.X, horizontalRange), ScaleAim(aim.Y, verticalRange)};
}

// 823e1970: between the four corners of a square
static FQuat BiLerpQuat(const FQuat& p00, const FQuat& p10, const FQuat& p01, const FQuat& p11, FLOAT x, FLOAT y)
{
    FQuat q = SlerpQuat(SlerpQuat(p00, p10, x), SlerpQuat(p01, p11, x), y);
    NormalizeQuat(q);
    return q;
}

// 823e18a8
static FVector BiLerpVector(const FVector& p00, const FVector& p10, const FVector& p01, const FVector& p11, FLOAT x, FLOAT y)
{
    const FVector low = p00 + (p10 - p00) * x, high = p01 + (p11 - p01) * x;
    return (high - low) * y + low;
}

// 82194898
static UBOOL IsZero(const FRotator& r) { return !(r.Pitch & 0xffff) && !(r.Yaw & 0xffff) && !(r.Roll & 0xffff); }

static UBOOL IsNearlyZero(const FVector& v)
{
    return std::fabs(v.X) < KINDA_SMALL_NUMBER && std::fabs(v.Y) < KINDA_SMALL_NUMBER && std::fabs(v.Z) < KINDA_SMALL_NUMBER;
}

// 82194da8
static void RemoveScaling(FMatrix& m)
{
    for (INT i = 0; i < 3; i++) {
        FVector& row = MatrixRow(m, i);
        const FLOAT squareSum = Dot(row, row);
        if (squareSum > 1e-8f)
            row = row * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(squareSum)));
    }
}

static FAimTransform& AimTransform(FAimComponent& component, INT aimDir)
{
    switch (aimDir) {
    case ANIMAIM_LEFTUP: return component.LU;
    case ANIMAIM_CENTERUP: return component.CU;
    case ANIMAIM_RIGHTUP: return component.RU;
    case ANIMAIM_LEFTCENTER: return component.LC;
    case ANIMAIM_RIGHTCENTER: return component.RC;
    case ANIMAIM_LEFTDOWN: return component.LD;
    case ANIMAIM_CENTERDOWN: return component.CD;
    case ANIMAIM_RIGHTDOWN: return component.RD;
    default: return component.CC;
    }
}

FAimOffsetProfile* UAnimNodeAimOffset::GetCurrentProfile()
{
    return CurrentProfileIndex < Profiles.Num() ? &Profiles(CurrentProfileIndex) : nullptr;
}

FAimTransform* UAnimNodeAimOffset::GetAimTransform(INT componentIndex, INT aimDir)
{
    FAimOffsetProfile* profile = GetCurrentProfile();
    if (!profile || componentIndex < 0 || componentIndex >= profile->AimComponents.Num() || aimDir < 0 || aimDir > 8)
        return nullptr;
    return &AimTransform(profile->AimComponents(componentIndex), aimDir);
}

// 823ddfb8, 823de098, 823de178
FRotator* UAnimNodeAimOffset::GetBoneAimRotation(INT componentIndex, INT aimDir)
{
    FAimTransform* transform = GetAimTransform(componentIndex, aimDir);
    return transform ? &transform->Rotation : nullptr;
}
FQuat* UAnimNodeAimOffset::GetBoneAimQuaternion(INT componentIndex, INT aimDir)
{
    FAimTransform* transform = GetAimTransform(componentIndex, aimDir);
    return transform ? &transform->Quaternion : nullptr;
}
FVector* UAnimNodeAimOffset::GetBoneAimTranslation(INT componentIndex, INT aimDir)
{
    FAimTransform* transform = GetAimTransform(componentIndex, aimDir);
    return transform ? &transform->Translation : nullptr;
}

// 823dcd40: moves an old rotator to the quaternion
void UAnimNodeAimOffset::ConvertAimRotation(INT componentIndex, INT aimDir)
{
    const FRotator* old = GetBoneAimRotation(componentIndex, aimDir);
    const FQuat rotation = MatrixQuat(MakeRotationMatrix(old ? *old : MakeRotator(0, 0, 0)));
    if (FQuat* quaternion = GetBoneAimQuaternion(componentIndex, aimDir))
        *quaternion = rotation;
    if (FRotator* rotator = GetBoneAimRotation(componentIndex, aimDir))
        *rotator = MakeRotator(0, 0, 0);
}

static void MoveName(FName& to, FName& from)
{
    to = from;
    from = NAME_None;
}

// 823dc948
void UAnimNodeAimOffset::PostLoad()
{
    UObject::PostLoad();
    if (GetLinkerVersion() < 0x136) {
        // the node had one set of offsets before there were profiles
        Profiles.AddZeroed();
        FAimOffsetProfile& profile = Profiles(0);
        profile.ProfileName = FName(TEXT("Default"), 0, FNAME_Add, 1);
        profile.HorizontalRange = HorizontalRange;
        HorizontalRange = {0.f, 0.f};
        profile.VerticalRange = VerticalRange;
        VerticalRange = {0.f, 0.f};
        profile.AimComponents = AimComponents;
        AimComponents.Empty();
        MoveName(profile.AnimName_LU, AnimName_LU);
        MoveName(profile.AnimName_LC, AnimName_LC);
        MoveName(profile.AnimName_LD, AnimName_LD);
        MoveName(profile.AnimName_CU, AnimName_CU);
        MoveName(profile.AnimName_CC, AnimName_CC);
        MoveName(profile.AnimName_CD, AnimName_CD);
        MoveName(profile.AnimName_RU, AnimName_RU);
        MoveName(profile.AnimName_RC, AnimName_RC);
        MoveName(profile.AnimName_RD, AnimName_RD);
    }
    if (GetLinkerVersion() < 0x14b) {
        if (InstanceVersionNumber < 1) {
            const INT currentProfile = CurrentProfileIndex;
            for (INT i = 0; i < Profiles.Num(); i++) {
                CurrentProfileIndex = i;
                for (INT j = 0; j < Profiles(i).AimComponents.Num(); j++)
                    for (INT aimDir = ANIMAIM_LEFTUP; aimDir <= ANIMAIM_RIGHTDOWN; aimDir++)
                        ConvertAimRotation(j, aimDir);
            }
            CurrentProfileIndex = currentProfile;
        }
        InstanceVersionNumber = 0;
    }
}

// 823dcc40
void UAnimNodeAimOffset::PostEditChange(UProperty* property)
{
    UObject::PostEditChange(property);
    if (property->GetFName() == FName(TEXT("bBakeFromAnimations"), 0, FNAME_Add, 1)) {
        bBakeFromAnimations = 0;
        BakeOffsetsFromAnimations();
    }
}

// 823dcd08
void UAnimNodeAimOffset::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNodeBlendBase::InitAnim(meshComp, parent);
    UpdateListOfRequiredBones();
}

// 823dce38
void UAnimNodeAimOffset::UpdateListOfRequiredBones()
{
    RequiredBones.Empty();
    FAimOffsetProfile* profile = GetCurrentProfile();
    if (!profile)
        return;
    TArray<FAimComponent>& components = profile->AimComponents;
    for (INT i = 0; i < components.Num(); i++)
        components(i).BoneIndex = -1;
    if (!SkelComponent || !SkelComponent->SkeletalMesh)
        return;
    const TArray<FMeshBone>& skeleton = RefSkeleton(SkelComponent->SkeletalMesh);
    for (INT i = 0; i < skeleton.Num(); i++)
        for (INT j = 0; j < components.Num(); j++)
            if (components(j).BoneName == skeleton(i).Name) {
                components(j).BoneIndex = i;
                RequiredBones.AddItem(static_cast<BYTE>(i));
                break;
            }
    EnsureParentsPresent(RequiredBones, SkelComponent->SkeletalMesh);
}

// the offset of a bone for an aim of -1 to 1 on both axes
static void InterpolateAim(FAimComponent& c, const FVector2D& aim, FQuat& rotation, FVector& translation)
{
    const FAimTransform *p00, *p10, *p01, *p11;
    FLOAT x = aim.X, y = aim.Y;
    if (!(aim.X < 0.f)) {
        if (!(aim.Y < 0.f)) {
            p00 = &c.CC, p10 = &c.RC, p01 = &c.CU, p11 = &c.RU;
        } else {
            p00 = &c.CD, p10 = &c.RD, p01 = &c.CC, p11 = &c.RC;
            y += 1.f;
        }
    } else {
        x += 1.f;
        if (!(aim.Y < 0.f)) {
            p00 = &c.LC, p10 = &c.CC, p01 = &c.LU, p11 = &c.CU;
        } else {
            p00 = &c.LD, p10 = &c.CD, p01 = &c.LC, p11 = &c.CC;
            y += 1.f;
        }
    }
    rotation = BiLerpQuat(p00->Quaternion, p10->Quaternion, p01->Quaternion, p11->Quaternion, x, y);
    translation = BiLerpVector(p00->Translation, p10->Translation, p01->Translation, p11->Translation, x, y);
}

// 823dd020
void UAnimNodeAimOffset::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion))
        return;
    GetChildPose(Children(0).Anim, SkelComponent, atoms, desiredBones, rootMotionDelta, bHasRootMotion);
    if (!SkelComponent || RequiredBones.Num() == 0)
        return;
    FAimOffsetProfile* profile = GetCurrentProfile();
    if (!profile)
        return;

    FVector2D aim = NormalizeAim(GetAim(), AngleOffset, profile->HorizontalRange, profile->VerticalRange);
    PostAimProcessing(aim);

    const TArray<FMeshBone>& skeleton = RefSkeleton(SkelComponent->SkeletalMesh);
    if (BoneTM.Num() != skeleton.Num()) {
        BoneTM.Empty();
        BoneTM.AddZeroed(skeleton.Num());
    }
    TArray<BYTE> bones;
    IntersectBoneIndices(bones, RequiredBones, desiredBones);
    for (INT i = 0; i < bones.Num(); i++) {
        const INT boneIndex = bones(i);
        const INT parentIndex = skeleton(boneIndex).ParentIndex;
        FMatrix& boneTM = BoneTM(boneIndex);
        boneTM = BoneAtomMatrix(atoms(boneIndex));
        if (boneIndex > 0)
            boneTM = boneTM * BoneTM(parentIndex);

        FAimComponent* component = nullptr;
        for (INT j = 0; j < profile->AimComponents.Num() && !component; j++)
            if (profile->AimComponents(j).BoneIndex == boneIndex)
                component = &profile->AimComponents(j);
        if (!component)
            continue;

        FQuat aimQuat;
        FVector aimTranslation;
        if (bForceAimDir) {
            const FAimTransform& forced = AimTransform(*component, ForcedAimDir);
            aimQuat = forced.Quaternion;
            aimTranslation = forced.Translation;
        } else {
            InterpolateAim(*component, aim, aimQuat, aimTranslation);
        }

        // the offset turns the bone in component space, about its own origin
        const FMatrix aimMatrix = MakeQuatMatrix(aimQuat, MakeVector(0.f, 0.f, 0.f));
        const UBOOL bTranslate = !IsNearlyZero(aimTranslation), bRotate = !IsZero(MatrixRotator(aimMatrix));
        if (!bTranslate && !bRotate)
            continue;
        const FVector origin = bTranslate ? boneTM.WPlane + aimTranslation : MakeVector(boneTM.WPlane.X, boneTM.WPlane.Y, boneTM.WPlane.Z);
        if (bRotate)
            boneTM = boneTM * aimMatrix;
        MatrixRow(boneTM, 3) = origin;

        const FMatrix local = boneIndex == 0 ? boneTM : boneTM * MatrixInverse(BoneTM(parentIndex));
        atoms(boneIndex).Rotation = MatrixQuat(local);
        atoms(boneIndex).Translation = local.WPlane;
    }
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}

// 823de258
void UAnimNodeAimOffset::BakeOffsetsFromAnimations()
{
    if (!SkelComponent || !SkelComponent->SkeletalMesh) {
        appMsgf(0, TEXT(" No SkeletalMesh to import animations from. Aborting."));
        return;
    }
    FAimOffsetProfile* profile = GetCurrentProfile();
    if (!profile)
        return;
    profile->AimComponents.Empty();

    UAnimNodeSequence* sequence =
        static_cast<UAnimNodeSequence*>(StaticConstructObject(UAnimNodeSequence::StaticClass(), GObjTransientPkg));
    sequence->SkelComponent = SkelComponent;
    TArray<FBoneAtom> centerPose, pose;
    sequence->SetAnim(profile->AnimName_CC);
    if (!sequence->AnimSeq || !ExtractAnimationData(sequence, centerPose)) {
        appMsgf(0, TEXT(" Couldn't get CenterCenter pose, this is necessary. Aborting."));
        return;
    }
    const struct {
        FName Name;
        INT AimDir;
    } directions[] = {{profile->AnimName_LU, ANIMAIM_LEFTUP}, {profile->AnimName_LC, ANIMAIM_LEFTCENTER},
        {profile->AnimName_LD, ANIMAIM_LEFTDOWN}, {profile->AnimName_CU, ANIMAIM_CENTERUP}, {profile->AnimName_CD, ANIMAIM_CENTERDOWN},
        {profile->AnimName_RU, ANIMAIM_RIGHTUP}, {profile->AnimName_RC, ANIMAIM_RIGHTCENTER}, {profile->AnimName_RD, ANIMAIM_RIGHTDOWN}};
    for (const auto& direction : directions) {
        sequence->SetAnim(direction.Name);
        if (sequence->AnimSeq && ExtractAnimationData(sequence, pose))
            ExtractOffsets(centerPose, pose, direction.AimDir);
    }
    UpdateListOfRequiredBones();
    sequence->SkelComponent = nullptr;
    appMsgf(0, TEXT(" Export finished, check log for details."));
}

// 823de640: the offsets that turn the center pose into the pose of a direction
void UAnimNodeAimOffset::ExtractOffsets(const TArray<FBoneAtom>& refAtoms, const TArray<FBoneAtom>& atoms, INT aimDir)
{
    const TArray<FMeshBone>& skeleton = RefSkeleton(SkelComponent->SkeletalMesh);
    TArray<FMatrix> targetTM;
    targetTM.AddZeroed(atoms.Num());
    for (INT i = 0; i < atoms.Num(); i++) {
        // both poses hang on the parent of the target, so that only the change of this bone is left
        FMatrix& target = targetTM(i);
        target = BoneAtomMatrix(atoms(i));
        FMatrix ref = BoneAtomMatrix(refAtoms(i));
        if (i > 0) {
            target = target * targetTM(skeleton(i).ParentIndex);
            ref = ref * targetTM(skeleton(i).ParentIndex);
        }

        const FVector translation = target.WPlane - ref.WPlane;
        if (!IsNearlyZero(translation)) {
            const INT componentIndex = GetComponentIdxFromBoneIdx(i);
            if (FVector* offset = componentIndex == -1 ? nullptr : GetBoneAimTranslation(componentIndex, aimDir))
                *offset = translation;
        }

        FMatrix targetRotation = target;
        for (FMatrix* m : {&targetRotation, &ref}) {
            RemoveScaling(*m);
            MatrixRow(*m, 3) = MakeVector(0.f, 0.f, 0.f);
        }
        const FMatrix rotation = MatrixInverse(ref) * targetRotation;
        if (!IsZero(MatrixRotator(rotation))) {
            const INT componentIndex = GetComponentIdxFromBoneIdx(i);
            if (FQuat* offset = componentIndex == -1 ? nullptr : GetBoneAimQuaternion(componentIndex, aimDir))
                *offset = MatrixQuat(rotation);
        }
    }
}

// 823dede8: the entry of a bone. makes one in front of the first entry of a bone below it.
INT UAnimNodeAimOffset::GetComponentIdxFromBoneIdx(INT boneIndex)
{
    FAimOffsetProfile* profile = GetCurrentProfile();
    if (boneIndex == -1 || !profile)
        return -1;
    TArray<FAimComponent>& components = profile->AimComponents;
    for (INT i = 0; i < components.Num(); i++)
        if (components(i).BoneIndex == boneIndex)
            return i;
    USkeletalMesh* mesh = SkelComponent->SkeletalMesh;
    const FName boneName = RefSkeleton(mesh)(boneIndex).Name;
    if (boneName == NAME_None)
        return -1;
    INT insertIndex = components.Num();
    for (INT i = 0; i < components.Num(); i++)
        if (mesh->MatchRefBone(components(i).BoneName) > boneIndex) {
            insertIndex = i;
            break;
        }
    FAimComponent component{};
    component.BoneName = boneName;
    component.BoneIndex = boneIndex;
    for (INT aimDir = ANIMAIM_LEFTUP; aimDir <= ANIMAIM_RIGHTDOWN; aimDir++)
        AimTransform(component, aimDir).Quaternion = MakeQuat(0.f, 0.f, 0.f, 1.f);
    InsertItem(components, insertIndex, component);
    return insertIndex;
}

// 823df460
UBOOL UAnimNodeAimOffset::ExtractAnimationData(UAnimNodeSequence* sequence, TArray<FBoneAtom>& atoms)
{
    const INT numBones = RefSkeleton(SkelComponent->SkeletalMesh).Num();
    if (atoms.Num() != numBones) {
        atoms.Empty();
        atoms.AddZeroed(numBones);
    }
    TArray<BYTE> bones;
    for (INT i = 0; i < numBones; i++)
        bones.AddItem(static_cast<BYTE>(i));
    FBoneAtom rootMotionDelta;
    INT bHasRootMotion;
    sequence->GetBoneAtoms(atoms, bones, rootMotionDelta, bHasRootMotion);
    return 1;
}

// 823df598
void UAnimNodeAimOffset::SetActiveProfileByName(FName profileName)
{
    for (INT i = 0; i < Profiles.Num(); i++)
        if (Profiles(i).ProfileName == profileName) {
            SetActiveProfileByIndex(i);
            return;
        }
}

// 823df620
void UAnimNodeAimOffset::SetActiveProfileByIndex(INT profileIndex)
{
    if (profileIndex == CurrentProfileIndex || profileIndex < 0 || profileIndex >= Profiles.Num())
        return;
    CurrentProfileIndex = profileIndex;
    UpdateListOfRequiredBones();
}

// 823df650
void UAnimNodeBlendByAim::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (!bInitialized || totalWeight > ZERO_ANIMWEIGHT_THRESH) {
        if (!bInitialized) {
            UAnimNodeSequence** nodes[] = {&SeqNode1, &SeqNode2, &SeqNode3, &SeqNode4};
            for (INT i = 0; i < 4; i++) {
                UAnimNode* child = Children(i).Anim;
                if (*nodes[i] != child && child)
                    *nodes[i] = Cast<UAnimNodeSequence>(child);
            }
        }
        if (bInitialized || (SeqNode1 && SeqNode2 && SeqNode3 && SeqNode4))
            UpdateAim();
    }
    UAnimNodeBlendBase::TickAnim(deltaSeconds, totalWeight);
}

// picks the four animations around the aim and their weights
void UAnimNodeBlendByAim::UpdateAim()
{
    FVector2D aim = NormalizeAim(GetAim(), AngleOffset, HorizontalRange, VerticalRange);
    if (bInitialized && std::fabs(aim.X - PreviousAim.X) < KINDA_SMALL_NUMBER && std::fabs(aim.Y - PreviousAim.Y) < KINDA_SMALL_NUMBER)
        return;
    bInitialized = 1;
    PreviousAim = aim;

    const auto setAnims = [this](FName name1, FName name2, FName name3, FName name4) {
        if (SeqNode1->AnimSeqName == name1)
            return;
        SeqNode1->SetAnim(name1);
        SeqNode2->SetAnim(name2);
        SeqNode3->SetAnim(name3);
        SeqNode4->SetAnim(name4);
    };
    if (!(aim.X < 0.f)) {
        if (!(aim.Y < 0.f)) {
            setAnims(AnimName_CC, AnimName_RC, AnimName_CU, AnimName_RU);
        } else {
            setAnims(AnimName_CD, AnimName_RD, AnimName_CC, AnimName_RC);
            aim.Y += 1.f;
        }
    } else {
        if (!(aim.Y < 0.f)) {
            setAnims(AnimName_LC, AnimName_CC, AnimName_LU, AnimName_CU);
        } else {
            setAnims(AnimName_LD, AnimName_CD, AnimName_LC, AnimName_CC);
            aim.Y += 1.f;
        }
        aim.X += 1.f;
    }

    // a bilinear blend of 1 in one corner and 0 in the others
    const auto biLerp = [&aim](FLOAT p00, FLOAT p10, FLOAT p01, FLOAT p11) {
        const FLOAT low = p00 + (p10 - p00) * aim.X, high = p01 + (p11 - p01) * aim.X;
        return low + (high - low) * aim.Y;
    };
    Children(0).Weight = biLerp(1.f, 0.f, 0.f, 0.f);
    Children(1).Weight = biLerp(0.f, 1.f, 0.f, 0.f);
    Children(2).Weight = biLerp(0.f, 0.f, 1.f, 0.f);
    Children(3).Weight = biLerp(0.f, 0.f, 0.f, 1.f);
}

// 823dfc68, 823dfca0, 823dfce0: one body for both nodes
FLOAT UAnimNodeAimOffset::GetSliderPosition(INT sliderIndex, INT valueIndex)
{
    return valueIndex == 0 ? Aim.X * 0.5f + 0.5f : Aim.Y * -0.5f + 0.5f;
}
FLOAT UAnimNodeBlendByAim::GetSliderPosition(INT sliderIndex, INT valueIndex)
{
    return valueIndex == 0 ? Aim.X * 0.5f + 0.5f : Aim.Y * -0.5f + 0.5f;
}
void UAnimNodeAimOffset::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue)
{
    if (valueIndex == 0)
        Aim.X = (newValue - 0.5f) * 2.f;
    else
        Aim.Y = (newValue - 0.5f) * -2.f;
}
void UAnimNodeBlendByAim::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue)
{
    if (valueIndex == 0)
        Aim.X = (newValue - 0.5f) * 2.f;
    else
        Aim.Y = (newValue - 0.5f) * -2.f;
}
FString UAnimNodeAimOffset::GetSliderDrawValue(INT sliderIndex) { return Printf(TEXT("%0.2f,%0.2f"), Aim.X, Aim.Y); }
FString UAnimNodeBlendByAim::GetSliderDrawValue(INT sliderIndex) { return Printf(TEXT("%0.2f,%0.2f"), Aim.X, Aim.Y); }

// 822606b8
void UAnimNodeAimOffset::execSetActiveProfileByName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(profileName);
    P_FINISH;
    SetActiveProfileByName(profileName);
}

// 82260768
void UAnimNodeAimOffset::execSetActiveProfileByIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileIndex);
    P_FINISH;
    SetActiveProfileByIndex(profileIndex);
}
