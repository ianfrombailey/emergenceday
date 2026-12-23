// 4x4 matrix math on rows: a vector is a row that is multiplied from the left.
#pragma once

#include "UnMath.h"

extern const FQuat QuatIdentity;     // 82bbe1b0
extern const FMatrix MatrixIdentity; // 82bbe170

FMatrix operator*(const FMatrix& a, const FMatrix& b);
// 821949e0
FLOAT MatrixDeterminant(const FMatrix& m);
// 82194ab8: the identity for a matrix without an inverse
FMatrix MatrixInverse(const FMatrix& m);
// 821bef70: mirrors along an axis of the parent space and flips one of the own axes
void MirrorMatrix(FMatrix& m, BYTE mirrorAxis, BYTE flipAxis);

// 824c8f58: what turns the normals of planes, without a division
FMatrix TransposeAdjoint(const FMatrix& m);
// 82513f90
FPlane TransformPlane(const FPlane& plane, const FMatrix& m, FLOAT determinant, const FMatrix& transposeAdjoint);

// one of the four rows without its w
inline FVector& MatrixRow(FMatrix& m, INT row) { return (&m.XPlane)[row]; }
inline const FVector& MatrixRow(const FMatrix& m, INT row) { return (&m.XPlane)[row]; }
inline FVector TransformPoint(const FMatrix& m, const FVector& v) { return TransformNormal(m, v) + m.WPlane; }

inline FQuat Inverse(const FQuat& q) { return MakeQuat(-q.X, -q.Y, -q.Z, q.W); }
// 82194930: a quaternion too short to scale becomes the identity
void NormalizeQuat(FQuat& q);

// 82194898: any whole turn counts as none
inline UBOOL IsZero(const FRotator& r) { return !(r.Pitch & 0xffff) && !(r.Yaw & 0xffff) && !(r.Roll & 0xffff); }

inline UBOOL IsNearlyZero(const FVector& v)
{
    return std::fabs(v.X) < KINDA_SMALL_NUMBER && std::fabs(v.Y) < KINDA_SMALL_NUMBER && std::fabs(v.Z) < KINDA_SMALL_NUMBER;
}

// 82194da8
inline void RemoveScaling(FMatrix& m)
{
    for (INT i = 0; i < 3; i++) {
        const FVector row = MatrixRow(m, i);
        if (Dot(row, row) > 1e-8f)
            MatrixRow(m, i) = SafeNormal(row);
    }
}

inline FMatrix MakeTransform(const FRotator& rotation, const FVector& origin)
{
    FMatrix m = MakeRotationMatrix(rotation);
    MatrixRow(m, 3) = origin;
    return m;
}
