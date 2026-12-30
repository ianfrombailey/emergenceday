// the objects that describe script: fields, structs, states, functions, classes and properties.
#pragma once

#include "UnArchive.h"
#include "UnCallbackDevice.h"
#include "UnFile.h"
#include "UnMap.h"
#include "UnObjBase.h"
#include "UnScript.h"

// class flags. a class takes the ones in CLASS_Inherit over from its super.
constexpr DWORD CLASS_Abstract = 0x00000001;
constexpr DWORD CLASS_Config = 0x00000004;
constexpr DWORD CLASS_Transient = 0x00000008;
constexpr DWORD CLASS_Localized = 0x00000020;
constexpr DWORD CLASS_Native = 0x00000080;
constexpr DWORD CLASS_NoExport = 0x00000100;
constexpr DWORD CLASS_PerObjectConfig = 0x00000400;
constexpr DWORD CLASS_Interface = 0x00004000;
constexpr DWORD CLASS_IsAUProperty = 0x00008000;
constexpr DWORD CLASS_IsAUObjectProperty = 0x00010000;
constexpr DWORD CLASS_IsAUBoolProperty = 0x00020000;
constexpr DWORD CLASS_IsAUState = 0x00040000;
constexpr DWORD CLASS_IsAUFunction = 0x00080000;
constexpr DWORD CLASS_IsAUStructProperty = 0x00100000;
constexpr DWORD CLASS_HasInstancedProps = 0x00200000;
constexpr DWORD CLASS_HasComponents = 0x00800000;
constexpr DWORD CLASS_Deprecated = 0x2000000;
constexpr DWORD CLASS_TakesNewArchetype = 0x20000000; // its saved components always get their archetype from the class that owns them
constexpr DWORD CLASS_Intrinsic = 0x10000000;
constexpr DWORD CLASS_Inherit = 0x12bf866c;
constexpr BYTE CLASSPLATFORM_Inherit = 0x3c;

// property flags
constexpr QWORD CPF_Edit = 0x1;
constexpr QWORD CPF_Const = 0x2;
constexpr QWORD CPF_Input = 0x4;
constexpr QWORD CPF_ExportObject = 0x8;
constexpr QWORD CPF_OptionalParm = 0x10;
constexpr QWORD CPF_Net = 0x20;
constexpr QWORD CPF_Parm = 0x80;
constexpr QWORD CPF_OutParm = 0x100;
constexpr QWORD CPF_ReturnParm = 0x400;
constexpr QWORD CPF_Native = 0x1000;
constexpr QWORD CPF_Transient = 0x2000;
constexpr QWORD CPF_Config = 0x4000;
constexpr QWORD CPF_Localized = 0x8000;
constexpr QWORD CPF_GlobalConfig = 0x40000;
constexpr QWORD CPF_Component = 0x80000;
constexpr QWORD CPF_DuplicateTransient = 0x200000;
constexpr QWORD CPF_NeedCtorLink = 0x400000;
constexpr QWORD CPF_EditInline = 0x4000000;
constexpr QWORD CPF_EditorOnly = 0x800000000;
constexpr QWORD CPF_NotForConsole = 0x1000000000;
constexpr QWORD CPF_NotForSave = 0x20000000; // left out when saving
constexpr QWORD CPF_DataBinding = 0x40000000; // the ui may show the property
// what an interface property always has, on top of dropping CPF_NeedCtorLink and CPF_ExportObject
constexpr QWORD CPF_InterfaceSet = 0x401102000;

