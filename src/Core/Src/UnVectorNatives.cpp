// natives of the script vector and rotator functions.
#include "UnMath.h"
#include "UnScript.h"

#include <cstdlib>

// 8230b918
void UObject::execPointDistToLine(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, Point);
    P_GET_STRUCT(FVector, Line);
    P_GET_STRUCT(FVector, Origin);
    P_GET_STRUCT_OPTX_REF(FVector, OutClosestPoint);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = PointDistToLine(Point, Line, Origin, *OutClosestPoint);
}

// 8230c5a8
void UObject::execSubtract_PreVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_FINISH;
    *static_cast<FVector*>(Result) = -A;
}

// 8230c670
void UObject::execMultiply_VectorFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FVector*>(Result) = A * B;
}

// 8230c770
void UObject::execMultiply_FloatVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = B * A;
}

// 8230c870
void UObject::execMultiply_VectorVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = A * B;
}

// 8230c970
void UObject::execDivide_VectorFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_FLOAT(B);
    P_FINISH;
    if (B == 0.f)
        Stack.Logf(NAME_ScriptWarning, TEXT("Divide by zero"));
    *static_cast<FVector*>(Result) = A / B;
}

// 8230caa8
void UObject::execAdd_VectorVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = A + B;
}

// 8230cba8
void UObject::execSubtract_VectorVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = A - B;
}

// 8230cca8
void UObject::execLessLess_VectorRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FRotator, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = InverseTransformNormal(MakeRotationMatrix(B), A);
}

// 8230ce18
void UObject::execGreaterGreater_VectorRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FRotator, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = TransformNormal(MakeRotationMatrix(B), A);
}

// 8230cf80
void UObject::execEqualEqual_VectorVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A == B;
}

// 8230d070
void UObject::execNotEqual_VectorVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A != B;
}

// 8230d160
void UObject::execDot_VectorVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = Dot(A, B);
}

// 8230d240
void UObject::execCross_VectorVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = Cross(A, B);
}

// 8230d348
void UObject::execMultiplyEqual_VectorFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector, A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FVector*>(Result) = *A = *A * B;
}

// 8230d490
void UObject::execMultiplyEqual_VectorVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = *A = *A * B;
}

// 8230d5d0
void UObject::execDivideEqual_VectorFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector, A);
    P_GET_FLOAT(B);
    P_FINISH;
    if (B == 0.f)
        Stack.Logf(NAME_ScriptWarning, TEXT("Divide by zero"));
    *static_cast<FVector*>(Result) = *A = *A / B;
}

// 8230d748
void UObject::execAddEqual_VectorVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = *A = *A + B;
}

// 8230d888
void UObject::execSubtractEqual_VectorVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = *A = *A - B;
}

// 8230d9c8
void UObject::execVSize(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = std::sqrt(Dot(A, A));
}

// 8230da70
void UObject::execVSize2D(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = std::sqrt(A.X * A.X + A.Y * A.Y);
}

// 8230db10
void UObject::execVSizeSq(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = Dot(A, A);
}

// 8230dbb8
void UObject::execVSizeSq2D(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = A.X * A.X + A.Y * A.Y;
}

// 8230dc58
void UObject::execNormal(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_FINISH;
    *static_cast<FVector*>(Result) = SafeNormal(A);
}

// 8230dd90
void UObject::execVLerp(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_GET_FLOAT(Alpha);
    P_FINISH;
    *static_cast<FVector*>(Result) = A + (B - A) * Alpha;
}

// 8230dee0
void UObject::execVSmerp(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_GET_FLOAT(Alpha);
    P_FINISH;
    *static_cast<FVector*>(Result) = A + (B - A) * (Alpha * Alpha * (3.f - 2.f * Alpha));
}

// 8230e050
void UObject::execVInterpTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, Current);
    P_GET_STRUCT(FVector, Target);
    P_GET_FLOAT(DeltaTime);
    P_GET_FLOAT(InterpSpeed);
    P_FINISH;
    *static_cast<FVector*>(Result) = VInterpTo(Current, Target, DeltaTime, InterpSpeed);
}

// 8230e1a8
void UObject::execVRand(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FVector*>(Result) = VRand();
}

// 8230e230
void UObject::execRotRand(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bRoll, 0);
    P_FINISH;
    // the console draws yaw first, then pitch, then roll
    const INT Yaw = (appRand() << 1) & 0xffff;
    const INT Pitch = (appRand() << 1) & 0xffff;
    const INT Roll = bRoll ? (appRand() << 1) & 0xffff : 0;
    *static_cast<FRotator*>(Result) = MakeRotator(Pitch, Yaw, Roll);
}

// 8230e338
void UObject::execMirrorVectorByNormal(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, InVect);
    P_GET_STRUCT(FVector, InNormal);
    P_FINISH;
    const FVector Normal = SafeNormal(InNormal);
    *static_cast<FVector*>(Result) = InVect - Normal * 2.f * Dot(InVect, Normal);
}

// 8230e4e8
void UObject::execProjectOnTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, X);
    P_GET_STRUCT(FVector, Y);
    P_FINISH;
    *static_cast<FVector*>(Result) = Y * (Dot(X, Y) / Dot(Y, Y));
}

// 8230e600
void UObject::execIsZero(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A.X == 0.f && A.Y == 0.f && A.Z == 0.f;
}

