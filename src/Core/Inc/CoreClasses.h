// script structs and native classes of Core. written by tools/gen_classes.py, do not edit.
#pragma once

#include "UnObjBase.h"
#include "CoreTypes.h"

class UClass;
class UCommandlet;
class UComponent;
class UDistributionFloat;
class UDistributionVector;
class UHelpCommandlet;
class UInterface;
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

    FDynamicMap_Mirror() = default;
    FDynamicMap_Mirror(ENoInit) : Pairs(NoInit) {}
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

struct alignas(4) FColor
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

    FInterpCurveFloat() = default;
    FInterpCurveFloat(ENoInit) : Points(NoInit) {}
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

    FInterpCurveVector2D() = default;
    FInterpCurveVector2D(ENoInit) : Points(NoInit) {}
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

    FInterpCurveVector() = default;
    FInterpCurveVector(ENoInit) : Points(NoInit) {}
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

    FInterpCurveTwoVectors() = default;
    FInterpCurveTwoVectors(ENoInit) : Points(NoInit) {}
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

    FInterpCurveQuat() = default;
    FInterpCurveQuat(ENoInit) : Points(NoInit) {}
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

    FRawDistribution() = default;
    FRawDistribution(ENoInit) : LookupTable(NoInit) {}
};

struct FRawDistributionFloat : FRawDistribution
{
    alignas(FRawDistribution) BYTE AfterSuper[0];
    class UDistributionFloat* Distribution;

    FRawDistributionFloat() = default;
    FRawDistributionFloat(ENoInit) : FRawDistribution(NoInit) {}
};

struct FRawDistributionVector : FRawDistribution
{
    alignas(FRawDistribution) BYTE AfterSuper[0];
    class UDistributionVector* Distribution;

    FRawDistributionVector() = default;
    FRawDistributionVector(ENoInit) : FRawDistribution(NoInit) {}
};

class UComponent : public UObject
{
    DECLARE_CLASS(UComponent, UObject, UObject, 0x1, "Core", "Engine")

    virtual UBOOL AreNativePropertiesIdenticalTo(const UComponent* other) const { return 1; } // 0xc8, 823e2388
    void PreSerialize(FArchive& ar);
    UComponent* ResolveSourceDefaultObject();
    class UClass* TemplateOwnerClass;
    FName TemplateName{NoInit};
};

class UInterface : public UObject
{
    DECLARE_CLASS(UInterface, UObject, UObject, 0x4001, "Core", "Engine")

};

template <> inline constexpr size_t SuperAlignment<UObject, USubsystem> = alignof(void*);
class USubsystem : public UObject, public FExec
{
    DECLARE_CLASS(USubsystem, UObject, UObject, 0x9, "Core", "Engine")

};

class UCommandlet : public UObject
{
    DECLARE_CLASS(UCommandlet, UObject, UObject, 0x9, "Core", "Engine")

    virtual INT Main(const FString& params); // 0xc8, 824105f8
    FString HelpDescription{NoInit};
    FString HelpUsage{NoInit};
    FString HelpWebLink{NoInit};
    FString HelpParamNames[16]{NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit};
    FString HelpParamDescriptions[16]{NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit, NoInit};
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
    void* VfTable_FCurveEdInterface; // before AfterSuper, a base class's table lies in the parent's spare bytes
    DECLARE_CLASS(UDistributionFloat, UComponent, UObject, 0x1, "Core", "Engine")