// how text and comparisons of property values work
constexpr DWORD PPF_Localized = 0x1;
constexpr DWORD PPF_Delimited = 0x2;            // text is quoted
constexpr DWORD PPF_CheckReferences = 0x4;
constexpr DWORD PPF_SimpleObjectText = 0x8;     // no path for objects of the same package
constexpr DWORD PPF_AttemptNonQualifiedSearch = 0x10;
constexpr DWORD PPF_RestrictImportTypes = 0x20; // config and localized properties take no values
constexpr DWORD PPF_LocalizedOnly = 0x40;
constexpr DWORD PPF_DeepComparison = 0x100;     // components are compared by value
constexpr DWORD PPF_DeepCompareInstances = 0x200;
constexpr DWORD PPF_EditOnlyComparison = 0x400;
constexpr DWORD PPF_Duplicate = 0x800;          // paths leave out the package

// the value of a property of a simple kind
union UPropertyValue {
    BYTE ByteValue;
    INT IntValue;
    UBOOL BoolValue;
    FLOAT FloatValue;
    UObject* ObjectValue;
    void* Address; // name, string, array, delegate, interface and struct
};

class UEnum;
class UFunction;
class UPackageMap;
class UScriptStruct;
class UComponent;
class UStruct;

inline INT OffsetIn(const UObject* object, const void* member)
{
    return static_cast<INT>(static_cast<const BYTE*>(member) - reinterpret_cast<const BYTE*>(object));
}

class UField : public UObject {
    DECLARE_CLASS(UField, UObject, UObject, 0x10000001, "Core", "Engine")

    UField* SuperField; // 0x3c
    UField* Next;       // 0x40

    UField() = default;

    void Serialize(FArchive& ar) override;
    void PostLoad() override;
    virtual void AddCppProperty(UProperty* property);                    // 0xc8
    virtual void Bind() {}          // 0xd0
    // the class this field was declared in
    virtual UClass* GetOwnerClass(); // 0xd4
    virtual UBOOL MergeBools() const { return 1; }       // 0xcc, one word holds the flags declared together
    virtual INT GetPropertiesSize() const { return 0; }  // 0xd8
    void StaticConstructor();
};

class UStruct : public UField {
    DECLARE_CLASS(UStruct, UField, UObject, 0x10000000, "Core", "Engine")

    UObject* ScriptText;          // 0x44
    UObject* CppText;             // 0x48
    UField* Children;             // 0x4c
    INT PropertiesSize;           // 0x50
    TArray<BYTE> Script{NoInit};  // 0x54
    INT TextPos;                  // 0x60
    INT Line;                     // 0x64
    INT MinAlignment;             // 0x68
    // lists of properties through the link of the same name in UProperty
    UProperty* RefLink;           // 0x6c
    UProperty* PropertyLink;      // 0x70
    UProperty* ConfigLink;        // 0x74
    UProperty* ConstructorLink;   // 0x78
    UProperty* ComponentLink;     // 0x7c
    TArray<UObject*> ScriptObjectReferences{NoInit}; // 0x80

    // what a class made by native code is called until Register gives it real names
    const TCHAR* NativeName;
    const TCHAR* NativePackageName;
    UClass* NextAutoRegister;

    UStruct() = default;
    UStruct(ENativeConstructor, INT size, const TCHAR* name, const TCHAR* package);

