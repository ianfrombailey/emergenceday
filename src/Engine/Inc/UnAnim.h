// the types and helpers of the animation code that are not in script.
#pragma once

#include "EngineClasses.h"
#include "CoreEnums.h"
#include "EngineEnums.h"
#include "UnMap.h"
#include "UnMatrix.h"

inline FArchive& operator<<(FArchive& ar, FQuat& q) { return ar << q.X << q.Y << q.Z << q.W; }

// weights under the first are nothing, weights from the second on are everything
constexpr FLOAT ZERO_ANIMWEIGHT_THRESH = 1e-5f;
constexpr FLOAT FULL_ANIMWEIGHT_THRESH = 1.f - ZERO_ANIMWEIGHT_THRESH;
constexpr FLOAT ANIM_BIG_NUMBER = 3.4e38f;

struct FJointPos {
    FQuat Orientation;
    FVector Position;
    FLOAT Length;
    FVector Size;
};

// a bone of the reference skeleton. the root is its own parent.
struct FMeshBone {
    FName Name;
    DWORD Flags;
    FJointPos BonePos;
    INT ParentIndex;
    INT NumChildren;
    INT Depth;
};

// script only knows the array as a mirror
inline TArray<FMeshBone>& RefSkeleton(USkeletalMesh* mesh) { return reinterpret_cast<TArray<FMeshBone>&>(mesh->RefSkeleton); }
inline const TMap<FName, INT>& BoneIndexMap(const USkeletalMesh* mesh) { return reinterpret_cast<const TMap<FName, INT>&>(mesh->NameIndexMap); }

extern const FBoneAtom BoneAtomIdentity; // 82bbe200

inline FBoneAtom MakeBoneAtom(const FQuat& rotation, const FVector& translation, FLOAT scale) { return {rotation, translation, scale}; }
inline FBoneAtom operator*(const FBoneAtom& a, FLOAT weight) { return {a.Rotation * weight, a.Translation * weight, a.Scale * weight}; }
// adds the atom times weight. its rotation is negated first when that is the shorter way.
void AccumulateAtom(FBoneAtom& sum, const FBoneAtom& atom, FLOAT weight);
// 82194ef0: scales the rotation only
FMatrix BoneAtomMatrix(const FBoneAtom& atom);
// the rotation and translation of the matrix with scale 1
FBoneAtom MatrixBoneAtom(const FMatrix& m);

// 823d5fa8: the reference pose of the listed bones
void FillWithRefPose(TArray<FBoneAtom>& atoms, const TArray<BYTE>& requiredBones, const TArray<FMeshBone>& refSkeleton);
// the pose of a child, or the reference pose for an empty connector
void GetChildPose(UAnimNode* child, USkeletalMeshComponent* component, TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones,
                  FBoneAtom& rootMotionDelta, INT& bHasRootMotion);
// brings an aim into -1 to 1 for the angle offset and the ranges of a node. a range of 0 is not used.
FVector2D NormalizeAim(FVector2D aim, const FVector2D& angleOffset, const FVector2D& horizontalRange, const FVector2D& verticalRange);
// 823d6040: puts the missing parents of the bones in the sorted list
void EnsureParentsPresent(TArray<BYTE>& boneIndices, USkeletalMesh* mesh);
// 823d8c88: adds the bones that are in both sorted lists
void IntersectBoneIndices(TArray<BYTE>& output, const TArray<BYTE>& a, const TArray<BYTE>& b);

template <class T>
void InsertItem(TArray<T>& array, INT index, const T& item)
{
    const T copy(item);
    array.AddItem(copy);
    for (INT i = array.Num() - 1; i > index; i--)
        array(i) = array(i - 1);
    array(index) = copy;
}

template <class T>
INT FindItem(const TArray<T>& array, const T& item)
{
    for (INT i = 0; i < array.Num(); i++)
        if (array(i) == item)
            return i;
    return -1;
}

template <class T>
INT AddUniqueItem(TArray<T>& array, const T& item)
{
    const INT index = FindItem(array, item);
    return index == -1 ? array.AddItem(item) : index;
}

// positions of 0 to 1 in a synch group. the offset of the node is taken out or put in.
FLOAT GetGroupRelativePosition(const UAnimNodeSequence* node);                                // 823dffd8
FLOAT FindGroupRelativePosition(const UAnimNodeSequence* node, FLOAT groupRelativePosition); // 823e00f8
FLOAT FindGroupPosition(const UAnimNodeSequence* node, FLOAT groupRelativePosition);         // 823e0060


// 82194da8: brings the first three rows to length 1
void RemoveMatrixScaling(FMatrix& m);
FMatrix MakeRotationTranslationMatrix(const FRotator& rotation, const FVector& translation);                                     // 82324350
FMatrix MakeScaleRotationTranslationMatrix(const FVector& scale, const FRotator& rotation, const FVector& translation);         // 823f6a10

// 823f69a8 and 822e8290
FBoxSphereBounds BoxBounds(const FBox& box);
FBoxSphereBounds TransformBounds(const FBoxSphereBounds& bounds, const FMatrix& m);
// the scale of a component with the one of its actor
FVector TotalScale(const UPrimitiveComponent* component);
UBOOL IsUniform(const FVector& scale);
