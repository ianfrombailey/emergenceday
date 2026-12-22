// natives of the script operators and math functions.
#include "UnMath.h"
#include "UnScript.h"

#include <cmath>

namespace {

// the console's shifts use six bits of the count, so 32 to 63 shift everything out
DWORD ShiftLeft(DWORD value, INT count) { return (count & 0x20) ? 0 : value << (count & 0x1f); }
DWORD ShiftRight(DWORD value, INT count) { return (count & 0x20) ? 0 : value >> (count & 0x1f); }
INT ShiftRightSigned(INT value, INT count) { return value >> ((count & 0x20) ? 31 : count & 0x1f); }

}

// 82299000
void UObject::execScriptTrace(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
}

// 82306eb0
void UObject::execNot_PreBool(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(A);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = !A;
}

// 82306f68
void UObject::execEqualEqual_BoolBool(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(A);
    P_GET_UBOOL(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A == B;
}

// 82307078
void UObject::execNotEqual_BoolBool(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(A);
    P_GET_UBOOL(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A != B;
}

// 82307190
void UObject::execAndAnd_BoolBool(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(A);
    P_GET_SKIP_OFFSET(W);
    if (A) {
        P_GET_UBOOL(B);
        *static_cast<UBOOL*>(Result) = A && B;
        Stack.Code++;
    } else {
        *static_cast<UBOOL*>(Result) = 0;
        Stack.Code += W;
    }
}

// 82307298
void UObject::execXorXor_BoolBool(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(A);
    P_GET_UBOOL(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A ^ B;
}

// 823073a0
void UObject::execOrOr_BoolBool(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(A);
    P_GET_SKIP_OFFSET(W);
    if (!A) {
        P_GET_UBOOL(B);
        *static_cast<UBOOL*>(Result) = A || B;
        Stack.Code++;
    } else {
        *static_cast<UBOOL*>(Result) = 1;
        Stack.Code += W;
    }
}

// 823074b0
void UObject::execMultiplyEqual_ByteByte(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE_REF(A);
    P_GET_BYTE(B);
    P_FINISH;
    *static_cast<BYTE*>(Result) = *A = static_cast<BYTE>(*A * B);
}

// 823075d0
void UObject::execDivideEqual_ByteByte(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE_REF(A);
    P_GET_BYTE(B);
    P_FINISH;
    *static_cast<BYTE*>(Result) = B ? *A = static_cast<BYTE>(*A / B) : 0;
}

// 82307720
void UObject::execAddEqual_ByteByte(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE_REF(A);
    P_GET_BYTE(B);
    P_FINISH;
    *static_cast<BYTE*>(Result) = *A = static_cast<BYTE>(*A + B);
}

// 82307840
void UObject::execSubtractEqual_ByteByte(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE_REF(A);
    P_GET_BYTE(B);
    P_FINISH;
    *static_cast<BYTE*>(Result) = *A = static_cast<BYTE>(*A - B);
}

// 82307960
void UObject::execAddAdd_PreByte(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE_REF(A);
    P_FINISH;
    *static_cast<BYTE*>(Result) = ++*A;
}

// 82307a50
void UObject::execSubtractSubtract_PreByte(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE_REF(A);
    P_FINISH;
    *static_cast<BYTE*>(Result) = --*A;
}

// 82307b40
void UObject::execAddAdd_Byte(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE_REF(A);
    P_FINISH;
    *static_cast<BYTE*>(Result) = (*A)++;
}

// 82307c30
void UObject::execSubtractSubtract_Byte(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE_REF(A);
    P_FINISH;
    *static_cast<BYTE*>(Result) = (*A)--;
}

// 82307d20
void UObject::execComplement_PreInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_FINISH;
    *static_cast<INT*>(Result) = ~A;
}

// 82307dc0
void UObject::execGreaterGreaterGreater_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = static_cast<INT>(ShiftRight(static_cast<DWORD>(A), B));
}

// 82307e90
void UObject::execSubtract_PreInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_FINISH;
    *static_cast<INT*>(Result) = WrapInt(-static_cast<s64>(A));
}

// 82307f30
void UObject::execMultiply_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = WrapInt(static_cast<s64>(A) * B);
}