    void Register() override;
    void FinishDestroy() override;
    void Serialize(FArchive& ar) override;
    void PostLoad() override;
    // forgets the text the struct was compiled from
    virtual void ClearText();                                          // 0x78
    INT GetPropertiesSize() const override { return PropertiesSize; }  // 0xd8
    void AddCppProperty(UProperty* property) override; // 822e9208
    virtual UStruct* GetInheritanceSuper() const { return static_cast<UStruct*>(SuperField); } // 0xdc
    // gives the properties their offsets and rebuilds the lists
    virtual void Link(FArchive& ar, UBOOL relinkExistingProperties);   // 0xe0
    virtual void SerializeBin(FArchive& ar, BYTE* data, INT maxReadBytes); // 0xe4
    virtual void SerializeTaggedProperties(FArchive& ar, BYTE* data, UStruct* defaultsStruct, BYTE* defaults); // 0xe8
    // reads or writes one expression of script at index and moves index past it
    virtual BYTE SerializeExpr(INT& index, FArchive& ar);              // 0xec
    virtual void PropagateStructDefaults();                            // 0xf0
    virtual const TCHAR* GetPrefixCPP() const { return TEXT("F"); }    // 0xf4
    // reads or writes the values that differ from defaults
    void SerializeBinEx(FArchive& ar, BYTE* data, BYTE* defaults, INT defaultsSize);
    // makes copies of components and of other objects a value owns
    void InstanceComponentTemplates(BYTE* data, const BYTE* defaults, UObject* owner, FObjectInstancingGraph* graph);
    void InstanceSubobjects(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph);
    // compares all values. b may be null for zeros.
    static UBOOL CompareValues(UStruct* type, const BYTE* a, const BYTE* b, DWORD portFlags);
    // the field of a kind with this name, looked for in the supers too
    template <class T, DWORD Flag> T* FindField(FName name);
    // 821e90a8 for properties: null when there is no such name at all
    template <class T, DWORD Flag> T* FindField(const TCHAR* name);
    void StaticConstructor();
    UBOOL IsChildOf(const UStruct* base) const;
};

// counts the changes to the functions and parents of classes and states: what FindFunctionChecked remembers holds for one count
extern DWORD GFunctionEpoch;

class UState : public UStruct {
    DECLARE_CLASS(UState, UStruct, UObject, 0x10040000, "Core", "Engine")

    QWORD ProbeMask;         // 0x8c
    QWORD IgnoreMask;        // 0x94
    DWORD StateFlags;        // 0x9c
    WORD LabelTableOffset;   // 0xa0
    TMap<FName, UFunction*> FuncMap{NoInit}; // 0xa4, the functions of the state by name

    static constexpr DWORD STATE_Auto = 0x2;
    static constexpr WORD NoLabelTable = 0xffff;

    UState(); // 822ef210
    UState(ENativeConstructor, INT size, const TCHAR* name, const TCHAR* package);
    void StaticConstructor() {}
    void Serialize(FArchive& ar) override;
};

class UClass : public UState {
    DECLARE_CLASS(UClass, UState, UPackage, 0x10000000, "Core", "Engine")

    DWORD ClassFlags;            // 0xb8
    INT ClassUnique;             // 0xbc, counts the names made for its objects
    BYTE ClassPlatformFlags;     // 0xc0
    UClass* ClassWithin;         // 0xc4
    FName ClassConfigName{NoInit}; // 0xc8
    FString GetConfigName() const; // 822b95a0, the file with the settings of the class
    // one element of a value that is sent over the network
    struct FRepRecord {
        UProperty* Property;
        INT Index;
    };
    TArray<FRepRecord> ClassReps{NoInit};         // 0xd0
    TArray<UField*> NetFields{NoInit};            // 0xdc
    TArray<FName> HideCategories{NoInit};         // 0xe8
    TArray<FName> AutoExpandCategories{NoInit};   // 0xf4
    TArray<INT> Field100{NoInit};
    TArray<INT> Field10C{NoInit};
    UObject* ClassDefaultObject; // 0x118
    void (*ClassConstructor)(void* memory);       // 0x11c
    void (UObject::*ClassStaticConstructor)();    // 0x120, run on the new default object before its values are set
    void (UObject::*ClassInitializeValues)();     // 0x124, run after its values are copied from the super
    TMap<FName, UObject*> ComponentNameToDefaultObjectMap{NoInit}; // 0x128
    // the property that holds the vtable of an interface, null when the class itself has the functions
    TMap<UClass*, UProperty*> Interfaces{NoInit}; // 0x13c
    FString ClassHeaderFilename{NoInit}; // 0x150
    UBOOL NeedsDefaultProperties;                 // 0x15c
    // the references of the class and all its supers with an end, made when the collector first needs it
    TArray<DWORD> AllReferenceTokens{NoInit};     // 0x160
    // where the garbage collector finds the object references of the class: a kind, how many levels to return
    // from after it, and an offset in one word each
    TArray<DWORD> ReferenceTokenStream{NoInit};   // 0x16c

