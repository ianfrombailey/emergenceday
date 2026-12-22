// natives of the script string, name and object comparison functions.
#include "UnScript.h"

// 82310f20
void UObject::execConcat_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_STR(B);
    P_FINISH;
    *static_cast<FString*>(Result) = A + *B;
}

// 823110a8
void UObject::execAt_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_STR(B);
    P_FINISH;
    *static_cast<FString*>(Result) = A + TEXT(" ") + *B;
}

// 82311270
void UObject::execLess_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_STR(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = appStrcmp(*A, *B) < 0;
}

// 823113d8
void UObject::execGreater_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_STR(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = appStrcmp(*A, *B) > 0;
}

// 82311548
void UObject::execLessEqual_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_STR(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = appStrcmp(*A, *B) <= 0;
}

// 823116b8
void UObject::execGreaterEqual_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_STR(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = appStrcmp(*A, *B) >= 0;
}

// 82311828
void UObject::execEqualEqual_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_STR(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = appStrcmp(*A, *B) == 0;
}

// 82311990
void UObject::execNotEqual_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_STR(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = appStrcmp(*A, *B) != 0;
}

// 82311af8
void UObject::execComplementEqual_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_STR(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = appStricmp(*A, *B) == 0;
}

// 82311c60
void UObject::execConcatEqual_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR_REF(A);
    P_GET_STR(B);
    P_FINISH;
    *A += *B;
    *static_cast<FString*>(Result) = *A;
}

// 82311e00
void UObject::execAtEqual_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR_REF(A);
    P_GET_STR(B);
    P_FINISH;
    *A += TEXT(" ");
    *A += *B;
    *static_cast<FString*>(Result) = *A;
}

// 82311fb0
void UObject::execSubtractEqual_StrStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR_REF(A);
    P_GET_STR(B);
    P_FINISH;
    FString Remaining;
    for (INT Index = A->InStr(*B); Index != -1; Index = A->InStr(*B)) {
        Remaining += *A->Left(Index);
        *A = A->Mid(Index + B.Len());
    }
    Remaining += **A;
    *A = Remaining;
    *static_cast<FString*>(Result) = Remaining;
}

// 82312420
void UObject::execLen(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(S);
    P_FINISH;
    *static_cast<INT*>(Result) = S.Len();
}

// 82312500
void UObject::execInStr(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(S);
    P_GET_STR(T);
    P_FINISH;
    *static_cast<INT*>(Result) = S.InStr(*T);
}

// 82312690
void UObject::execMid(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(S);
    P_GET_INT(I);
    P_GET_INT_OPTX(J, INT32_MAX);
    P_FINISH;
    *static_cast<FString*>(Result) = S.Mid(I, J);
}

// 82312818
void UObject::execLeft(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_INT(N);
    P_FINISH;
    *static_cast<FString*>(Result) = A.Left(N);
}

// 82312958
void UObject::execRight(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_GET_INT(N);
    P_FINISH;
    *static_cast<FString*>(Result) = A.Right(N);
}

// 82312a98
void UObject::execCaps(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_FINISH;
    *static_cast<FString*>(Result) = A.Caps();
}

// 82312ba0
void UObject::execLocs(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(A);
    P_FINISH;
    *static_cast<FString*>(Result) = A.Locs();
}

// 82312ca8
void UObject::execChr(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(I);
    P_FINISH;
    const TCHAR Text[2] = {static_cast<TCHAR>(I), 0};
    *static_cast<FString*>(Result) = Text;
}

// 82312d50
void UObject::execAsc(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(S);
    P_FINISH;
    *static_cast<INT*>(Result) = **S;
}

// 82312e38
void UObject::execRepl(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(Src);
    P_GET_STR(Match);
    P_GET_STR(With);
    P_GET_UBOOL_OPTX(bCaseSensitive, 0);
    P_FINISH;
    FString Replaced;
    for (INT Index = Src.InStr(*Match, 0, !bCaseSensitive); Index != -1; Index = Src.InStr(*Match, 0, !bCaseSensitive)) {
        Replaced += *(Src.Left(Index) + *With);
        Src = Src.Mid(Index + Match.Len());
    }
    Replaced += *Src;
    *static_cast<FString*>(Result) = Replaced;
}

// 82313690
void UObject::execEqualEqual_NameName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(A);
    P_GET_NAME(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A == B;
}

// 82313790
void UObject::execNotEqual_NameName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(A);
    P_GET_NAME(B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A != B;
}

// 82313890
void UObject::execEqualEqual_ObjectObject(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UObject, A);
    P_GET_OBJECT(UObject, B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = A == B;
}

// 82313968
void UObject::execEqualEqual_InterfaceInterface(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FScriptInterface, A);
    P_GET_STRUCT(FScriptInterface, B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = (A.Object ? A.Interface : nullptr) == (B.Object ? B.Interface : nullptr) && A.Object == B.Object;
}

// 82313a80
void UObject::execNotEqual_InterfaceInterface(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FScriptInterface, A);
    P_GET_STRUCT(FScriptInterface, B);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = !((A.Object ? A.Interface : nullptr) == (B.Object ? B.Interface : nullptr) && A.Object == B.Object);
}

// 82313b98
void UObject::execLogInternal(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(S);
    P_GET_NAME_OPTX(Tag, FName(NAME_ScriptLog));
    P_FINISH;
    // this build does not log from script
}

// 82313ca0
void UObject::execWarnInternal(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(S);
    P_FINISH;
    Stack.Logf(TEXT("%s"), *S);
}
