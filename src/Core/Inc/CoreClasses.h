// script structs and native classes of Core. written by tools/gen_classes.py, do not edit.
#pragma once

#include "ScriptTypes.h"

class UClass;
class UCommandlet;
class UComponent;
class UDistributionFloat;
class UDistributionVector;
class UHelpCommandlet;
class UInterface;
class UObject;
class UProperty;
class USubsystem;

struct FThreadSafeCounter
{
    INT Value;
};

struct FDynamicMap_Mirror
{
    void* Hash;
    INT HashSize;
    INT Count;
    TArray<INT> Pairs;
    void* FreePairs;
};

struct FMap_Mirror
{
    void* Pairs;
    INT PairNum;
    INT PairMax;
    void* Hash;
    INT HashNum;
};

struct FMultiMap_Mirror
{
    void* Pairs;
    INT PairNum;
    INT PairMax;
    void* Hash;
    INT HashNum;
};

struct FUntypedBulkData_Mirror
{
    void* VfTable;
    INT BulkDataFlags;
    INT ElementCount;
    INT BulkDataOffsetInFile;
    INT BulkDataSizeOnDisk;
    INT SavedBulkDataFlags;
    INT SavedElementCount;
    INT SavedBulkDataOffsetInFile;
    INT SavedBulkDataSizeOnDisk;
    void* BulkData;
    INT LockStatus;
    void* AttachedAr;
};

struct FIndirectArray_Mirror
{
    void* Data;
    INT ArrayNum;
    INT ArrayMax;
};

struct FGuid
{
    INT A;
    INT B;
    INT C;
    INT D;
};

struct FVector
{
    FLOAT X;
    FLOAT Y;
    FLOAT Z;
};

struct FVector2D
{
    FLOAT X;
    FLOAT Y;
};

struct FTwoVectors
{
    FVector v1;
    FVector v2;
};

struct FPlane : FVector
{
    FLOAT W;
};

struct FRotator
{
    INT Pitch;
    INT Yaw;
    INT Roll;
};

struct FQuat
{
    FLOAT X;
    FLOAT Y;
    FLOAT Z;
    FLOAT W;
};

struct FIntPoint
{
    INT X;
    INT Y;
};

struct FTPOV
{
    FVector Location;
    FRotator Rotation;
    FLOAT FOV;
};

struct FColor
{
    BYTE B;
    BYTE G;
    BYTE R;
    BYTE A;
};

struct FLinearColor
{
    FLOAT R;
    FLOAT G;
    FLOAT B;
    FLOAT A;
};

struct FBox
{
    FVector Min;
    FVector Max;
    BYTE IsValid;
};

struct FBoxSphereBounds
{
    FVector Origin;
    FVector BoxExtent;
    FLOAT SphereRadius;
};

struct alignas(16) FMatrix
{
    FPlane XPlane;
    FPlane YPlane;
    FPlane ZPlane;
    FPlane WPlane;
};

struct FCylinder
{
    FLOAT Radius;
    FLOAT Height;
};

struct FInterpCurvePointFloat
{
    FLOAT InVal;
    FLOAT OutVal;
    FLOAT ArriveTangent;
    FLOAT LeaveTangent;
    BYTE InterpMode;
};

struct FInterpCurveFloat
{
    TArray<FInterpCurvePointFloat> Points;
};

struct FInterpCurvePointVector2D
{
    FLOAT InVal;
    FVector2D OutVal;
    FVector2D ArriveTangent;
    FVector2D LeaveTangent;
    BYTE InterpMode;
};

struct FInterpCurveVector2D
{
    TArray<FInterpCurvePointVector2D> Points;
};

struct FInterpCurvePointVector
{
    FLOAT InVal;
    FVector OutVal;
    FVector ArriveTangent;
    FVector LeaveTangent;
    BYTE InterpMode;
};

struct FInterpCurveVector
{
    TArray<FInterpCurvePointVector> Points;
};

struct FInterpCurvePointTwoVectors
{
    FLOAT InVal;
    FTwoVectors OutVal;
    FTwoVectors ArriveTangent;
    FTwoVectors LeaveTangent;
    BYTE InterpMode;
};

struct FInterpCurveTwoVectors
{
    TArray<FInterpCurvePointTwoVectors> Points;
};

