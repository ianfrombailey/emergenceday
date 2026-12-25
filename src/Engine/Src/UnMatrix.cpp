// matrix and bone atom math of the skeleton code.
#include "UnAnim.h"

#include <cstring>
#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif

const FQuat QuatIdentity = {0.f, 0.f, 0.f, 1.f};
const FMatrix MatrixIdentity = {{{1.f, 0.f, 0.f}, 0.f}, {{0.f, 1.f, 0.f}, 0.f}, {{0.f, 0.f, 1.f}, 0.f}, {{0.f, 0.f, 0.f}, 1.f}};

FMatrix operator*(const FMatrix& a, const FMatrix& b)
{
    FMatrix result;
#if defined(__ARM_NEON)
    // (the sums are made in the order of the plain code below, so the results are the same)
    const float32x4_t x = vld1q_f32(&b.XPlane.X), y = vld1q_f32(&b.YPlane.X), z = vld1q_f32(&b.ZPlane.X), w = vld1q_f32(&b.WPlane.X);
    for (INT i = 0; i < 4; i++) {
        const float32x4_t r = vld1q_f32(&(&a.XPlane)[i].X);
        const float32x2_t low = vget_low_f32(r), high = vget_high_f32(r);
        float32x4_t sum = vaddq_f32(vmulq_lane_f32(x, low, 0), vmulq_lane_f32(y, low, 1));
        sum = vaddq_f32(sum, vmulq_lane_f32(z, high, 0));
        vst1q_f32(&(&result.XPlane)[i].X, vaddq_f32(sum, vmulq_lane_f32(w, high, 1)));
    }
#else
    for (INT i = 0; i < 4; i++) {
        const FPlane& r = (&a.XPlane)[i];
        FPlane& out = (&result.XPlane)[i];
        out.X = r.X * b.XPlane.X + r.Y * b.YPlane.X + r.Z * b.ZPlane.X + r.W * b.WPlane.X;
        out.Y = r.X * b.XPlane.Y + r.Y * b.YPlane.Y + r.Z * b.ZPlane.Y + r.W * b.WPlane.Y;
        out.Z = r.X * b.XPlane.Z + r.Y * b.YPlane.Z + r.Z * b.ZPlane.Z + r.W * b.WPlane.Z;
        out.W = r.X * b.XPlane.W + r.Y * b.YPlane.W + r.Z * b.ZPlane.W + r.W * b.WPlane.W;
    }
#endif
    return result;
}

namespace {

// the determinants of the matrix without one column and each of the rows in turn. A to C are the columns that stay.
template <INT A, INT B, INT C>
inline void Minors(const FLOAT (&m)[4][4], FLOAT (&minor)[4])
{
    const auto pair = [&](INT a, INT b) { return m[a][B] * m[b][C] - m[a][C] * m[b][B]; };
    const FLOAT p01 = pair(0, 1), p02 = pair(0, 2), p03 = pair(0, 3), p12 = pair(1, 2), p13 = pair(1, 3), p23 = pair(2, 3);
    minor[0] = m[1][A] * p23 - m[2][A] * p13 + m[3][A] * p12;
    minor[1] = m[0][A] * p23 - m[2][A] * p03 + m[3][A] * p02;
    minor[2] = m[0][A] * p13 - m[1][A] * p03 + m[3][A] * p01;
    minor[3] = m[0][A] * p12 - m[1][A] * p02 + m[2][A] * p01;
}

inline FLOAT Determinant(const FLOAT (&m)[4][4], const FLOAT (&minor)[4])
{
    return m[0][0] * minor[0] - m[1][0] * minor[1] + m[2][0] * minor[2] - m[3][0] * minor[3];
}

}

// 821949e0
FLOAT MatrixDeterminant(const FMatrix& m)
{
    FLOAT from[4][4], minor[4];
    std::memcpy(from, &m, sizeof(from));
    Minors<1, 2, 3>(from, minor);
    return Determinant(from, minor);
}

