// vector, rotator and matrix math.
#include "UnMath.h"

#include <atomic>
#include <cstdlib>

FGlobalMath GMath;

// 82ab3218: the initializer of GMath
FGlobalMath::FGlobalMath()
{
    for (INT i = 0; i < 16384; i++)
        Table[i] = static_cast<FLOAT>(std::sin(static_cast<DOUBLE>(static_cast<FLOAT>(static_cast<FLOAT>(i) * 2.f * (PI / 16384.0)))));
}

INT appTrunc(FLOAT f)
{
    if (!(f > -2147483648.f))
        return INT32_MIN;
    if (f >= 2147483648.f)
        return INT32_MAX;
    return static_cast<INT>(f);
}

// the c runtime keeps the seed per thread. each thread starts at another place, or the emitters of two pool threads would match
static std::atomic<DWORD> GNextRandSeed{1};
static thread_local DWORD GRandSeed = GNextRandSeed.fetch_add(0x9e3779b9u, std::memory_order_relaxed);

INT appRand()
{
    GRandSeed = GRandSeed * 0x343fd + 0x269ec3;
    return static_cast<INT>((GRandSeed >> 16) & 0x7fff);
}

void appSRand(DWORD seed) { GRandSeed = seed; }

FVector SafeNormal(const FVector& v)
{
    const FLOAT squareSum = Dot(v, v);
    if (squareSum == 1.f)
        return v;
    if (squareSum < SMALL_NUMBER)
        return MakeVector(0.f, 0.f, 0.f);
    return v * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(squareSum)));
}

// 821b2b68
FRotator operator+(const FRotator& a, const FRotator& b)
{
    return MakeRotator(WrapInt(static_cast<s64>(a.Pitch) + b.Pitch), WrapInt(static_cast<s64>(a.Yaw) + b.Yaw),
                       WrapInt(static_cast<s64>(a.Roll) + b.Roll));
}

// 821b2ec0
FRotator operator-(const FRotator& a, const FRotator& b)
{
    return MakeRotator(WrapInt(static_cast<s64>(a.Pitch) - b.Pitch), WrapInt(static_cast<s64>(a.Yaw) - b.Yaw),
                       WrapInt(static_cast<s64>(a.Roll) - b.Roll));
}

// 8220ac78, and 823186d8 with the arguments swapped
FRotator operator*(const FRotator& r, FLOAT scale)
{
    return MakeRotator(appTrunc(static_cast<FLOAT>(r.Pitch) * scale), appTrunc(static_cast<FLOAT>(r.Yaw) * scale),
                       appTrunc(static_cast<FLOAT>(r.Roll) * scale));
}

INT NormalizeAxis(INT angle)
{
    angle &= 0xffff;
    return angle > 32767 ? angle - 0x10000 : angle;
}

// 821b2db8
FRotator Normalize(const FRotator& r) { return MakeRotator(NormalizeAxis(r.Pitch), NormalizeAxis(r.Yaw), NormalizeAxis(r.Roll)); }

static void SetPlane(FPlane& plane, FLOAT x, FLOAT y, FLOAT z, FLOAT w)
{
    plane.X = x;
    plane.Y = y;
    plane.Z = z;
    plane.W = w;
}

FMatrix MakeRotationMatrix(const FRotator& rotation)
{
    const FLOAT SR = GMath.SinTab(rotation.Roll), CR = GMath.CosTab(rotation.Roll);
    const FLOAT SP = GMath.SinTab(rotation.Pitch), CP = GMath.CosTab(rotation.Pitch);
    const FLOAT SY = GMath.SinTab(rotation.Yaw), CY = GMath.CosTab(rotation.Yaw);
    FMatrix m;
    SetPlane(m.XPlane, CP * CY, CP * SY, SP, 0.f);
    SetPlane(m.YPlane, SR * SP * CY - CR * SY, SR * SP * SY + CR * CY, -(SR * CP), 0.f);
    SetPlane(m.ZPlane, -(CR * SP * CY + SR * SY), CY * SR - CR * SP * SY, CR * CP, 0.f);
    SetPlane(m.WPlane, 0.f, 0.f, 0.f, 1.f);
    return m;
}