    const TCHAR* NativeConfigName; // with the names in UStruct

    UClass();
    UClass(ENativeConstructor, DWORD size, DWORD flags, const TCHAR* name, const TCHAR* package, const TCHAR* config,
        void (*constructor)(void*), void (UObject::*staticConstructor)(), void (UObject::*initializeValues)());

    void Register() override;
    void StaticConstructor();

    static constexpr DWORD ReferenceObject = 1 << 16;
    static constexpr DWORD ReferencePersistentObject = 2 << 16; // stays when the object is pending kill
    static constexpr DWORD ReferenceObjectArray = 3 << 16;
    static constexpr DWORD ReferenceStructArray = 4 << 16; // the size of an element and the way past the array follow
    static constexpr DWORD ReferenceFixedArray = 5 << 16;  // the size and the number of elements follow
    static constexpr DWORD ReferenceEnd = 6 << 16;
    static constexpr DWORD ReferenceDelegate = 7 << 16;

    // makes the default object of the class, and those of its supers, on first use
    UObject* GetDefaultObject();
    // copies the values of the super's default object, then reads config and localized text
    void PropagateDefaults();
    void SerializeDefaultObject(UObject* object, FArchive& ar); // 822ed4d0
    void EmitObjectReference(INT offset) { ReferenceTokenStream.AddItem(ReferenceObject | offset); }
    void EmitObjectArrayReference(INT offset) { ReferenceTokenStream.AddItem(ReferenceObjectArray | offset); }
    // around the references of the structs in an array. returns what the end needs.
    INT EmitStructArrayBegin(INT offset, INT stride); // 82444c68
    void AssembleReferenceTokens();                   // 82444ce0
    void AddReferencedObjects(TArray<UObject*>& objects) override; // 822ec3e0
    void EmitStructArrayEnd(INT skipIndex);           // in 82494db0
    UClass* GetSuperClass() const { return static_cast<UClass*>(SuperField); }
    void PostLoad() override;
    void FinishDestroy() override;
    void Serialize(FArchive& ar) override;
    void Bind() override;
    void Link(FArchive& ar, UBOOL relinkExistingProperties) override;
    void PropagateStructDefaults() override;

    UComponent* FindComponent(FName name, UBOOL recursive = 0) override; // 822ec8e0
    FString GetDesc() override { return GetName(); }                     // 822ef140
    FString GetDescription() const;                                      // 822eca20
    // 0xf4 in the vtable: A for actors, U for the rest
    const TCHAR* GetPrefixCPP() const override;
    UBOOL ImplementsInterface(const UClass* interface) const;
    UBOOL HasAnyClassFlags(DWORD flags) const { return (ClassFlags & flags) != 0; }
};

// a function of a class. its properties are the parameters and then the locals.
class UFunction : public UStruct {
    DECLARE_CLASS(UFunction, UStruct, UState, 0x10080000, "Core", "Engine")

    DWORD FunctionFlags;       // 0x8c
    WORD iNative;              // 0x90, the token of a native function
    WORD RepOffset;            // 0x92
    FName FriendlyName{NoInit}; // 0x94
    BYTE OperPrecedence;       // 0x9c
    BYTE NumParms;             // 0x9d
    WORD ParmsSize;            // 0x9e
    WORD ReturnValueOffset;    // 0xa0, 0xffff without a return value
    UProperty* FirstStructWithDefaults; // 0xa4
    Native Func;               // 0xa8

