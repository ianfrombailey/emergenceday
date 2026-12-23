// matrix and bone atom math of the skeleton code.
#include "UnAnim.h"

const FQuat QuatIdentity = {0.f, 0.f, 0.f, 1.f};
const FMatrix MatrixIdentity = {{{1.f, 0.f, 0.f}, 0.f}, {{0.f, 1.f, 0.f}, 0.f}, {{0.f, 0.f, 1.f}, 0.f}, {{0.f, 0.f, 0.f}, 1.f}};

FMatrix operator*(const FMatrix& a, const FMatrix& b)
{
    FMatrix result;
    for (INT i = 0; i < 4; i++) {
        const FPlane& r = (&a.XPlane)[i];
        FPlane& out = (&result.XPlane)[i];
        out.X = r.X * b.XPlane.X + r.Y * b.YPlane.X + r.Z * b.ZPlane.X + r.W * b.WPlane.X;
        out.Y = r.X * b.XPlane.Y + r.Y * b.YPlane.Y + r.Z * b.ZPlane.Y + r.W * b.WPlane.Y;
        out.Z = r.X * b.XPlane.Z + r.Y * b.YPlane.Z + r.Z * b.ZPlane.Z + r.W * b.WPlane.Z;
        out.W = r.X * b.XPlane.W + r.Y * b.YPlane.W + r.Z * b.ZPlane.W + r.W * b.WPlane.W;
    }
    return result;
}

namespace {

FLOAT Element(const FMatrix& m, INT row, INT column) { return (&(&m.XPlane)[row].X)[column]; }

// the determinant of the matrix without one row and one column
FLOAT Minor(const FMatrix& m, INT row, INT column)
{
    INT r[3], c[3];
    for (INT i = 0, j = 0, k = 0; i < 4; i++) {
        if (i != row)
            r[j++] = i;
        if (i != column)
            c[k++] = i;
    }
    const auto pair = [&](INT a, INT b) {
        return Element(m, r[a], c[1]) * Element(m, r[b], c[2]) - Element(m, r[a], c[2]) * Element(m, r[b], c[1]);
    };
    return Element(m, r[0], c[0]) * pair(1, 2) - Element(m, r[1], c[0]) * pair(0, 2) + Element(m, r[2], c[0]) * pair(0, 1);
}

}

// 821949e0
FLOAT MatrixDeterminant(const FMatrix& m)
{
    return Element(m, 0, 0) * Minor(m, 0, 0) - Element(m, 1, 0) * Minor(m, 1, 0) + Element(m, 2, 0) * Minor(m, 2, 0) -
           Element(m, 3, 0) * Minor(m, 3, 0);
}

// 82194ab8
FMatrix MatrixInverse(const FMatrix& m)
{
    const FLOAT determinant = MatrixDeterminant(m);
    if (determinant == 0.f)
        return MatrixIdentity;
    const FLOAT scale = 1.f / determinant;
    FMatrix result;
    for (INT i = 0; i < 4; i++)
        for (INT j = 0; j < 4; j++) {
            const FLOAT value = Minor(m, j, i) * scale;
            (&(&result.XPlane)[i].X)[j] = (i + j) & 1 ? -value : value;
        }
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