    virtual FLOAT GetValue(FLOAT time = 0.f, UObject* data = nullptr) { return 0.f; } // 0xcc, 825147c0
    virtual UBOOL CanBeBaked() const { return bCanBeBaked; } // 0xd0, 82472f00
    UBOOL NeedsLoadForClient() const override { return !CanBeBaked() || IsTemplate(this, RF_ClassDefaultObject | RF_ArchetypeObject); } // 8254a590 and 8254a690
    UBOOL NeedsLoadForServer() const override { return NeedsLoadForClient(); } // 8254a710
    void PostEditChange(UProperty* property) override { bIsDirty = 1; } // 8254a720
    // ---- the curve editor's view of the values: keys along the time, one sub curve for each component
    virtual INT GetNumKeys() { return 0; } // 0x0 of the curve interface, 82790788
    virtual INT GetNumSubCurves() { return 0; } // 0x4
    virtual FLOAT GetKeyIn(INT key) { return 0.f; } // 0x8, 825147c0
    virtual FLOAT GetKeyOut(INT sub, INT key) { return 0.f; } // 0xc
    virtual FColor GetKeyColor(INT sub, INT key, FColor color) { return color; } // 0x10, 8240fd40
    virtual FLOAT EvalSub(INT sub, FLOAT time) { return 0.f; } // 0x14
    virtual BYTE GetKeyInterpMode(INT key) { return 0; } // 0x18
    virtual void GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave) { arrive = leave = 0.f; } // 0x1c, 8251b700
    virtual void GetInRange(FLOAT& minIn, FLOAT& maxIn) { minIn = maxIn = 0.f; } // 0x20, 8254a748
    virtual void GetOutRange(FLOAT& minOut, FLOAT& maxOut) { minOut = maxOut = 0.f; } // 0x24, 8254a748
    virtual INT CreateNewKey(FLOAT time) { return -1; } // 0x28, 822ba090
    virtual void DeleteKey(INT key) {} // 0x2c
    virtual INT SetKeyIn(INT key, FLOAT time) { return key; } // 0x30, 8247ef50. the key's new index
    virtual void SetKeyOut(INT sub, INT key, FLOAT value) {} // 0x34
    virtual void SetKeyInterpMode(INT key, BYTE mode) {} // 0x38
    virtual void SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave) {} // 0x3c
    void Serialize(FArchive& ar) override;
    BITFIELD bCanBeBaked : 1;
    BITFIELD bIsDirty : 1;
};

class UDistributionVector : public UComponent
{
public:
    void* VfTable_FCurveEdInterface; // before AfterSuper, a base class's table lies in the parent's spare bytes
    DECLARE_CLASS(UDistributionVector, UComponent, UObject, 0x1, "Core", "Engine")

    // lastExtreme picks the side of a distribution that only uses its extremes, 0 is random
    virtual FVector GetValue(FLOAT time = 0.f, UObject* data = nullptr, INT lastExtreme = 0) { return FVector{}; } // 0xcc, 8254a730
    virtual void GetRange(FVector& minOut, FVector& maxOut) { minOut = maxOut = FVector{}; } // 0xd0, 8254a760
    virtual UBOOL CanBeBaked() const { return bCanBeBaked; } // 0xd4, 82472f00
    UBOOL NeedsLoadForClient() const override { return !CanBeBaked() || IsTemplate(this, RF_ClassDefaultObject | RF_ArchetypeObject); } // 8254a590 and 8254a690
    UBOOL NeedsLoadForServer() const override { return NeedsLoadForClient(); } // 8254a710
    void PostEditChange(UProperty* property) override { bIsDirty = 1; } // 8254a720
    virtual INT GetNumKeys() { return 0; } // 0x0 of the curve interface, 82790788
    virtual INT GetNumSubCurves() { return 0; } // 0x4
    virtual FLOAT GetKeyIn(INT key) { return 0.f; } // 0x8, 825147c0
    virtual FLOAT GetKeyOut(INT sub, INT key) { return 0.f; } // 0xc
    virtual FColor GetKeyColor(INT sub, INT key, FColor color) { return color; } // 0x10, 8240fd40
    virtual FLOAT EvalSub(INT sub, FLOAT time) { return 0.f; } // 0x14
    virtual BYTE GetKeyInterpMode(INT key) { return 0; } // 0x18
    virtual void GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave) { arrive = leave = 0.f; } // 0x1c, 8251b700
    virtual void GetInRange(FLOAT& minIn, FLOAT& maxIn) { minIn = maxIn = 0.f; } // 0x20, 8254a748
    virtual void GetOutRange(FLOAT& minOut, FLOAT& maxOut) { minOut = maxOut = 0.f; } // 0x24, 8254a748
    virtual INT CreateNewKey(FLOAT time) { return -1; } // 0x28, 822ba090
    virtual void DeleteKey(INT key) {} // 0x2c
    virtual INT SetKeyIn(INT key, FLOAT time) { return key; } // 0x30, 8247ef50. the key's new index
    virtual void SetKeyOut(INT sub, INT key, FLOAT value) {} // 0x34
    virtual void SetKeyInterpMode(INT key, BYTE mode) {} // 0x38
    virtual void SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave) {} // 0x3c
    void Serialize(FArchive& ar) override;
    BITFIELD bCanBeBaked : 1;
    BITFIELD bIsDirty : 1;
};

class UHelpCommandlet : public UCommandlet
{
    DECLARE_CLASS(UHelpCommandlet, UCommandlet, UObject, 0x8, "Core", "Engine")

    INT Main(const FString& params) override; // 82586a70

    void execMain(FFrame& Stack, RESULT_DECL);
};
