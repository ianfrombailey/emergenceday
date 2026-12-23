// what the bone controllers share.
#pragma once

#include "UnAnim.h"
#include "UnMatrix.h"

// an axis of a bone, or its opposite
FVector AxisVector(BYTE axis, UBOOL bInvert); // 823f7dd0
// a right handed frame from two of its axes
FMatrix MatrixFromAxes(BYTE axis1, const FVector& v1, BYTE axis2, const FVector& v2); // 823f7eb0
// two axes across a unit vector
void FindAxesAcross(const FVector& v, FVector& axis1, FVector& axis2); // 8238a8f8
void AxisAndAngleBetween(const FVector& from, const FVector& to, FVector& axis, FLOAT& angle); // 823f8138
FQuat QuatFromAxisAngle(const FVector& axis, FLOAT angle); // 823fc970

inline FVector BoneOrigin(const FMatrix& m) { return MatrixRow(m, 3); }
// a point of a frame without scale in the space the frame's matrix comes from
inline FVector InverseTransformPoint(const FMatrix& m, const FVector& p)
{
    const FVector v = p - MatrixRow(m, 3);
    return MakeVector(Dot(MatrixRow(m, 0), v), Dot(MatrixRow(m, 1), v), Dot(MatrixRow(m, 2), v));
}
inline FVector InverseTransformDirection(const FMatrix& m, const FVector& v) { return MakeVector(Dot(MatrixRow(m, 0), v), Dot(MatrixRow(m, 1), v), Dot(MatrixRow(m, 2), v)); }

// turns a bone around its own place
inline FMatrix TurnInPlace(const FMatrix& bone, const FMatrix& turn)
{
    FMatrix turned = bone * turn;
    MatrixRow(turned, 3) = MatrixRow(bone, 3);
    return turned;
}

// a frame of a limb takes an axis along the bone only when it is far enough from the joint's axis
inline UBOOL CanBuildLimbFrame(const FVector& direction, const FVector& jointAxis) { return direction != jointAxis && Dot(direction, jointAxis) < 0.1; }

// where the joint and the end of two bones go so that the end reaches the target, or gets as near as it can
struct FLimbSolution {
    FVector Joint, End;
    FVector JointAxis; // across the plane of the limb
};
FLimbSolution SolveLimb(const FVector& root, const FVector& target, const FVector& toJointTarget, FLOAT upperLength, FLOAT lowerLength);