FVector VRand()
{
    const auto component = [] { return static_cast<FLOAT>(appRand()) * (2.f / 32767.f) - 1.f; };
    FVector v;
    do {
        v.X = component();
        v.Y = component();
        v.Z = component();
    } while (Dot(v, v) > 1.f);
    return v * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(Dot(v, v))));
}

// the part of the distance covered in this step. NaN gives all of it, as on the console.
static FLOAT InterpAlpha(FLOAT deltaTime, FLOAT speed)
{
    const FLOAT alpha = deltaTime * speed;
    return alpha < 0.f ? 0.f : alpha < 1.f ? alpha : 1.f;
}

// 8238ce10
FLOAT FInterpTo(const FLOAT& current, const FLOAT& target, const FLOAT& deltaTime, const FLOAT& speed)
{
    if (deltaTime == 0.f || current == target)
        return current;
    const FLOAT distance = target - current;
    if (distance * distance < KINDA_SMALL_NUMBER)
        return target;
    return InterpAlpha(deltaTime, speed) * distance + current;
}

// 8238cc18
FVector VInterpTo(const FVector& current, const FVector& target, const FLOAT& deltaTime, const FLOAT& speed)
{
    if (deltaTime == 0.f || current == target)
        return current;
    const FVector distance = target - current;
    if (Dot(distance, distance) < KINDA_SMALL_NUMBER)
        return target;
    return current + distance * InterpAlpha(deltaTime, speed);
}

// 8238cd18
FRotator RInterpTo(const FRotator& current, const FRotator& target, const FLOAT& deltaTime, const FLOAT& speed)
{
    if (deltaTime == 0.f || current == target)
        return current;
    return Normalize(current + Normalize(target - current) * InterpAlpha(deltaTime, speed));
}

// 8238c308
FLOAT PointDistToLine(const FVector& point, const FVector& line, const FVector& origin, FVector& closest)
{
    const FVector direction = SafeNormal(line);
    closest = origin + direction * Dot(point - origin, direction);
    const FVector offset = closest - point;
    return std::sqrt(Dot(offset, offset));
}

// radians to the nearest rotator angle
static FLOAT RoundToAngle(DOUBLE radians)
{
    const FLOAT scaled = static_cast<FLOAT>(static_cast<DOUBLE>(static_cast<FLOAT>(radians) * 32768.f) * (1.0 / PI));
    return static_cast<FLOAT>(std::floor(static_cast<DOUBLE>(scaled + 0.5f)));
}

FRotator MatrixRotator(const FMatrix& m)
{
    const FLOAT yaw = RoundToAngle(std::atan2(static_cast<DOUBLE>(m.XPlane.Y), static_cast<DOUBLE>(m.XPlane.X)));
    const FLOAT flat = std::sqrt(m.XPlane.X * m.XPlane.X + m.XPlane.Y * m.XPlane.Y);
    const FLOAT pitch = RoundToAngle(std::atan2(static_cast<DOUBLE>(m.XPlane.Z), static_cast<DOUBLE>(flat)));
    FRotator r = MakeRotator(appTrunc(pitch), appTrunc(yaw), 0);
    // the roll is the angle from the y axis that pitch and yaw alone would give
    const FMatrix unrolled = MakeRotationMatrix(r);
    r.Roll = appTrunc(RoundToAngle(std::atan2(static_cast<DOUBLE>(Dot(m.ZPlane, unrolled.YPlane)), static_cast<DOUBLE>(Dot(m.YPlane, unrolled.YPlane)))));
    return r;
}

FQuat operator*(const FQuat& a, const FQuat& b)
{
    return MakeQuat(a.W * b.X + a.X * b.W + a.Y * b.Z - a.Z * b.Y, a.W * b.Y - a.X * b.Z + a.Y * b.W + a.Z * b.X,
                    a.W * b.Z + a.X * b.Y - a.Y * b.X + a.Z * b.W, a.W * b.W - a.X * b.X - a.Y * b.Y - a.Z * b.Z);
}

