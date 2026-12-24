// script structs and native classes of UnrealScriptTest. written by tools/gen_classes.py, do not edit.
#pragma once

#include "GameFrameworkClasses.h"
#include "UnrealScriptTestTypes.h"

class ACTComplexNestRoot;
class ACTInheritTestRoot;
class ACTNoNestRoot;
class ACTSimpleNestRoot;
class AComponentTestActorBase;
class UCTComplexNestChild;
class UCTComplexNestGrandchild;
class UCTComplexNestParent;
class UCTNoNesting;
class UCTSimpleNestChild;
class UCTSimpleNestObject;
class UCTSimpleNestParent;
class UTest0002_InterfaceNative;
class UTest0010_NativeObject;
class UTest0011_NativeObjectBoolOrder;
class UTestClassBase;
class UTestComponentsBase;

struct FComplexNestStruct
{
    class UCTSimpleNestObject* ComplexNestStructObject;
    TArray<class UCTSimpleNestObject*> ComplexNestStructObjectArray;

    FComplexNestStruct() = default;
    FComplexNestStruct(ENoInit) : ComplexNestStructObjectArray(NoInit) {}
};

struct FConstructorStructString
{
    FString StringNeedCtor;
    INT IntNoCtor;
    FScriptInterface InterfaceVar;

    FConstructorStructString() = default;
    FConstructorStructString(ENoInit) : StringNeedCtor(NoInit) {}
};

struct FConstructorStructArray
{
    INT IntNoCtor;
    TArray<FString> StringArrayNeedCtor;

    FConstructorStructArray() = default;
    FConstructorStructArray(ENoInit) : StringArrayNeedCtor(NoInit) {}
};

struct FConstructorStructCombo
{
    FLOAT FloatNoCtor;
    TArray<FString> StringArrayNeedCtor;
    FString StringNeedCtor;
    INT IntNoCtor;

    FConstructorStructCombo() = default;
    FConstructorStructCombo(ENoInit) : StringArrayNeedCtor(NoInit), StringNeedCtor(NoInit) {}
};

struct FNoCtorProps
{
    INT Foo1;
    BITFIELD Foo2 : 1;
    FLOAT Foo3;
};

struct FMyFirstStruct
{
    INT MyFirstInt;
    FLOAT MyFirstFloat;
    FString MyFirstString;

    FMyFirstStruct() = default;
    FMyFirstStruct(ENoInit) : MyFirstString(NoInit) {}
};

struct FTest0010_NativeObjectMyStruct : FMyFirstStruct
{
    alignas(FMyFirstStruct) BYTE AfterSuper[0];
    INT MyInt;
    FLOAT MyFloat;
    FString MyStrings[5];

    FTest0010_NativeObjectMyStruct() = default;
    FTest0010_NativeObjectMyStruct(ENoInit) : FMyFirstStruct(NoInit), MyStrings{NoInit, NoInit, NoInit, NoInit, NoInit} {}
};

class AComponentTestActorBase : public AActor
{
    DECLARE_CLASS(AComponentTestActorBase, AActor, UObject, 0x1, "UnrealScriptTest", "Engine")

};

class UTestComponentsBase : public UActorComponent
{
    DECLARE_CLASS(UTestComponentsBase, UActorComponent, UObject, 0x0, "UnrealScriptTest", "Engine")

    INT UnmodifiedInt;
    FLOAT ModifiedFloat;
};

class UCTComplexNestChild : public UTestComponentsBase
{
    DECLARE_CLASS(UCTComplexNestChild, UTestComponentsBase, UObject, 0x0, "UnrealScriptTest", "Engine")

    class UCTComplexNestGrandchild* UnmodifiedGrandChild_Defined_SingleRef;
    class UCTComplexNestGrandchild* UnmodifiedGrandChild_Defined_MultipleRef;
    class UCTComplexNestGrandchild* ModifiedGrandChild_Defined_SingleRef;
    class UCTComplexNestGrandchild* ModifiedGrandChild_Defined_MultipleRef;
    class UCTComplexNestGrandchild* UnmodifiedGrandChild_NotDefined_SingleRef;
    class UCTComplexNestGrandchild* UnmodifiedGrandChild_NotDefined_MultipleRef;
    class UCTComplexNestGrandchild* ModifiedGrandChild_NotDefined_SingleRef;
    class UCTComplexNestGrandchild* ModifiedGrandChild_NotDefined_MultipleRef;
    TArray<class UCTComplexNestGrandchild*> UnmodifiedGrandChild_Defined_Array{NoInit};
    TArray<class UCTComplexNestGrandchild*> ModifiedGrandChild_Defined_Array{NoInit};
    TArray<class UCTComplexNestGrandchild*> UnmodifiedGrandChild_Undefined_Array{NoInit};
    TArray<class UCTComplexNestGrandchild*> ModifiedGrandChild_Undefined_Array{NoInit};
};