// 82308000
void UObject::execDivide_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    if (B == 0)
        Stack.Logf(NAME_ScriptWarning, TEXT("Divide by zero"));
    *static_cast<INT*>(Result) = B ? WrapInt(static_cast<s64>(A) / B) : 0;
}

// 82308118
void UObject::execAdd_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = WrapInt(static_cast<s64>(A) + B);
}

// 823081e8
void UObject::execSubtract_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = WrapInt(static_cast<s64>(A) - B);
}

// 823082b8
void UObject::execLessLess_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = static_cast<INT>(ShiftLeft(static_cast<DWORD>(A), B));
}

// 82308388
void UObject::execGreaterGreater_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = ShiftRightSigned(A, B);
}

// 823087f8
void UObject::execNotEqual_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A != B;
}

// 82313890
void UObject::execEqualEqual_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A == B;
}

// 82308458
void UObject::execLess_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A < B;
}

// 82308540
void UObject::execGreater_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A > B;
}

// 82308628
void UObject::execLessEqual_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A <= B;
}

// 82308710
void UObject::execGreaterEqual_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A >= B;
}

// 823087f8
void UObject::execNotEqual_ObjectObject(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UObject, A);
    P_GET_OBJECT(UObject, B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A != B;
}

// 823088d8
void UObject::execAnd_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = A & B;
}

// 823089a8
void UObject::execXor_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = A ^ B;
}

// 82308a78
void UObject::execOr_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = A | B;
}

// 82308b48
void UObject::execMultiplyEqual_IntFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT_REF(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = *A = appTrunc(static_cast<FLOAT>(*A) * B);
}

// 82308c90
void UObject::execDivideEqual_IntFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT_REF(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = *A = appTrunc(B != 0.f ? static_cast<FLOAT>(*A) / B : 0.f);
}

// 82308de8
void UObject::execAddEqual_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT_REF(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = *A = WrapInt(static_cast<s64>(*A) + B);
}

// 82308f08
void UObject::execSubtractEqual_IntInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT_REF(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = *A = WrapInt(static_cast<s64>(*A) - B);
}

// 82309028
void UObject::execAddAdd_PreInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT_REF(A);
    P_FINISH;
    *static_cast<INT*>(Result) = *A = WrapInt(static_cast<s64>(*A) + 1);
}

// 82309110
void UObject::execSubtractSubtract_PreInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT_REF(A);
    P_FINISH;
    *static_cast<INT*>(Result) = *A = WrapInt(static_cast<s64>(*A) - 1);
}

// 823091f8
void UObject::execAddAdd_Int(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT_REF(A);
    P_FINISH;
    *static_cast<INT*>(Result) = *A;
    *A = WrapInt(static_cast<s64>(*A) + 1);
}

// 823092e8
void UObject::execSubtractSubtract_Int(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT_REF(A);
    P_FINISH;
    *static_cast<INT*>(Result) = *A;
    *A = WrapInt(static_cast<s64>(*A) - 1);
}

// 823093d8
void UObject::execRand(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(Max);
    P_FINISH;
    *static_cast<INT*>(Result) = Max > 0 ? appRand() % Max : 0;
}

// 823094b0
void UObject::execMin(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = A > B ? B : A;
}

// 82309590
void UObject::execMax(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = A < B ? B : A;
}

// 82309670
void UObject::execClamp(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(V);
    P_GET_INT(A);
    P_GET_INT(B);
    P_FINISH;
    *static_cast<INT*>(Result) = V < A ? A : V < B ? V : B;
}

// 82309790
void UObject::execSubtract_PreFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = -A;
}

// 82309830
void UObject::execMultiplyMultiply_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(std::pow(static_cast<DOUBLE>(A), static_cast<DOUBLE>(B)));
}

// 82309910
void UObject::execMultiply_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = A * B;
}

// 823099f0
void UObject::execDivide_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    if (B == 0.f)
        Stack.Logf(NAME_ScriptWarning, TEXT("Divide by zero"));
    *static_cast<FLOAT*>(Result) = A / B;
}

// 82309b08
void UObject::execPercent_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    if (B == 0.f)
        Stack.Logf(NAME_ScriptWarning, TEXT("Modulo by zero"));
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(std::fmod(static_cast<DOUBLE>(A), static_cast<DOUBLE>(B)));
}

// 82309c08
void UObject::execAdd_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = A + B;
}

// 82309ce8
void UObject::execSubtract_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = A - B;
}