FQuat MatrixQuat(const FMatrix& m)
{
    const FLOAT e[3][3] = {{m.XPlane.X, m.XPlane.Y, m.XPlane.Z}, {m.YPlane.X, m.YPlane.Y, m.YPlane.Z}, {m.ZPlane.X, m.ZPlane.Y, m.ZPlane.Z}};
    const auto inverseRoot = [](FLOAT f) { return static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(f))); };
    const FLOAT trace = e[0][0] + e[1][1] + e[2][2];
    if (trace > 0.f) {
        const FLOAT inverse = inverseRoot(trace + 1.f);
        const FLOAT s = inverse * 0.5f;
        return MakeQuat((e[1][2] - e[2][1]) * s, (e[2][0] - e[0][2]) * s, (e[0][1] - e[1][0]) * s, 1.f / inverse * 0.5f);
    }
    INT i = 0;
    if (e[1][1] > e[0][0])
        i = 1;
    if (e[2][2] > e[i][i])
        i = 2;
    const INT j = (i + 1) % 3, k = (j + 1) % 3;
    const FLOAT inverse = inverseRoot(e[i][i] - e[j][j] - e[k][k] + 1.f);
    const FLOAT s = inverse * 0.5f;
    FLOAT q[3];
    q[i] = 1.f / inverse * 0.5f;
    q[j] = (e[i][j] + e[j][i]) * s;
    q[k] = (e[i][k] + e[k][i]) * s;
    return MakeQuat(q[0], q[1], q[2], (e[j][k] - e[k][j]) * s);
}

FMatrix MakeQuatMatrix(const FQuat& q, const FVector& translation)
{
    const FLOAT x2 = q.X * 2.f, y2 = q.Y * 2.f, z2 = q.Z * 2.f;
    const FLOAT xx = q.X * x2, yy = q.Y * y2, zz = q.Z * z2;
    const FLOAT xy = q.X * y2, xz = q.X * z2, yz = q.Y * z2;
    const FLOAT wx = q.W * x2, wy = q.W * y2, wz = q.W * z2;
    FMatrix m;
    SetPlane(m.XPlane, 1.f - (yy + zz), xy + wz, xz - wy, 0.f);
    SetPlane(m.YPlane, xy - wz, 1.f - (xx + zz), yz + wx, 0.f);
    SetPlane(m.ZPlane, xz + wy, yz - wx, 1.f - (xx + yy), 0.f);
    SetPlane(m.WPlane, translation.X, translation.Y, translation.Z, 1.f);
    return m;
}

FVector RotateVector(const FQuat& q, const FVector& v)
{
    const FVector axis = MakeVector(q.X, q.Y, q.Z);
    return Cross(axis, v) * (q.W * 2.f) + axis * (Dot(axis, v) * 2.f) + v * (q.W * q.W - Dot(axis, axis));
}

FQuat QuatFindBetween(const FVector& a, const FVector& b)
{
    const FVector cross = Cross(a, b);
    const FLOAT length = std::sqrt(Dot(cross, cross));
    if (length < KINDA_SMALL_NUMBER)
        return MakeQuat(0.f, 0.f, 0.f, 1.f);
    FLOAT angle = static_cast<FLOAT>(std::asin(static_cast<DOUBLE>(length < 1.f ? length : 1.f))); // rounding can pass 1
    if (Dot(a, b) < 0.f)
        angle = static_cast<FLOAT>(PI - angle);
    const DOUBLE half = angle * 0.5f;
    const FVector axis = cross * (1.f / length) * static_cast<FLOAT>(std::sin(half));
    return MakeQuat(axis.X, axis.Y, axis.Z, static_cast<FLOAT>(std::cos(half)));
}

FQuat QuatFromAxisAndAngle(const FVector& axis, FLOAT angle)
{
    const DOUBLE half = angle * 0.5f;
    const FVector v = SafeNormal(axis) * static_cast<FLOAT>(std::sin(half));
    return MakeQuat(v.X, v.Y, v.Z, static_cast<FLOAT>(std::cos(half)));
}

// the weights of a and b for the angle between them
static void SlerpWeights(FLOAT angle, FLOAT alpha, FLOAT& weightA, FLOAT& weightB)
{
    const FLOAT inverse = 1.f / static_cast<FLOAT>(std::sin(static_cast<DOUBLE>(angle)));
    weightA = static_cast<FLOAT>(std::sin(static_cast<DOUBLE>((1.f - alpha) * angle))) * inverse;
    weightB = static_cast<FLOAT>(std::sin(static_cast<DOUBLE>(angle * alpha))) * inverse;
}