// 8230e6c0
void UObject::execEqualEqual_RotatorRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_GET_STRUCT(FRotator, B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A == B;
}

// 8230e7c8
void UObject::execNotEqual_RotatorRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_GET_STRUCT(FRotator, B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = !(A == B);
}

// 8230e8d0
void UObject::execMultiply_RotatorFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FRotator*>(Result) = A * B;
}

// 8230e9c8
void UObject::execMultiply_FloatRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_STRUCT(FRotator, B);
    P_FINISH;
    *static_cast<FRotator*>(Result) = B * A;
}

// 8230eab8
void UObject::execDivide_RotatorFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_GET_FLOAT(B);
    P_FINISH;
    if (B == 0.f)
        Stack.Logf(NAME_ScriptWarning, TEXT("Divide by zero"));
    *static_cast<FRotator*>(Result) = A * (1.f / B);
}

// 8230ebe0
void UObject::execMultiplyEqual_RotatorFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FRotator, A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FRotator*>(Result) = *A = *A * B;
}

// 8230ed20
void UObject::execDivideEqual_RotatorFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FRotator, A);
    P_GET_FLOAT(B);
    P_FINISH;
    if (B == 0.f)
        Stack.Logf(NAME_ScriptWarning, TEXT("Divide by zero"));
    *static_cast<FRotator*>(Result) = *A = *A * (1.f / B);
}

// 8230ee90
void UObject::execAdd_RotatorRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_GET_STRUCT(FRotator, B);
    P_FINISH;
    *static_cast<FRotator*>(Result) = A + B;
}

// 8230ef80
void UObject::execSubtract_RotatorRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_GET_STRUCT(FRotator, B);
    P_FINISH;
    *static_cast<FRotator*>(Result) = A - B;
}

// 8230f070
void UObject::execAddEqual_RotatorRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FRotator, A);
    P_GET_STRUCT(FRotator, B);
    P_FINISH;
    *static_cast<FRotator*>(Result) = *A = *A + B;
}

// 8230f1a8
void UObject::execSubtractEqual_RotatorRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FRotator, A);
    P_GET_STRUCT(FRotator, B);
    P_FINISH;
    *static_cast<FRotator*>(Result) = *A = *A - B;
}

// 8230f2e0
void UObject::execGetAxes(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_GET_STRUCT_REF(FVector, X);
    P_GET_STRUCT_REF(FVector, Y);
    P_GET_STRUCT_REF(FVector, Z);
    P_FINISH;
    const FMatrix M = MakeRotationMatrix(A);
    *X = MakeVector(M.XPlane.X, M.XPlane.Y, M.XPlane.Z);
    *Y = MakeVector(M.YPlane.X, M.YPlane.Y, M.YPlane.Z);
    *Z = MakeVector(M.ZPlane.X, M.ZPlane.Y, M.ZPlane.Z);
}

// 8230f550
void UObject::execGetUnAxes(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_GET_STRUCT_REF(FVector, X);
    P_GET_STRUCT_REF(FVector, Y);
    P_GET_STRUCT_REF(FVector, Z);
    P_FINISH;
    const FMatrix M = MakeRotationMatrix(A);
    *X = MakeVector(M.XPlane.X, M.YPlane.X, M.ZPlane.X);
    *Y = MakeVector(M.XPlane.Y, M.YPlane.Y, M.ZPlane.Y);
    *Z = MakeVector(M.XPlane.Z, M.YPlane.Z, M.ZPlane.Z);
}

// 8230f938
void UObject::execNormalize(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, Rot);
    P_FINISH;
    *static_cast<FRotator*>(Result) = Normalize(Rot);
}

// 8230f9f0
void UObject::execRLerp(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_GET_STRUCT(FRotator, B);
    P_GET_FLOAT(Alpha);
    P_GET_UBOOL_OPTX(bShortestPath, 0);
    P_FINISH;
    FRotator Delta = B - A;
    if (bShortestPath)
        Delta = Normalize(Delta);
    *static_cast<FRotator*>(Result) = A + Delta * Alpha;
}

// 8230fbc0
void UObject::execRSmerp(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_GET_STRUCT(FRotator, B);
    P_GET_FLOAT(Alpha);
    P_GET_UBOOL_OPTX(bShortestPath, 0);
    P_FINISH;
    FRotator Delta = B - A;
    if (bShortestPath)
        Delta = Normalize(Delta);
    *static_cast<FRotator*>(Result) = A + Delta * (Alpha * Alpha * (3.f - 2.f * Alpha));
}

// 8230fdb0
void UObject::execRInterpTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, Current);
    P_GET_STRUCT(FRotator, Target);
    P_GET_FLOAT(DeltaTime);
    P_GET_FLOAT(InterpSpeed);
    P_FINISH;
    *static_cast<FRotator*>(Result) = RInterpTo(Current, Target, DeltaTime, InterpSpeed);
}

// 8230ff18
void UObject::execNormalizeRotAxis(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(Angle);
    P_FINISH;
    *static_cast<INT*>(Result) = NormalizeAxis(Angle);
}

// 8230ffb8
void UObject::execClockwiseFrom_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    A &= 0xffff;
    B &= 0xffff;
    *static_cast<UBOOL*>(Result) = std::abs(A - B) > 32768 ? A < B : A > B;
}