// 82309dc8
void UObject::execLess_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A < B;
}

// 82309eb0
void UObject::execGreater_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A > B;
}

// 82309f98
void UObject::execLessEqual_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    // true for NaN, as on the console
    *static_cast<UBOOL*>(Result) = !(A > B);
}

// 8230a080
void UObject::execGreaterEqual_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    // true for NaN, as on the console
    *static_cast<UBOOL*>(Result) = !(A < B);
}

// 8230a168
void UObject::execEqualEqual_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A == B;
}

// 8230a250
void UObject::execNotEqual_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A != B;
}

// 8230a338
void UObject::execComplementEqual_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = std::fabs(A - B) < 1e-4;
}

// 8230a430
void UObject::execMultiplyEqual_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT_REF(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = *A *= B;
}

// 8230a558
void UObject::execDivideEqual_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT_REF(A);
    P_GET_FLOAT(B);
    P_FINISH;
    if (B == 0.f)
        Stack.Logf(NAME_ScriptWarning, TEXT("Divide by zero"));
    *static_cast<FLOAT*>(Result) = *A /= B;
}

// 8230a6a0
void UObject::execAddEqual_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT_REF(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = *A += B;
}

// 8230a7c8
void UObject::execSubtractEqual_FloatFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT_REF(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = *A -= B;
}

// 8230a8f0
void UObject::execAbs(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = std::fabs(A);
}

// 8230a990
void UObject::execSin(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(std::sin(static_cast<DOUBLE>(A)));
}

// 8230aa38
void UObject::execAsin(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(std::asin(static_cast<DOUBLE>(A)));
}

// 8230aae0
void UObject::execCos(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(std::cos(static_cast<DOUBLE>(A)));
}

// 8230ab88
void UObject::execAcos(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(std::acos(static_cast<DOUBLE>(A)));
}

// 8230ac30
void UObject::execTan(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(std::tan(static_cast<DOUBLE>(A)));
}

// 8230acd8
void UObject::execAtan(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(std::atan2(static_cast<DOUBLE>(A), static_cast<DOUBLE>(B)));
}

// 8230adb8
void UObject::execExp(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(std::exp(static_cast<DOUBLE>(A)));
}

// 8230ae60
void UObject::execLoge(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(std::log(static_cast<DOUBLE>(A)));
}

// 8230af08
void UObject::execSqrt(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    FLOAT root = 0.f;
    if (A > 0.f)
        root = std::sqrt(A);
    else if (A < 0.f)
        Stack.Logf(NAME_ScriptWarning, TEXT("Attempt to take Sqrt() of negative number - returning 0."));
    *static_cast<FLOAT*>(Result) = root;
}

// 8230afe8
void UObject::execSquare(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = A * A;
}

// 8230b088
void UObject::execFRand(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(appRand()) * (1.f / 32767.f);
}

// 8230b118
void UObject::execFMin(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = A - B >= 0.f ? B : A;
}

// 8230b1f8
void UObject::execFMax(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = A - B >= 0.f ? A : B;
}

// 8230b2d8
void UObject::execFClamp(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(V);
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_FINISH;
    // NaN gives the upper bound
    *static_cast<FLOAT*>(Result) = V < A ? A : V < B ? V : B;
}

// 8230b408
void UObject::execLerp(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(A);
    P_GET_FLOAT(B);
    P_GET_FLOAT(Alpha);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = (B - A) * Alpha + A;
}

// 8230b520
void UObject::execFCubicInterp(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(P0);
    P_GET_FLOAT(T0);
    P_GET_FLOAT(P1);
    P_GET_FLOAT(T1);
    P_GET_FLOAT(A);
    P_FINISH;
    const FLOAT A2 = A * A;
    const FLOAT A3 = A2 * A;
    *static_cast<FLOAT*>(Result) = (2.f * A3 - 3.f * A2 + 1.f) * P0 + (A3 - 2.f * A2 + A) * T0 + (-2.f * A3 + 3.f * A2) * P1
        + (A3 - A2) * T1;
}

// 8230b6e8
void UObject::execFInterpTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(Current);
    P_GET_FLOAT(Target);
    P_GET_FLOAT(DeltaTime);
    P_GET_FLOAT(InterpSpeed);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = FInterpTo(Current, Target, DeltaTime, InterpSpeed);
}
