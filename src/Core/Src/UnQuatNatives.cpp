// natives of the script quaternion and aiming functions.
#include "UnMath.h"
#include "UnScript.h"

// 8230bad0
void UObject::execGetDotDistance(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector2D, OutDotDist);
    P_GET_STRUCT(FVector, Direction);
    P_GET_STRUCT(FVector, AxisX);
    P_GET_STRUCT(FVector, AxisY);
    P_GET_STRUCT(FVector, AxisZ);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetDotDistance(*OutDotDist, Direction, AxisX, AxisY, AxisZ);
}

// 8230bc70
void UObject::execGetAngularDistance(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector2D, OutAngularDist);
    P_GET_STRUCT(FVector, Direction);
    P_GET_STRUCT(FVector, AxisX);
    P_GET_STRUCT(FVector, AxisY);
    P_GET_STRUCT(FVector, AxisZ);
    P_FINISH;
    FVector2D DotDist;
    const UBOOL bInFront = GetDotDistance(DotDist, Direction, AxisX, AxisY, AxisZ);
    GetAngularFromDotDist(*OutAngularDist, DotDist);
    *static_cast<UBOOL*>(Result) = bInFront;
}

// 8230be20
void UObject::execGetAngularFromDotDist(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector2D, OutAngDist);
    P_GET_STRUCT(FVector2D, DotDist);
    P_FINISH;
    GetAngularFromDotDist(*OutAngDist, DotDist);
}

// 8230f7c0
void UObject::execOrthoRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, X);
    P_GET_STRUCT(FVector, Y);
    P_GET_STRUCT(FVector, Z);
    P_FINISH;
    FMatrix M = {};
    static_cast<FVector&>(M.XPlane) = X;
    static_cast<FVector&>(M.YPlane) = Y;
    static_cast<FVector&>(M.ZPlane) = Z;
    M.WPlane.W = 1.f;
    *static_cast<FRotator*>(Result) = MatrixRotator(M);
}

// 823100d8
void UObject::execQuatProduct(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FQuat, A);
    P_GET_STRUCT(FQuat, B);
    P_FINISH;
    *static_cast<FQuat*>(Result) = A * B;
}

// 82310220
void UObject::execQuatDot(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FQuat, A);
    P_GET_STRUCT(FQuat, B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = Dot(A, B);
}

// 82310308
void UObject::execQuatInvert(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FQuat, A);
    P_FINISH;
    *static_cast<FQuat*>(Result) = MakeQuat(-A.X, -A.Y, -A.Z, A.W);
}

// 823103e0
void UObject::execQuatRotateVector(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FQuat, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FVector*>(Result) = RotateVector(A, B);
}

// 823104c8
void UObject::execQuatFindBetween(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, A);
    P_GET_STRUCT(FVector, B);
    P_FINISH;
    *static_cast<FQuat*>(Result) = QuatFindBetween(A, B);
}

// 823106e8
void UObject::execQuatFromAxisAndAngle(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, Axis);
    P_GET_FLOAT(Angle);
    P_FINISH;
    *static_cast<FQuat*>(Result) = QuatFromAxisAndAngle(Axis, Angle);
}

// 823108b8
void UObject::execQuatFromRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, A);
    P_FINISH;
    *static_cast<FQuat*>(Result) = MatrixQuat(MakeRotationMatrix(A));
}

// 82310988
void UObject::execQuatToRotator(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FQuat, A);
    P_FINISH;
    *static_cast<FRotator*>(Result) = MatrixRotator(MakeQuatMatrix(A, MakeVector(0.f, 0.f, 0.f)));
}

// 82310a58
void UObject::execQuatSlerp(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FQuat, A);
    P_GET_STRUCT(FQuat, B);
    P_GET_FLOAT(Alpha);
    P_GET_UBOOL_OPTX(bShortestPath, 1);
    P_FINISH;
    *static_cast<FQuat*>(Result) = bShortestPath ? SlerpQuat(A, B, Alpha) : SlerpQuatFullPath(A, B, Alpha);
}

// 82310c08
void UObject::execAdd_QuatQuat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FQuat, A);
    P_GET_STRUCT(FQuat, B);
    P_FINISH;
    *static_cast<FQuat*>(Result) = A + B;
}

// 82310d20
void UObject::execSubtract_QuatQuat(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FQuat, A);
    P_GET_STRUCT(FQuat, B);
    P_FINISH;
    *static_cast<FQuat*>(Result) = A - B;
}
