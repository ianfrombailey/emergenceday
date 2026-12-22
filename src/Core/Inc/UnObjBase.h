// the base of every object, the flags, and the macros that tie a c++ class to its script class.
#pragma once

#include "ScriptTypes.h"

class FArchive;
class ULinkerLoad;
class UClass;
class UFunction;
class UPackage;
class UProperty;
class UState;
struct FObjectInstancingGraph;
struct FStateFrame;

// object flags
constexpr QWORD RF_InSingularFunc = 0x2;
constexpr QWORD RF_StateChanged = 0x4;
constexpr QWORD RF_DebugPostLoad = 0x8;
constexpr QWORD RF_DebugSerialize = 0x10;
constexpr QWORD RF_DebugFinishDestroyed = 0x20;
constexpr QWORD RF_EdSelected = 0x40;
constexpr QWORD RF_ZombieComponent = 0x80;
constexpr QWORD RF_Protected = 0x100;
constexpr QWORD RF_ClassDefaultObject = 0x200;
constexpr QWORD RF_ArchetypeObject = 0x400;
constexpr QWORD RF_ForceTagExp = 0x800;
constexpr QWORD RF_TokenStreamAssembled = 0x1000;
constexpr QWORD RF_MisalignedObject = 0x2000;
constexpr QWORD RF_RootSet = 0x4000;
constexpr QWORD RF_BeginDestroyed = 0x8000;
constexpr QWORD RF_FinishDestroyed = 0x10000;
constexpr QWORD RF_DebugBeginDestroyed = 0x20000;
// set once the defaults of an object have been copied in
constexpr QWORD RF_InitializedProps = 0x100000;
constexpr QWORD RF_Transactional = 1ull << 32;
constexpr QWORD RF_Unreachable = 1ull << 33;
constexpr QWORD RF_Public = 1ull << 34;
constexpr QWORD RF_TagImp = 1ull << 35;
constexpr QWORD RF_TagExp = 1ull << 36;
constexpr QWORD RF_Obsolete = 1ull << 37;
constexpr QWORD RF_TagGarbage = 1ull << 38;
constexpr QWORD RF_DisregardForGC = 1ull << 39;
constexpr QWORD RF_PerObjectLocalized = 1ull << 40;
constexpr QWORD RF_NeedLoad = 1ull << 41;
constexpr QWORD RF_AsyncLoading = 1ull << 42;
constexpr QWORD RF_InEndState = 1ull << 45;
constexpr QWORD RF_Transient = 1ull << 46;
constexpr QWORD RF_Cooked = 1ull << 47;
constexpr QWORD RF_LoadForClient = 1ull << 48;
constexpr QWORD RF_LoadForServer = 1ull << 49;
constexpr QWORD RF_LoadForEdit = 1ull << 50;
constexpr QWORD RF_Standalone = 1ull << 51;
constexpr QWORD RF_NotForClient = 1ull << 52;
constexpr QWORD RF_NotForServer = 1ull << 53;
constexpr QWORD RF_NotForEdit = 1ull << 54;
constexpr QWORD RF_NeedPostLoad = 1ull << 56;
constexpr QWORD RF_HasStack = 1ull << 57;
constexpr QWORD RF_Native = 1ull << 58;
constexpr QWORD RF_Marked = 1ull << 59;
constexpr QWORD RF_ErrorShutdown = 1ull << 60;
constexpr QWORD RF_PendingKill = 1ull << 61;
// the flags of a class made by native code
constexpr QWORD RF_NativeClass = RF_Native | RF_Standalone | RF_Transient | RF_DisregardForGC | RF_Public | RF_RootSet;

// where a class is made by c++ code and not by the loader
enum ENativeConstructor { EC_NativeConstructor };

// declares the parts every native class has. the flags, package and config name are those of the binary.
#define DECLARE_CLASS(TClass, TSuper, TWithin, TFlags, TPackage, TConfig)                                              \
public:                                                                                                                \
    using Super = TSuper;                                                                                              \
    using ThisClass = TClass;                                                                                          \
    using WithinClass = TWithin;                                                                                       \
    static constexpr DWORD StaticClassFlags = TFlags;                                                                  \
    static const TCHAR* StaticPackageName() { return TEXT(TPackage); }                                                 \
    static const TCHAR* StaticConfigName() { return TEXT(TConfig); }                                                   \
    static UClass* StaticClass();                                                                                      \
    /* runs on memory that already holds the defaults, so members must not clear themselves */                         \
    static void InternalConstructor(void* memory) { ::new (memory) TClass; }                                           \
                                                                                                                       \
private:                                                                                                               \
    static UClass* PrivateStaticClass;                                                                                 \
                                                                                                                       \
public:

#define IMPLEMENT_CLASS(TClass)                                                                                        \
    UClass* TClass::PrivateStaticClass;                                                                                \
    UClass* TClass::StaticClass()                                                                                      \
    {                                                                                                                  \
        if (!PrivateStaticClass) {                                                                                     \
            PrivateStaticClass = NewNativeClass(sizeof(TClass), StaticClassFlags, &TEXT(#TClass)[1],                  \
                StaticPackageName(), StaticConfigName(), InternalConstructor,                                          \
                static_cast<void (UObject::*)()>(&TClass::StaticConstructor),                                          \
                static_cast<void (UObject::*)()>(&TClass::InitializeIntrinsicPropertyValues));                         \
            InitializeNativeClass(PrivateStaticClass, Super::StaticClass, WithinClass::StaticClass);                   \
        }                                                                                                              \
        return PrivateStaticClass;                                                                                     \
    }

// the two halves of StaticClass. the class is stored between them because the second asks for it again.
UClass* NewNativeClass(DWORD size, DWORD flags, const TCHAR* name, const TCHAR* package, const TCHAR* config,
    void (*constructor)(void*), void (UObject::*staticConstructor)(), void (UObject::*initializeValues)());
void InitializeNativeClass(UClass* c, UClass* (*super)(), UClass* (*within)());

enum EGotoState {
    GOTOSTATE_NotFound,
    GOTOSTATE_Success,
    GOTOSTATE_Preempted, // an event of the change went to an other state
};

class UObject {
    DECLARE_CLASS(UObject, UObject, UObject, 0x101, "Core", "Engine")

    INT Index;               // 0x04, -1 until it is registered
    QWORD ObjectFlags;       // 0x08
    UObject* HashNext;       // 0x10
    UObject* HashOuterNext;  // 0x14
    FStateFrame* StateFrame; // 0x18
    ULinkerLoad* Linker;     // 0x1c
    INT LinkerIndex;         // 0x20
    INT NetIndex;            // 0x24
    UObject* Outer;          // 0x28
    FName Name{NoInit};      // 0x2c
    UClass* Class;           // 0x34
    UObject* ObjectArchetype; // 0x38

    // the offsets are those in the vtable, 820d3530
    virtual ~UObject();                                      // 0x08
    static void operator delete(void* memory) { appFree(memory); }
    virtual void Modify(UBOOL alwaysMarkDirty = 0);          // 0x18
    virtual void PostLoad();                                 // 0x1c
    virtual void BeginDestroy();                             // 0x20
    virtual UBOOL IsReadyForFinishDestroy() { return 1; }    // 0x24
    virtual void FinishDestroy();                            // 0x28
    virtual void Serialize(FArchive& ar);                    // 0x2c
    virtual UBOOL IsPendingKill() const { return (ObjectFlags & RF_PendingKill) != 0; } // 0x30
    virtual void PostRename() {}                             // 0x48
    virtual void Register();                                 // 0x50
    virtual void LanguageChange();                           // 0x54
    virtual UBOOL NeedsLoadForClient() const { return !(ObjectFlags & RF_NotForClient); } // 0x58
    virtual UBOOL NeedsLoadForServer() const { return !(ObjectFlags & RF_NotForServer); } // 0x5c
    virtual UBOOL NeedsLoadForEdit() const { return !(ObjectFlags & RF_NotForEdit); }     // 0x60
    virtual void NetDirty(UProperty* property) {}            // 0x74
    // runs a script function. parms holds its parameters one after the other.
    // 0x98: makes the object again from its archetype, keeping its own changes when reinitialize is not set
    virtual void InitializeProperties(UObject* source = nullptr, FObjectInstancingGraph* graph = nullptr);
    virtual void SetArchetype(UObject* archetype, UBOOL reinitialize = 0, FObjectInstancingGraph* graph = nullptr); // 0x9c
    // runs the code of a script function whose parameters are read already
    void ProcessInternal(FFrame& Stack, RESULT_DECL); // 82317970
    virtual void ProcessEvent(UFunction* function, void* parms, void* result = nullptr); // 0xa4
    virtual void InitExecution();                            // 0xb4
    virtual UBOOL GotoLabel(FName label);                    // 0xb8
    virtual EGotoState GotoState(FName state, UBOOL forceEvents = 0, UBOOL keepStack = 0); // 0xbc

    // run once for the default object of a class that has one of its own
    void StaticConstructor() {}
    void InitializeIntrinsicPropertyValues() {}

    UBOOL HasAnyFlags(QWORD flags) const { return (ObjectFlags & flags) != 0 || flags == ~0ull; }
    // "<uninitialized>" before the object is registered
    FName GetFName() const;
    FString GetName() const;
    // the names from the outermost object to this one with dots between, leaving out stopOuter and up
    FString GetPathName(const UObject* stopOuter = nullptr) const;
    // the class and the path. "None" for a null object.
    static FString GetFullName(const UObject* object);
    UObject* GetOutermost();
    UBOOL IsA(const UClass* c) const;

    void MarkPackageDirty();
    // the package version of the file this came from
    INT GetLinkerVersion() const;
    void SetNetIndex(INT index);
    void InitClassDefaultObject(UClass* c);
    // destroys the values that own memory
    static void ExitProperties(BYTE* data, UClass* c);
    static void InitProperties(BYTE* data, UClass* c, BYTE* defaults, INT defaultsCount, UObject* destObject,
        UObject* subobjectRoot, FObjectInstancingGraph* graph);
    UBOOL ConditionalBeginDestroy();
    UBOOL ConditionalFinishDestroy();
    void ConditionalDestroy();
    void ConditionalPostLoad();
    void ConditionalPostLoadSubobjects(FObjectInstancingGraph* graph = nullptr);
    void* GetInterfaceAddress(const UClass* interface);
    // lets go of the file the object comes from
    void ResetLoaders(UBOOL dynamicOnly);
    // the state of this name in the class of the object
    UState* FindState(FName name) const;

    // looks in the state first, unless global is set. null when there is none.
    UFunction* FindFunctionChecked(FName name, UBOOL global = 0) const;
    // the first 64 names from 300 on are events the state can turn off
    UBOOL IsProbing(FName probe) const;
    void PushState(FName state, FName label = NAME_None);
    // pops one state, or all of them
    void PopState(UBOOL popAll = 0);
    void eventEndState(FName nextState);

    void LoadConfig(UClass* c = nullptr, const TCHAR* file = nullptr, DWORD propagation = 0, UProperty* only = nullptr);
    void LoadLocalized(UObject* locBase = nullptr, UBOOL loadHierarchy = 0);

    static UObject* StaticFindObjectFast(UClass* c, UObject* outer, FName name, UBOOL exactClass = 0,
        UBOOL anyPackage = 0, QWORD exclusiveFlags = 0);
    // outer may be ANY_PACKAGE. the name may have a path in front.
    static UObject* StaticFindObject(UClass* c, UObject* outer, const TCHAR* name, UBOOL exactClass = 0);
    static UBOOL ResolveName(UObject*& package, FString& name, UBOOL create, UBOOL throws);
    static UPackage* CreatePackage(UObject* outer, const TCHAR* name);
    static FName MakeUniqueObjectName(UObject* outer, UClass* c);
    static UObject* StaticAllocateObject(UClass* c, UObject* outer, FName name, QWORD flags, UObject* archetype,
        FOutputDevice* error, void* memory, UObject* subobjectRoot, FObjectInstancingGraph* graph);
    static UObject* StaticConstructObject(UClass* c, UObject* outer, FName name = NAME_None, QWORD flags = 0,
        UObject* archetype = nullptr, FOutputDevice* error = nullptr, UObject* subobjectRoot = nullptr,
        FObjectInstancingGraph* graph = nullptr);

    // enters the object in the table and the hashes. -1 takes the next free index.
    void AddObject(INT index);
    void HashObject();
    void UnhashObject();

    static constexpr INT ObjectHashBins = 8192;
    static TArray<UObject*> GObjObjects;              // 82bfc5a4
    static TArray<INT> GObjAvailable;                 // 82bfc5b0
    static UObject* GObjHash[ObjectHashBins];         // 82bdbd98
    static UObject* GObjHashOuter[ObjectHashBins];    // 82bd3d98
    static UBOOL GObjInitialized;                     // 82bed158
    static UClass* GObjAutoRegister;                  // 82bed170
    static UPackage* GObjTransientPkg;                // 82bed174
    static TArray<ULinkerLoad*> GObjLoaders;          // 82bfc5bc
    static TArray<UObject*> GObjConstructedDuringAsyncLoading; // 82bfc598
    static UBOOL GObjNoRegister;                      // 82bed164
    // memory for objects that are never collected
    static BYTE* PermanentObjectPool;                 // 82bed1cc
    static INT PermanentObjectPoolSize;               // 82bed1d0
    static BYTE* PermanentObjectPoolTail;             // 82bed1d4
    static INT GObjFirstGCIndex;                      // 82bed1c8
    static INT GObjLastNonGCIndex;                    // 82bb8550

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

inline UObject* const ANY_PACKAGE = reinterpret_cast<UObject*>(static_cast<intptr_t>(-1));

template <class T>
T* Cast(UObject* object)
{
    return object && object->IsA(T::StaticClass()) ? static_cast<T*>(object) : nullptr;
}