    static constexpr DWORD FUNC_Defined = 0x2;
    static constexpr DWORD FUNC_Singular = 0x20;
    static constexpr DWORD FUNC_Net = 0x40;
    static constexpr DWORD FUNC_NetReliable = 0x80;
    static constexpr DWORD FUNC_Simulated = 0x100; // also runs on a copy of the actor
    static constexpr DWORD FUNC_Native = 0x400;
    static constexpr DWORD FUNC_Static = 0x2000;
    static constexpr DWORD FUNC_NetServer = 0x200000; // called by the owner, runs on the server
    static constexpr DWORD FUNC_HasOutParms = 0x400000;
    static constexpr DWORD FUNC_HasDefaults = 0x800000;
    static constexpr DWORD FUNC_NetClient = 0x1000000; // called by the server, runs at the owner
    static constexpr WORD NoReturnValue = 0xffff;

    UFunction() = default;

    void Serialize(FArchive& ar) override;
    UBOOL MergeBools() const override { return 0; }
    void Bind() override;
    UStruct* GetInheritanceSuper() const override { return nullptr; }
    void Link(FArchive& ar, UBOOL relinkExistingProperties) override { UStruct::Link(ar, relinkExistingProperties); }
    UProperty* GetReturnProperty();
};

class UScriptStruct : public UStruct {
    DECLARE_CLASS(UScriptStruct, UStruct, UObject, 0x10000000, "Core", "Engine")

    FString DefaultStructPropText{NoInit}; // 0x8c
    DWORD StructFlags;                     // 0x98
    TArray<BYTE> StructDefaults{NoInit};   // 0x9c

    static constexpr DWORD STRUCT_Native = 0x1;
    static constexpr DWORD STRUCT_ExportWhole = 0x10; // text has all members, also the ones left at their default
    static constexpr DWORD STRUCT_Immutable = 0x20; // always stored whole and in order

    UScriptStruct() = default;

    void FinishDestroy() override;
    void Serialize(FArchive& ar) override;
    void PropagateStructDefaults() override;
    // makes room for the default values, all zero
    void AllocateStructDefaults();
};

class UEnum : public UField {
    DECLARE_CLASS(UEnum, UField, UStruct, 0x10000000, "Core", "Engine")

    TArray<FName> Names{NoInit}; // 0x44, the last one counts the others

    UEnum() = default;
    void Serialize(FArchive& ar) override;
};

class UConst : public UField {
    DECLARE_CLASS(UConst, UField, UStruct, 0x10000000, "Core", "Engine")

    FString Value{NoInit}; // 0x44

    UConst() = default;
    void Serialize(FArchive& ar) override;
};

#include "UnProp.h"

class UPackage : public UObject {
    DECLARE_CLASS(UPackage, UObject, UObject, 0x10000000, "Core", "Engine")

    UBOOL bDirty;                        // 0x3c
    UBOOL HasBeenFullyLoaded;            // 0x40
    UBOOL ShouldFindExportsInMemoryFirst; // 0x48
    FName FolderName{NoInit};            // 0x4c
    FLOAT LoadTime = 0.f;                // 0x58, seconds from the start to the end of an async load
    FGuid Guid;                          // 0x5c
    INT FileSize;                        // 0x6c
    TArray<UObject*> NetObjects{NoInit}; // 0x70
    INT CurrentNumNetObjects;            // 0x7c
    TArray<INT> GenerationNetObjectCount{NoInit};  // 0x80
    FName ForcedExportBasePackageName{NoInit};     // 0x8c, the file it was stored in
    DWORD PackageFlags;                  // 0x94

    static constexpr DWORD PKG_ServerSideOnly = 0x4;
    static constexpr DWORD PKG_Cooked = 0x8;
    static constexpr DWORD PKG_PlayInEditor = 0x100000;

    // makes room for its net objects. for a package stored inside an other one give the number of its export.
    void InitNetInfo(ULinkerLoad* linker, INT exportIndex = -1); // 82410870
    void AddNetObject(UObject* object);
    void RemoveNetObject(UObject* object);
    // takes the net indices away from an object and all inside it
    void ClearAllNetObjectsInside(UObject* outer);
    void SetDirtyFlag(UBOOL dirty);

    static TArray<UPackage*> NetPackages; // 82c0ca98
};