struct FInterpCurvePointQuat
{
    FLOAT InVal;
    FQuat OutVal;
    FQuat ArriveTangent;
    FQuat LeaveTangent;
    BYTE InterpMode;
};

struct FInterpCurveQuat
{
    TArray<FInterpCurvePointQuat> Points;
};

struct FRawDistribution
{
    BYTE Type;
    BYTE Op;
    BYTE LookupTableNumElements;
    BYTE LookupTableElementSize;
    TArray<FLOAT> LookupTable;
    FLOAT LookupTableTimeScale;
    FLOAT LookupTableStartTime;
};

struct FRawDistributionFloat : FRawDistribution
{
    class UDistributionFloat* Distribution;
};

struct FRawDistributionVector : FRawDistribution
{
    class UDistributionVector* Distribution;
};

class UObject
{
public:
    virtual ~UObject();
    // slot 0x74, empty in this build
    virtual void NetDirty(class UProperty* property) {}
    INT ObjectInternalInteger;
    QWORD ObjectFlags;
    void* HashNext;
    void* HashOuterNext;
    void* StateFrame;
    class UObject* Linker;
    void* LinkerIndex;
    INT NetIndex;
    class UObject* Outer;
    FName Name;
    class UClass* Class;
    class UObject* ObjectArchetype;