class UCTComplexNestGrandchild : public UTestComponentsBase
{
    DECLARE_CLASS(UCTComplexNestGrandchild, UTestComponentsBase, UObject, 0x0, "UnrealScriptTest", "Engine")

};

class UCTComplexNestParent : public UTestComponentsBase
{
    DECLARE_CLASS(UCTComplexNestParent, UTestComponentsBase, UObject, 0x0, "UnrealScriptTest", "Engine")

    class UCTComplexNestChild* UnmodifiedChild_Defined_SingleRef;
    class UCTComplexNestChild* UnmodifiedChild_Defined_MultipleRef;
    class UCTComplexNestChild* ModifiedChild_Defined_SingleRef;
    class UCTComplexNestChild* ModifiedChild_Defined_MultipleRef;
    class UCTComplexNestChild* UnmodifiedChild_NotDefined_SingleRef;
    class UCTComplexNestChild* UnmodifiedChild_NotDefined_MultipleRef;
    class UCTComplexNestChild* ModifiedChild_NotDefined_SingleRef;
    class UCTComplexNestChild* ModifiedChild_NotDefined_MultipleRef;
    TArray<class UCTComplexNestChild*> UnmodifiedChild_Defined_Array{NoInit};
    TArray<class UCTComplexNestChild*> ModifiedChild_Defined_Array{NoInit};
    TArray<class UCTComplexNestChild*> UnmodifiedChild_Undefined_Array{NoInit};
    TArray<class UCTComplexNestChild*> ModifiedChild_Undefined_Array{NoInit};
};

class UTestClassBase : public UObject
{
    DECLARE_CLASS(UTestClassBase, UObject, UObject, 0x1, "UnrealScriptTest", "Engine")

};

class UCTSimpleNestChild : public UTestComponentsBase
{
    DECLARE_CLASS(UCTSimpleNestChild, UTestComponentsBase, UObject, 0x0, "UnrealScriptTest", "Engine")

};

class UCTSimpleNestObject : public UTestClassBase
{
    DECLARE_CLASS(UCTSimpleNestObject, UTestClassBase, UObject, 0x0, "UnrealScriptTest", "Engine")

    class UCTSimpleNestChild* InnerComponent;
};

class ACTComplexNestRoot : public AComponentTestActorBase
{
    DECLARE_CLASS(ACTComplexNestRoot, AComponentTestActorBase, UObject, 0x0, "UnrealScriptTest", "Engine")

    class UCTSimpleNestObject* SimpleNestObject;
    FComplexNestStruct SimpleNestObjectStruct{NoInit};
};

class ACTInheritTestRoot : public AComponentTestActorBase
{
    DECLARE_CLASS(ACTInheritTestRoot, AComponentTestActorBase, UObject, 0x0, "UnrealScriptTest", "Engine")

};

class UCTNoNesting : public UTestComponentsBase
{
    DECLARE_CLASS(UCTNoNesting, UTestComponentsBase, UObject, 0x0, "UnrealScriptTest", "Engine")

};

class ACTNoNestRoot : public AComponentTestActorBase
{
    DECLARE_CLASS(ACTNoNestRoot, AComponentTestActorBase, UObject, 0x0, "UnrealScriptTest", "Engine")

    class UCTNoNesting* UnmodifiedComponent_SingleRef;
    class UCTNoNesting* ModifiedComponent_SingleRef;
    class UCTNoNesting* UnmodifiedComponent_MultipleRef;
    class UCTNoNesting* ModifiedComponent_MultipleRef;
    TArray<class UCTNoNesting*> UnmodifiedComponent_Array{NoInit};
    TArray<class UCTNoNesting*> ModifiedComponent_Array{NoInit};
};

class UCTSimpleNestParent : public UTestComponentsBase
{
    DECLARE_CLASS(UCTSimpleNestParent, UTestComponentsBase, UObject, 0x0, "UnrealScriptTest", "Engine")