// left where an object was before it was renamed (0x40 bytes)
class UObjectRedirector : public UObject {
    DECLARE_CLASS(UObjectRedirector, UObject, UObject, 0x10000000, "Core", "Engine")

    UObject* DestinationObject; // 0x3c

    void StaticConstructor();
    void Serialize(FArchive& ar) override;
};

// told about changes to objects. this one ignores them, 820d36fc. only the slot used so far is named.
class FObjectPropagator {
public:
    virtual ~FObjectPropagator() = default;
    virtual void OnObjectRename(UObject* object, const TCHAR* name) {} // 0x10
};
extern FObjectPropagator* GObjectPropagator; // 82bbdeb0 is the object itself

// told when objects gain and lose their network index
class FNetObjectNotify {
public:
    virtual ~FNetObjectNotify(); // 82410698
    virtual void NotifyNetPackageAdded(UPackage* package) = 0;
    virtual void NotifyNetPackageRemoved(UPackage* package) = 0;
    virtual void NotifyNetObjectRemoved(UObject* object) = 0;
};
extern FNetObjectNotify* GNetObjectNotify; // 82bfa2d8

// keeps the old state of objects while the editor changes them
class FTransactionBase {
public:
    virtual void SaveObject(UObject* object) = 0;
};
extern FTransactionBase* GUndo; // 82bed1f4

inline DWORD GetTypeHash(const UObject* object) { return object ? static_cast<DWORD>(object->Index) : 0; }

// what a group of objects made from one template needs to find the copies of its subobjects (0x48 bytes)
struct FObjectInstancingGraph {
    UObject* SourceRoot = nullptr;      // 0x00
    UObject* DestinationRoot = nullptr; // 0x04
    UObject* SubobjectRoot = nullptr;   // 0x08
    UBOOL CreatingArchetype = 0;        // 0x0c
    UBOOL UpdatingArchetype = 0;        // 0x10
    UBOOL InstanceComponents = 1;       // 0x14
    UBOOL Field18 = 1;
    UBOOL Field1C = 0;
    TMap<UObject*, UObject*> SourceToDestinationMap; // 0x20
    TMap<UObject*, UObject*> ComponentMap;           // 0x34, copies of components by their template

    void SetDestinationRoot(UObject* destination, UObject* source);
    UBOOL IsCreatingArchetype(UBOOL userOnly) const { return CreatingArchetype && (!userOnly || !Field1C); } // 82411c58
    void AddComponent(UObject* source, UObject* copy);
    // the copies that are inside an object of the destination
    void RetrieveObjectInstances(UObject* searchOuter, TArray<UObject*>& instances) const; // 82411b18
    // stands for: keep the component there is
    static UComponent* KeepComponent() { return reinterpret_cast<UComponent*>(static_cast<intptr_t>(-1)); }
    // the copy of a component for owner
    UComponent* GetInstancedComponent(UComponent* source, UComponent* current, UObject* owner);
};

// the name of the template a component was made from, or its own
FName TemplateNameOf(const UComponent* component); // 824113f8

// finds the components in and under an object (0x88 bytes, 820d35f8)
class FComponentCollector : public FArchive {
public:
    // 822b76c0
    FComponentCollector(TArray<UComponent*>& components, UObject* limitOuter, UBOOL directOnly, UBOOL recursive);
    using FArchive::operator<<;
    FArchive& operator<<(UObject*& object) override; // 822b7740

private:
    TArray<UComponent*>& Components; // 0x6c
    TArray<UObject*> Visited;        // 0x70
    UObject* LimitOuter;             // 0x7c
    UBOOL DirectOnly;                // 0x80
    UBOOL Recursive;                 // 0x84
};

// keeps the values of objects while the object they take their defaults from changes
// keeps the values of objects in memory and gives them back after their defaults have changed (0x1ac bytes, 820f1a40)
class FReloadObjectArc : public FArchive {
public:
    FReloadObjectArc() : Writer(Bytes) {} // 823632b8
    ~FReloadObjectArc() override;         // 8242f2b0