    void execIsPendingKill(FFrame& Stack, RESULT_DECL);
    void execGetAngularFromDotDist(FFrame& Stack, RESULT_DECL);
    void execGetAngularDistance(FFrame& Stack, RESULT_DECL);
    void execGetDotDistance(FFrame& Stack, RESULT_DECL);
    void execPointDistToLine(FFrame& Stack, RESULT_DECL);
    void execGetPerObjectConfigSections(FFrame& Stack, RESULT_DECL);
    void execStaticSaveConfig(FFrame& Stack, RESULT_DECL);
    void execSaveConfig(FFrame& Stack, RESULT_DECL);
    void execFindObject(FFrame& Stack, RESULT_DECL);
    void execDynamicLoadObject(FFrame& Stack, RESULT_DECL);
    void execGetEnum(FFrame& Stack, RESULT_DECL);
    void execSetPropertyText(FFrame& Stack, RESULT_DECL);
    void execGetPropertyText(FFrame& Stack, RESULT_DECL);
    void execDisable(FFrame& Stack, RESULT_DECL);
    void execEnable(FFrame& Stack, RESULT_DECL);
    void execDumpStateStack(FFrame& Stack, RESULT_DECL);
    void execPopState(FFrame& Stack, RESULT_DECL);
    void execPushState(FFrame& Stack, RESULT_DECL);
    void execGetStateName(FFrame& Stack, RESULT_DECL);
    void execIsChildState(FFrame& Stack, RESULT_DECL);
    void execIsInState(FFrame& Stack, RESULT_DECL);
    void execGotoState(FFrame& Stack, RESULT_DECL);
    void execIsUTracing(FFrame& Stack, RESULT_DECL);
    void execSetUTracing(FFrame& Stack, RESULT_DECL);
    void execGetFuncName(FFrame& Stack, RESULT_DECL);
    void execScriptTrace(FFrame& Stack, RESULT_DECL);
    void execLocalize(FFrame& Stack, RESULT_DECL);
    void execWarnInternal(FFrame& Stack, RESULT_DECL);
    void execLogInternal(FFrame& Stack, RESULT_DECL);
    void execSubtract_QuatQuat(FFrame& Stack, RESULT_DECL);
    void execAdd_QuatQuat(FFrame& Stack, RESULT_DECL);
    void execQuatSlerp(FFrame& Stack, RESULT_DECL);
    void execQuatToRotator(FFrame& Stack, RESULT_DECL);
    void execQuatFromRotator(FFrame& Stack, RESULT_DECL);
    void execQuatFromAxisAndAngle(FFrame& Stack, RESULT_DECL);
    void execQuatFindBetween(FFrame& Stack, RESULT_DECL);
    void execQuatRotateVector(FFrame& Stack, RESULT_DECL);
    void execQuatInvert(FFrame& Stack, RESULT_DECL);
    void execQuatDot(FFrame& Stack, RESULT_DECL);
    void execQuatProduct(FFrame& Stack, RESULT_DECL);
    void execNotEqual_NameName(FFrame& Stack, RESULT_DECL);
    void execEqualEqual_NameName(FFrame& Stack, RESULT_DECL);
    void execIsA(FFrame& Stack, RESULT_DECL);
    void execClassIsChildOf(FFrame& Stack, RESULT_DECL);
    void execNotEqual_InterfaceInterface(FFrame& Stack, RESULT_DECL);
    void execEqualEqual_InterfaceInterface(FFrame& Stack, RESULT_DECL);
    void execNotEqual_ObjectObject(FFrame& Stack, RESULT_DECL);
    void execEqualEqual_ObjectObject(FFrame& Stack, RESULT_DECL);
    void execPathName(FFrame& Stack, RESULT_DECL);
    void execRepl(FFrame& Stack, RESULT_DECL);
    void execAsc(FFrame& Stack, RESULT_DECL);
    void execChr(FFrame& Stack, RESULT_DECL);
    void execLocs(FFrame& Stack, RESULT_DECL);
    void execCaps(FFrame& Stack, RESULT_DECL);
    void execRight(FFrame& Stack, RESULT_DECL);
    void execLeft(FFrame& Stack, RESULT_DECL);
    void execMid(FFrame& Stack, RESULT_DECL);
    void execInStr(FFrame& Stack, RESULT_DECL);
    void execLen(FFrame& Stack, RESULT_DECL);
    void execSubtractEqual_StrStr(FFrame& Stack, RESULT_DECL);
    void execAtEqual_StrStr(FFrame& Stack, RESULT_DECL);
    void execConcatEqual_StrStr(FFrame& Stack, RESULT_DECL);
    void execComplementEqual_StrStr(FFrame& Stack, RESULT_DECL);
    void execNotEqual_StrStr(FFrame& Stack, RESULT_DECL);
    void execEqualEqual_StrStr(FFrame& Stack, RESULT_DECL);
    void execGreaterEqual_StrStr(FFrame& Stack, RESULT_DECL);
    void execLessEqual_StrStr(FFrame& Stack, RESULT_DECL);
    void execGreater_StrStr(FFrame& Stack, RESULT_DECL);
    void execLess_StrStr(FFrame& Stack, RESULT_DECL);
    void execAt_StrStr(FFrame& Stack, RESULT_DECL);
    void execConcat_StrStr(FFrame& Stack, RESULT_DECL);
    void execNormalizeRotAxis(FFrame& Stack, RESULT_DECL);
    void execRInterpTo(FFrame& Stack, RESULT_DECL);
    void execRSmerp(FFrame& Stack, RESULT_DECL);
    void execRLerp(FFrame& Stack, RESULT_DECL);
    void execNormalize(FFrame& Stack, RESULT_DECL);
    void execOrthoRotation(FFrame& Stack, RESULT_DECL);
    void execRotRand(FFrame& Stack, RESULT_DECL);
    void execGetUnAxes(FFrame& Stack, RESULT_DECL);
    void execGetAxes(FFrame& Stack, RESULT_DECL);
    void execClockwiseFrom_IntInt(FFrame& Stack, RESULT_DECL);
    void execSubtractEqual_RotatorRotator(FFrame& Stack, RESULT_DECL);
    void execAddEqual_RotatorRotator(FFrame& Stack, RESULT_DECL);
    void execSubtract_RotatorRotator(FFrame& Stack, RESULT_DECL);
    void execAdd_RotatorRotator(FFrame& Stack, RESULT_DECL);
    void execDivideEqual_RotatorFloat(FFrame& Stack, RESULT_DECL);
    void execMultiplyEqual_RotatorFloat(FFrame& Stack, RESULT_DECL);
    void execDivide_RotatorFloat(FFrame& Stack, RESULT_DECL);
    void execMultiply_FloatRotator(FFrame& Stack, RESULT_DECL);
    void execMultiply_RotatorFloat(FFrame& Stack, RESULT_DECL);
    void execNotEqual_RotatorRotator(FFrame& Stack, RESULT_DECL);
    void execEqualEqual_RotatorRotator(FFrame& Stack, RESULT_DECL);
    void execVInterpTo(FFrame& Stack, RESULT_DECL);
    void execIsZero(FFrame& Stack, RESULT_DECL);
    void execProjectOnTo(FFrame& Stack, RESULT_DECL);
    void execMirrorVectorByNormal(FFrame& Stack, RESULT_DECL);
    void execVRand(FFrame& Stack, RESULT_DECL);
    void execVSmerp(FFrame& Stack, RESULT_DECL);
    void execVLerp(FFrame& Stack, RESULT_DECL);
    void execNormal(FFrame& Stack, RESULT_DECL);
    void execVSizeSq2D(FFrame& Stack, RESULT_DECL);
    void execVSizeSq(FFrame& Stack, RESULT_DECL);
    void execVSize2D(FFrame& Stack, RESULT_DECL);
    void execVSize(FFrame& Stack, RESULT_DECL);
    void execSubtractEqual_VectorVector(FFrame& Stack, RESULT_DECL);
    void execAddEqual_VectorVector(FFrame& Stack, RESULT_DECL);
    void execDivideEqual_VectorFloat(FFrame& Stack, RESULT_DECL);
    void execMultiplyEqual_VectorVector(FFrame& Stack, RESULT_DECL);
    void execMultiplyEqual_VectorFloat(FFrame& Stack, RESULT_DECL);
    void execCross_VectorVector(FFrame& Stack, RESULT_DECL);
    void execDot_VectorVector(FFrame& Stack, RESULT_DECL);
    void execNotEqual_VectorVector(FFrame& Stack, RESULT_DECL);
    void execEqualEqual_VectorVector(FFrame& Stack, RESULT_DECL);
    void execGreaterGreater_VectorRotator(FFrame& Stack, RESULT_DECL);
    void execLessLess_VectorRotator(FFrame& Stack, RESULT_DECL);
    void execSubtract_VectorVector(FFrame& Stack, RESULT_DECL);
    void execAdd_VectorVector(FFrame& Stack, RESULT_DECL);
    void execDivide_VectorFloat(FFrame& Stack, RESULT_DECL);
    void execMultiply_VectorVector(FFrame& Stack, RESULT_DECL);
    void execMultiply_FloatVector(FFrame& Stack, RESULT_DECL);
    void execMultiply_VectorFloat(FFrame& Stack, RESULT_DECL);
    void execSubtract_PreVector(FFrame& Stack, RESULT_DECL);
    void execFInterpTo(FFrame& Stack, RESULT_DECL);
    void execFCubicInterp(FFrame& Stack, RESULT_DECL);
    void execLerp(FFrame& Stack, RESULT_DECL);
    void execFClamp(FFrame& Stack, RESULT_DECL);
    void execFMax(FFrame& Stack, RESULT_DECL);
    void execFMin(FFrame& Stack, RESULT_DECL);
    void execFRand(FFrame& Stack, RESULT_DECL);
    void execSquare(FFrame& Stack, RESULT_DECL);
    void execSqrt(FFrame& Stack, RESULT_DECL);
    void execLoge(FFrame& Stack, RESULT_DECL);
    void execExp(FFrame& Stack, RESULT_DECL);
    void execAtan(FFrame& Stack, RESULT_DECL);
    void execTan(FFrame& Stack, RESULT_DECL);
    void execAcos(FFrame& Stack, RESULT_DECL);
    void execCos(FFrame& Stack, RESULT_DECL);
    void execAsin(FFrame& Stack, RESULT_DECL);
    void execSin(FFrame& Stack, RESULT_DECL);
    void execAbs(FFrame& Stack, RESULT_DECL);
    void execSubtractEqual_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execAddEqual_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execDivideEqual_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execMultiplyEqual_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execNotEqual_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execComplementEqual_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execEqualEqual_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execGreaterEqual_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execLessEqual_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execGreater_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execLess_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execSubtract_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execAdd_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execPercent_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execDivide_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execMultiply_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execMultiplyMultiply_FloatFloat(FFrame& Stack, RESULT_DECL);
    void execSubtract_PreFloat(FFrame& Stack, RESULT_DECL);
    void execClamp(FFrame& Stack, RESULT_DECL);
    void execMax(FFrame& Stack, RESULT_DECL);
    void execMin(FFrame& Stack, RESULT_DECL);
    void execRand(FFrame& Stack, RESULT_DECL);
    void execSubtractSubtract_Int(FFrame& Stack, RESULT_DECL);
    void execAddAdd_Int(FFrame& Stack, RESULT_DECL);
    void execSubtractSubtract_PreInt(FFrame& Stack, RESULT_DECL);
    void execAddAdd_PreInt(FFrame& Stack, RESULT_DECL);
    void execSubtractEqual_IntInt(FFrame& Stack, RESULT_DECL);
    void execAddEqual_IntInt(FFrame& Stack, RESULT_DECL);
    void execDivideEqual_IntFloat(FFrame& Stack, RESULT_DECL);
    void execMultiplyEqual_IntFloat(FFrame& Stack, RESULT_DECL);
    void execOr_IntInt(FFrame& Stack, RESULT_DECL);
    void execXor_IntInt(FFrame& Stack, RESULT_DECL);
    void execAnd_IntInt(FFrame& Stack, RESULT_DECL);
    void execGreaterEqual_IntInt(FFrame& Stack, RESULT_DECL);
    void execLessEqual_IntInt(FFrame& Stack, RESULT_DECL);
    void execGreater_IntInt(FFrame& Stack, RESULT_DECL);
    void execLess_IntInt(FFrame& Stack, RESULT_DECL);
    void execGreaterGreaterGreater_IntInt(FFrame& Stack, RESULT_DECL);
    void execGreaterGreater_IntInt(FFrame& Stack, RESULT_DECL);
    void execLessLess_IntInt(FFrame& Stack, RESULT_DECL);
    void execSubtract_IntInt(FFrame& Stack, RESULT_DECL);
    void execAdd_IntInt(FFrame& Stack, RESULT_DECL);
    void execDivide_IntInt(FFrame& Stack, RESULT_DECL);
    void execMultiply_IntInt(FFrame& Stack, RESULT_DECL);
    void execSubtract_PreInt(FFrame& Stack, RESULT_DECL);
    void execComplement_PreInt(FFrame& Stack, RESULT_DECL);
    void execSubtractSubtract_Byte(FFrame& Stack, RESULT_DECL);
    void execAddAdd_Byte(FFrame& Stack, RESULT_DECL);
    void execSubtractSubtract_PreByte(FFrame& Stack, RESULT_DECL);
    void execAddAdd_PreByte(FFrame& Stack, RESULT_DECL);
    void execSubtractEqual_ByteByte(FFrame& Stack, RESULT_DECL);
    void execAddEqual_ByteByte(FFrame& Stack, RESULT_DECL);
    void execDivideEqual_ByteByte(FFrame& Stack, RESULT_DECL);
    void execMultiplyEqual_ByteByte(FFrame& Stack, RESULT_DECL);
    void execOrOr_BoolBool(FFrame& Stack, RESULT_DECL);
    void execXorXor_BoolBool(FFrame& Stack, RESULT_DECL);
    void execAndAnd_BoolBool(FFrame& Stack, RESULT_DECL);
    void execNotEqual_BoolBool(FFrame& Stack, RESULT_DECL);
    void execEqualEqual_BoolBool(FFrame& Stack, RESULT_DECL);
    void execNot_PreBool(FFrame& Stack, RESULT_DECL);
    void execClone(FFrame& Stack, RESULT_DECL);
};

class UComponent : public UObject
{
public:
    class UClass* TemplateOwnerClass;
    FName TemplateName;
};

class UInterface : public UObject
{
public:
};

class USubsystem : public UObject
{
public:
    void* VfTable_FExec;
};

class UCommandlet : public UObject
{
public:
    FString HelpDescription;
    FString HelpUsage;
    FString HelpWebLink;
    FString HelpParamNames[16];
    FString HelpParamDescriptions[16];
    BITFIELD IsServer : 1;
    BITFIELD IsClient : 1;
    BITFIELD IsEditor : 1;
    BITFIELD LogToConsole : 1;
    BITFIELD ShowErrorCount : 1;

    void execMain(FFrame& Stack, RESULT_DECL);
};

class UDistributionFloat : public UComponent
{
public:
    void* VfTable_FCurveEdInterface;
    BITFIELD bCanBeBaked : 1;
    BITFIELD bIsDirty : 1;
};

class UDistributionVector : public UComponent
{
public:
    void* VfTable_FCurveEdInterface;
    BITFIELD bCanBeBaked : 1;
    BITFIELD bIsDirty : 1;
};

class UHelpCommandlet : public UCommandlet
{
public:
};