    class UCTSimpleNestChild* UnmodifiedChild_Defined_SingleRef;
    class UCTSimpleNestChild* UnmodifiedChild_Defined_MultipleRef;
    class UCTSimpleNestChild* ModifiedChild_Defined_SingleRef;
    class UCTSimpleNestChild* ModifiedChild_Defined_MultipleRef;
    class UCTSimpleNestChild* UnmodifiedChild_NotDefined_SingleRef;
    class UCTSimpleNestChild* UnmodifiedChild_NotDefined_MultipleRef;
    class UCTSimpleNestChild* ModifiedChild_NotDefined_SingleRef;
    class UCTSimpleNestChild* ModifiedChild_NotDefined_MultipleRef;
    TArray<class UCTSimpleNestChild*> UnmodifiedChild_Defined_Array{NoInit};
    TArray<class UCTSimpleNestChild*> ModifiedChild_Defined_Array{NoInit};
    TArray<class UCTSimpleNestChild*> UnmodifiedChild_Undefined_Array{NoInit};
    TArray<class UCTSimpleNestChild*> ModifiedChild_Undefined_Array{NoInit};
};

class ACTSimpleNestRoot : public AComponentTestActorBase
{
    DECLARE_CLASS(ACTSimpleNestRoot, AComponentTestActorBase, UObject, 0x0, "UnrealScriptTest", "Engine")

    class UCTSimpleNestParent* UnmodifiedNestParent_SingleRef;
    class UCTSimpleNestParent* ModifiedNestParent_SingleRef;
    class UCTSimpleNestParent* UnmodifiedNestParent_MultipleRef;
    class UCTSimpleNestParent* ModifiedNestParent_MultipleRef;
    TArray<class UCTSimpleNestParent*> UnmodifiedNestParent_Array{NoInit};
    TArray<class UCTSimpleNestParent*> ModifiedNestParent_Array{NoInit};
};

class UTest0002_InterfaceNative : public UInterface
{
    DECLARE_CLASS(UTest0002_InterfaceNative, UInterface, UObject, 0x4001, "UnrealScriptTest", "Engine")

};

template <> inline constexpr size_t SuperAlignment<UObject, UTest0010_NativeObject> = alignof(void*);
class UTest0010_NativeObject : public UObject, public ITest0002_InterfaceNative
{
    DECLARE_CLASS(UTest0010_NativeObject, UObject, UObject, 0x0, "UnrealScriptTest", "Engine")

    UObject* GetUObjectInterfaceTest0002_InterfaceNative() override { return this; } // 8237a4e0
    void TestNativeFunction(UBOOL bBoolParm) override; // 8247e290
    void eventTestInterfaceEvent(UObject* objParam) override; // 8247d668
    void eventTest01_CallEventWithStruct(FNoCtorProps noCtor, const FConstructorStructString& stringParm, const FConstructorStructArray& arrayParm, const FConstructorStructCombo& comboParm, UBOOL bPaddingBool); // 8247d6c8
    void PerformNativeTest(INT testNumber); // 8247e338
    void PerformDoubleLinkedListTest(); // 8247e6b0
    FScriptInterface InterfaceMember;
    TArray<FScriptInterface> InterfaceArray{NoInit};
    FConstructorStructString DefaultStringStruct{NoInit};
    FConstructorStructArray DefaultArrayStruct{NoInit};
    FConstructorStructCombo DefaultComboStruct{NoInit};
    TArray<FTest0010_NativeObjectMyStruct> MyArray{NoInit};

    void execTestNativeFunction(FFrame& Stack, RESULT_DECL);
    void execTest02_PassNativeInterfaceToNativeFunction(FFrame& Stack, RESULT_DECL);
    void execPerformNativeTest(FFrame& Stack, RESULT_DECL);
};

class UTest0011_NativeObjectBoolOrder : public UObject
{
    DECLARE_CLASS(UTest0011_NativeObjectBoolOrder, UObject, UObject, 0x0, "UnrealScriptTest", "Engine")

    virtual void PerformBoolOrderTest(); // 0xc8, 8247eef8
    virtual UBOOL NativeTestBoolOrderFunction(UBOOL boolParm) { return boolParm; } // 0xcc, 8247ef50
    BITFIELD bMemberBoolA : 1;
    BITFIELD bMemberBoolB : 1;
    BITFIELD bMemberBoolC : 1;

    void execNativeTestBoolOrderFunction(FFrame& Stack, RESULT_DECL);
    void execPerformBoolOrderTest(FFrame& Stack, RESULT_DECL);
};