    void SerializeObject(UObject* object); // 8242f450

    using FArchive::operator<<;
    FArchive& operator<<(UObject*& object) override; // 8242f6e8
    FArchive& operator<<(FName& name) override;      // 8242f608
    void Serialize(void* data, INT length) override; // 823633f0
    INT Tell() override;                             // 82363438
    INT TotalSize() override { return Bytes.Num(); } // 82363470
    void Seek(INT position) override;                // 82363478

protected:
    void SetRootObject(UObject* root); // 8242f348
    void LoadObject(UObject* object);

    INT ReadOffset = 0;                  // 0x68 of the reader at 0x6c
    FMemoryWriter Writer;                // 0xe0
    TArray<BYTE> Bytes;                  // 0x154
    TArray<UObject*> CompleteObjects;    // 0x160, saved with their values
    TArray<UObject*> ReferencedObjects;  // 0x16c, only pointed at
    TArray<UObject*> SavedObjects;       // 0x178
    TArray<UObject*> LoadedObjects;      // 0x184
    TMap<UObject*, INT> ObjectMap;       // 0x190, where the values of an object start
    UObject* RootObject = nullptr;       // 0x1a4
    FObjectInstancingGraph* InstanceGraph = nullptr; // 0x1a8
};
extern FReloadObjectArc* GReloadObjectArc; // 82bf5260

// passes events on to the devices that asked for them. (0x250 bytes, 820bc298)
class FCallbackEvent : public FCallbackEventDevice {
public:
    void Send(DWORD type, const TCHAR* text, UObject* object) override;                // 82214750
    void Send(DWORD type, class FViewport* viewport, DWORD message) override;          // 822146d0
    void Send(DWORD type, UObject* object) override;                                   // 82214658
    void Send(DWORD type, class FEdMode* mode) override;                               // 822145e0
    void Send(DWORD type, const FVector& position) override;                           // 82214568
    void Send(DWORD type, DWORD flag) override;                                        // 822144f0
    void Send(DWORD type) override;                                                    // 82214480
    virtual void Register(DWORD type, FCallbackEventDevice* device) { Devices[type].AddItem(device); } // 0x20, 82214370
    virtual void Unregister(DWORD type, FCallbackEventDevice* device);                 // 0x24, 822143e8
    virtual void UnregisterAll(FCallbackEventDevice* device);                          // 0x28, 82214428

private:
    static constexpr DWORD EventCount = 49;
    template <class... Args> void SendToAll(DWORD type, Args... args);
    TArray<FCallbackEventDevice*> Devices[EventCount]; // 0x04
};
extern FCallbackEvent* GCallbackEvent; // 82bed200

// told what script does, for a debugger
class FScriptDebugger {
public:
    virtual ~FScriptDebugger() = default;
    virtual void DebugInfo(const UObject* object, const FFrame* frame, BYTE opcode, INT line, INT position) = 0; // 0x04
    virtual void NotifyBeginTick() = 0;                    // 0x08
    virtual void NotifyGC() = 0;                           // 0x0c
    virtual void NotifyAccessedNone() = 0;                 // 0x10
    virtual UBOOL NotifyAssertionFailed(INT line) = 0;     // 0x14, 1 when it needs no message
};
extern FScriptDebugger* GDebugger; // 82bf5264
enum EDebugInfo : BYTE { DI_NewStack = 0x23, DI_PrevStack = 0x33 };

// where the script of an object is, and its state
struct FStateFrame : FFrame {
    UState* StateNode;        // 0x20
    QWORD ProbeMask;          // 0x24
    INT LatentAction;         // 0x2c
    // a state that waits for the one above it to be popped
    struct FPushedState {
        UState* State;
        UStruct* Node;
        BYTE* Code;
    };
    TArray<FPushedState> StateStack; // 0x30