#if defined(__vita__)
// the same without the library's double precision arc cosine and sines, which cost more than the rest of a bone: a root and two
// short polynomials, right to about seven digits. the cosine is 0 to 0.9999.
static void FastSlerpWeights(FLOAT cosine, FLOAT alpha, FLOAT& weightA, FLOAT& weightB)
{
    const FLOAT rest = 1.f - cosine;
    const FLOAT angle = std::sqrt(rest) * (((((((2.251371981e-03f) * cosine + -1.101239636e-02f) * cosine + 2.674934172e-02f) * cosine + -4.872440715e-02f) * cosine + 8.873732986e-02f) * cosine + -2.145836962e-01f) * cosine + 1.570796151e+00f);
    const FLOAT inverse = 1.f / std::sqrt(rest * (1.f + cosine));
    const auto sine = [](FLOAT x) {
        const FLOAT square = x * x;
        return x * (((((2.605166276e-06f) * square + -1.980904636e-04f) * square + 8.333050617e-03f) * square + -1.666665797e-01f) * square + 9.999999957e-01f);
    };
    weightA = sine((1.f - alpha) * angle) * inverse;
    weightB = sine(angle * alpha) * inverse;
}
#endif

FQuat SlerpQuat(const FQuat& a, const FQuat& b, FLOAT alpha)
{
    const FLOAT rawCosine = Dot(a, b);
    const FLOAT cosine = rawCosine < 0.f ? -rawCosine : rawCosine;
    FLOAT weightA = 1.f - alpha, weightB = alpha;
#if defined(__vita__)
    static const UBOOL bExact = std::getenv("EDAY_EXACT_SLERP") != nullptr;
    if (cosine < 0.9999f && !bExact)
        FastSlerpWeights(cosine, alpha, weightA, weightB);
    else
#endif
    if (cosine < 0.9999f)
        SlerpWeights(static_cast<FLOAT>(std::acos(static_cast<DOUBLE>(cosine))), alpha, weightA, weightB);
    if (rawCosine < 0.f)
        weightB = -weightB;
    return a * weightA + b * weightB;
}

// -1 to 1. NaN gives 1, as on the console.
static FLOAT ClampCosine(FLOAT f) { return f < -1.f ? -1.f : f < 1.f ? f : 1.f; }

FQuat SlerpQuatFullPath(const FQuat& a, const FQuat& b, FLOAT alpha)
{
    const FLOAT angle = static_cast<FLOAT>(std::acos(static_cast<DOUBLE>(ClampCosine(Dot(a, b)))));
    if (std::fabs(angle) < KINDA_SMALL_NUMBER)
        return a;
    FLOAT weightA, weightB;
    SlerpWeights(angle, alpha, weightA, weightB);
    return a * weightA + b * weightB;
}

UBOOL GetDotDistance(FVector2D& dotDist, const FVector& direction, const FVector& axisX, const FVector& axisY, const FVector& axisZ)
{
    const FVector normal = SafeNormal(direction);
    const FLOAT up = Dot(normal, axisZ);
    const FVector flat = normal - axisZ * up;
    const FLOAT side = Dot(axisY, flat) < 0.f ? -1.f : 1.f;
    const FLOAT forward = Dot(axisX, flat);
    dotDist.X = std::fabs(forward) * side;
    dotDist.Y = up;
    return !(forward < 0.f);
}

void GetAngularFromDotDist(FVector2D& angularDist, FVector2D& dotDist)
{
    const FLOAT side = dotDist.X < 0.f ? -1.f : 1.f;
    dotDist.X = std::fabs(dotDist.X);
    angularDist.X = static_cast<FLOAT>(std::acos(static_cast<DOUBLE>(ClampCosine(dotDist.X)))) * side;
    angularDist.Y = static_cast<FLOAT>(std::asin(static_cast<DOUBLE>(ClampCosine(dotDist.Y))));
}

// 8238a1d8
FRotator VectorRotation(const FVector& v)
{
    const auto units = [](FLOAT radians) {
        const FLOAT angle = static_cast<FLOAT>(static_cast<double>(radians * 65535.f) * 0.15915494309189535);
        return appTrunc(floorf(angle + 0.5f));
    };
    return MakeRotator(units(static_cast<FLOAT>(atan2(v.Z, sqrtf(v.Y * v.Y + v.X * v.X)))), units(static_cast<FLOAT>(atan2(v.Y, v.X))), 0);
}