// 82194ab8
FMatrix MatrixInverse(const FMatrix& m)
{
    FLOAT from[4][4], minor[4][4];
    std::memcpy(from, &m, sizeof(from));
    Minors<1, 2, 3>(from, minor[0]);
    const FLOAT determinant = Determinant(from, minor[0]);
    if (determinant == 0.f)
        return MatrixIdentity;
    Minors<0, 2, 3>(from, minor[1]);
    Minors<0, 1, 3>(from, minor[2]);
    Minors<0, 1, 2>(from, minor[3]);
    const FLOAT scale = 1.f / determinant;
    for (INT i = 0; i < 4; i++)
        for (INT j = 0; j < 4; j++) {
            const FLOAT value = minor[i][j] * scale;
            minor[i][j] = (i + j) & 1 ? -value : value;
        }
    FMatrix result;
    std::memcpy(&result, minor, sizeof(minor));
    return result;
}

// 821bef70
void MirrorMatrix(FMatrix& m, BYTE mirrorAxis, BYTE flipAxis)
{
    const auto index = [](BYTE axis) { return axis == AXIS_X ? 0 : axis == AXIS_Y ? 1 : axis == AXIS_Z ? 2 : -1; };
    if (const INT column = index(mirrorAxis); column >= 0)
        for (INT row = 0; row < 4; row++)
            (&MatrixRow(m, row).X)[column] *= -1.f;
    if (const INT row = index(flipAxis); row >= 0)
        MatrixRow(m, row) = MatrixRow(m, row) * -1.f;
}

// 82194930
void NormalizeQuat(FQuat& q)
{
    const FLOAT squareSum = Dot(q, q);
    if (squareSum < 1e-5f) {
        q = QuatIdentity;
        return;
    }
    if (std::fabs(squareSum - 1.f) < 1e-5f)
        return;
    q = q * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(squareSum)));
}

const FBoneAtom BoneAtomIdentity = {{0.f, 0.f, 0.f, 1.f}, {0.f, 0.f, 0.f}, 1.f};

void AccumulateAtom(FBoneAtom& sum, const FBoneAtom& atom, FLOAT weight)
{
    const FQuat rotation = Dot(sum.Rotation, atom.Rotation) < 0.f ? atom.Rotation * -1.f : atom.Rotation;
    sum.Rotation = sum.Rotation + rotation * weight;
    sum.Translation = sum.Translation + atom.Translation * weight;
    sum.Scale += atom.Scale * weight;
}

// 82194ef0
FMatrix BoneAtomMatrix(const FBoneAtom& atom)
{
    FMatrix m = MakeQuatMatrix(atom.Rotation, atom.Translation);
    for (INT row = 0; row < 3; row++)
        MatrixRow(m, row) = MatrixRow(m, row) * atom.Scale;
    return m;
}

FBoneAtom MatrixBoneAtom(const FMatrix& m)
{
    return MakeBoneAtom(MatrixQuat(m), m.WPlane, 1.f);
}

FMatrix TransposeAdjoint(const FMatrix& m)
{
    const FVector x = MatrixRow(m, 0), y = MatrixRow(m, 1), z = MatrixRow(m, 2);
    FMatrix result{};
    MatrixRow(result, 0) = Cross(y, z);
    MatrixRow(result, 1) = Cross(z, x);
    MatrixRow(result, 2) = Cross(x, y);
    result.WPlane.W = 1.f;
    return result;
}

FPlane TransformPlane(const FPlane& plane, const FMatrix& m, FLOAT determinant, const FMatrix& transposeAdjoint)
{
    FVector normal = SafeNormal(TransformNormal(transposeAdjoint, plane));
    if (determinant < 0.f)
        normal = normal * -1.f;
    FPlane result;
    static_cast<FVector&>(result) = normal;
    result.W = Dot(TransformPoint(m, static_cast<const FVector&>(plane) * plane.W), normal);
    return result;
}