    explicit FStateFrame(UObject* object);
};

// walks the live objects of a class
class FObjectIterator {
public:
    explicit FObjectIterator(UClass* c = UObject::StaticClass()) : Class(c), Index(-1) { Advance(); }
    void operator++() { Advance(); }
    explicit operator bool() const { return Index < UObject::GObjObjects.Num(); }
    UObject* operator*() const { return UObject::GObjObjects(Index); }
    UObject* operator->() const { return **this; }

private:
    void Advance();

    UClass* Class;
    INT Index;
};

// walks the fields of a kind in a struct and then in its supers. Flag is the class flag of the kind, 0 when it has none.
template <class T, DWORD Flag>
class TFieldIterator {
public:
    explicit TFieldIterator(UStruct* owner) : Struct(owner), Field(owner ? owner->Children : nullptr) { Settle(); }
    void operator++()
    {
        Field = Field->Next;
        Settle();
    }
    explicit operator bool() const { return Field != nullptr; }
    T* operator*() const { return static_cast<T*>(Field); }
    T* operator->() const { return **this; }

private:
    void Settle()
    {
        while (Struct) {
            for (; Field; Field = Field->Next)
                if (Flag ? Field->Class->HasAnyClassFlags(Flag) : Field->IsA(T::StaticClass()))
                    return;
            Struct = Struct->GetInheritanceSuper();
            if (Struct)
                Field = Struct->Children;
        }
    }

    UStruct* Struct;
    UField* Field;
};
using FPropertyIterator = TFieldIterator<UProperty, CLASS_IsAUProperty>;
using FFunctionIterator = TFieldIterator<UFunction, CLASS_IsAUFunction>;
using FStateIterator = TFieldIterator<UState, CLASS_IsAUState>;

template <class T, DWORD Flag>
T* UStruct::FindField(FName name)
{
    for (TFieldIterator<T, Flag> it(this); it; ++it)
        if (it->GetFName() == name)
            return *it;
    return nullptr;
}

template <class T, DWORD Flag>
T* UStruct::FindField(const TCHAR* name)
{
    const FName found(name, FNAME_Find);
    return found == NAME_None ? nullptr : FindField<T, Flag>(found);
}

class USystem;
extern USystem* GSys;            // 82bed208
extern DWORD GUglyHackFlags;     // 82bf5228
extern UBOOL GIsReplacingObject; // 82bf5248
extern UBOOL GIsCriticalError;   // 82bf5234, the game stops with an error
extern UBOOL GIsAffectingClassDefaultObject; // 82bf5254
extern UBOOL GIsGarbageCollecting; // 82bf5244
extern UBOOL GIsPurgingObject;     // 82bf7aa8
extern UBOOL GIsInitialLoad;     // 82bb84c8, until the engine has started
extern UBOOL GIsUnattended;      // 82bf524c, nobody answers questions
extern UBOOL GIsCooking;         // 82bf7a84
extern UBOOL GIsAsyncLoading;    // 82bf7a88
extern UBOOL GIsPlayInEditor;    // 82bf7a90
extern UBOOL GIsGame;            // 82bf7a94, not an editor or a commandlet
// called before and after a garbage collection
extern void (*GPreGarbageCollectionCallbacks[10])();
extern void (*GPostGarbageCollectionCallbacks[10])();
// in the language of the game
extern TCHAR GTrueText[64];  // 82bb82c0
extern TCHAR GFalseText[64]; // 82bb8340
extern TCHAR GYesText[64];   // 82bb81c0
extern TCHAR GNoText[64];    // 82bb8240
extern TCHAR GNoneText[64];  // 82bb83c0
extern UBOOL GUseSeekFreePackageMap;         // 82bf7aa4
extern UBOOL GIsClient;          // 82bf522c
extern UBOOL GIsServer;          // 82bf5230
extern UProperty* GSerializedProperty; // 82bed210
