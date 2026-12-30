// vector, rotator and matrix math on the script structs.
#pragma once

#include <cmath>

#include "CoreClasses.h"

constexpr FLOAT SMALL_NUMBER = 1e-8f;
constexpr DOUBLE KINDA_SMALL_NUMBER = 1e-4;
constexpr DOUBLE PI = 3.14159265358979323846;

// 821702c8: rounds to zero and clamps as the console does, NaN gives the lowest int
INT appTrunc(FLOAT f);
// 828d0a58: the c runtime's rand, 0 to 32767
INT appRand();
void appSRand(DWORD seed); // 828d0a28: for the calling thread
// integer arithmetic that wraps, as the console's does
inline INT WrapInt(s64 value) { return static_cast<INT>(static_cast<DWORD>(value)); }

// 82bfc5f0: sines of a full turn in 16384 steps. rotator angles are 65536 to the turn.
class FGlobalMath {
public:
    FGlobalMath();
    FLOAT SinTab(INT angle) const { return Table[(angle >> 2) & 16383]; }
    FLOAT CosTab(INT angle) const { return Table[(WrapInt(static_cast<s64>(angle) + 16384) >> 2) & 16383]; }

private:
    FLOAT Table[16384];
};
extern FGlobalMath GMath;

inline FVector MakeVector(FLOAT x, FLOAT y, FLOAT z)
{
    FVector v;
    v.X = x;
    v.Y = y;
    v.Z = z;
    return v;
}
inline FVector operator-(const FVector& v) { return MakeVector(-v.X, -v.Y, -v.Z); }
inline FVector operator+(const FVector& a, const FVector& b) { return MakeVector(a.X + b.X, a.Y + b.Y, a.Z + b.Z); }
inline FVector operator-(const FVector& a, const FVector& b) { return MakeVector(a.X - b.X, a.Y - b.Y, a.Z - b.Z); }
inline FVector operator*(const FVector& a, const FVector& b) { return MakeVector(a.X * b.X, a.Y * b.Y, a.Z * b.Z); }
inline FVector operator*(const FVector& v, FLOAT scale) { return MakeVector(v.X * scale, v.Y * scale, v.Z * scale); }
inline FVector operator/(const FVector& v, FLOAT scale) { return v * (1.f / scale); }
inline bool operator==(const FVector& a, const FVector& b) { return a.X == b.X && a.Y == b.Y && a.Z == b.Z; }
inline bool operator!=(const FVector& a, const FVector& b) { return !(a == b); }
inline FLOAT Dot(const FVector& a, const FVector& b) { return a.X * b.X + a.Y * b.Y + a.Z * b.Z; }
inline FVector Cross(const FVector& a, const FVector& b)
{
    return MakeVector(a.Y * b.Z - a.Z * b.Y, a.Z * b.X - a.X * b.Z, a.X * b.Y - a.Y * b.X);
}
// the unit vector, zero for vectors too short to have one
FVector SafeNormal(const FVector& v);

inline FRotator MakeRotator(INT pitch, INT yaw, INT roll)
{
    FRotator r;
    r.Pitch = pitch;
    r.Yaw = yaw;
    r.Roll = roll;
    return r;
}
inline bool operator==(const FRotator& a, const FRotator& b) { return a.Pitch == b.Pitch && a.Yaw == b.Yaw && a.Roll == b.Roll; }
FRotator operator+(const FRotator& a, const FRotator& b);
FRotator operator-(const FRotator& a, const FRotator& b);
FRotator operator*(const FRotator& r, FLOAT scale);
// 821948f8: the same angle from -32768 to 32767
INT NormalizeAxis(INT angle);
FRotator Normalize(const FRotator& r);

// the direction as pitch and yaw
FRotator VectorRotation(const FVector& v);
// 8218fcc8
FMatrix MakeRotationMatrix(const FRotator& rotation);

// v times the upper 3x3 of the matrix, and times its transpose
inline FVector TransformNormal(const FMatrix& m, const FVector& v)
{
    return MakeVector(m.XPlane.X * v.X + m.YPlane.X * v.Y + m.ZPlane.X * v.Z, m.XPlane.Y * v.X + m.YPlane.Y * v.Y + m.ZPlane.Y * v.Z,
                      m.XPlane.Z * v.X + m.YPlane.Z * v.Y + m.ZPlane.Z * v.Z);
}
inline FVector InverseTransformNormal(const FMatrix& m, const FVector& v)
{
    return MakeVector(Dot(m.XPlane, v), Dot(m.YPlane, v), Dot(m.ZPlane, v));
}

// 8238b260: the rotation of an orthogonal matrix
FRotator MatrixRotator(const FMatrix& m);

inline FQuat MakeQuat(FLOAT x, FLOAT y, FLOAT z, FLOAT w)
{
    FQuat q;
    q.X = x;
    q.Y = y;
    q.Z = z;
    q.W = w;
    return q;
}
inline FQuat operator+(const FQuat& a, const FQuat& b) { return MakeQuat(a.X + b.X, a.Y + b.Y, a.Z + b.Z, a.W + b.W); }
inline FQuat operator-(const FQuat& a, const FQuat& b) { return MakeQuat(a.X - b.X, a.Y - b.Y, a.Z - b.Z, a.W - b.W); }
inline FQuat operator*(const FQuat& q, FLOAT scale) { return MakeQuat(q.X * scale, q.Y * scale, q.Z * scale, q.W * scale); }
FQuat operator*(const FQuat& a, const FQuat& b);
inline FLOAT Dot(const FQuat& a, const FQuat& b) { return a.X * b.X + a.Y * b.Y + a.Z * b.Z + a.W * b.W; }
// 8238b3c0
FQuat MatrixQuat(const FMatrix& m);
// 82194e18
FMatrix MakeQuatMatrix(const FQuat& q, const FVector& translation);
// 82318610
FVector RotateVector(const FQuat& q, const FVector& v);
FQuat QuatFindBetween(const FVector& a, const FVector& b);
FQuat QuatFromAxisAndAngle(const FVector& axis, FLOAT angle);
// 823184c8: goes the shorter way round
FQuat SlerpQuat(const FQuat& a, const FQuat& b, FLOAT alpha);
// 8238bb90: goes the way the signs of a and b give
FQuat SlerpQuatFullPath(const FQuat& a, const FQuat& b, FLOAT alpha);

// 8238c9d8: how far direction is off axisX and axisZ as dot products. false when it points behind axisX.
UBOOL GetDotDistance(FVector2D& dotDist, const FVector& direction, const FVector& axisX, const FVector& axisY, const FVector& axisZ);
// 8238cb30: the same as angles. drops the sign of dotDist.X.
void GetAngularFromDotDist(FVector2D& angularDist, FVector2D& dotDist);

// 82318920: a random unit vector
FVector VRand();
// moves current to target by speed times the distance per second
FLOAT FInterpTo(const FLOAT& current, const FLOAT& target, const FLOAT& deltaTime, const FLOAT& speed);
FVector VInterpTo(const FVector& current, const FVector& target, const FLOAT& deltaTime, const FLOAT& speed);
FRotator RInterpTo(const FRotator& current, const FRotator& target, const FLOAT& deltaTime, const FLOAT& speed);
// the distance to the line through origin, and the closest point on it
FLOAT PointDistToLine(const FVector& point, const FVector& line, const FVector& origin, FVector& closest);
