// the native half of the tests of the script compiler. what they print is left out of this build.
#include "UnrealScriptTestClasses.h"
#include "UnClass.h"
#include "UnDoubleLinkedList.h"
#include "UnMisc.h"
#include "UnScript.h"

// 8247d460
void UTest0010_NativeObject::execPerformNativeTest(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(testNumber);
    P_FINISH;
    PerformNativeTest(testNumber);
}
// 8247d500
void UTest0010_NativeObject::execTest02_PassNativeInterfaceToNativeFunction(FFrame& Stack, RESULT_DECL)
{
    P_GET_VALUE(FScriptInterface, interfaceParm, {});
    P_FINISH;
}
// 8247d5a8
void UTest0010_NativeObject::execTestNativeFunction(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bBoolParm);
    P_FINISH;
    static_cast<ITest0002_InterfaceNative*>(this)->TestNativeFunction(bBoolParm);
}

// 8247d668
void UTest0010_NativeObject::eventTestInterfaceEvent(UObject* objParam)
{
    struct {
        UObject* ObjParam;
    } parms = { objParam };
    ProcessEvent(FindFunctionChecked(FName(TEXT("TestInterfaceEvent"))), &parms);
}
// 8247d6c8
void UTest0010_NativeObject::eventTest01_CallEventWithStruct(FNoCtorProps noCtor, const FConstructorStructString& stringParm,
    const FConstructorStructArray& arrayParm, const FConstructorStructCombo& comboParm, UBOOL bPaddingBool)
{
    struct {
        FNoCtorProps NoCtor;
        FConstructorStructString StringParm;
        FConstructorStructArray ArrayParm;
        FConstructorStructCombo ComboParm;
        BITFIELD PaddingBool : 1;
    } parms = { noCtor, stringParm, arrayParm, comboParm, bPaddingBool != 0 };
    ProcessEvent(FindFunctionChecked(FName(TEXT("Test01_CallEventWithStruct"))), &parms);
}

// 8247e290
void UTest0010_NativeObject::TestNativeFunction(UBOOL)
{
    ITest0002_InterfaceNative* const self = this;
    InterfaceMember = { this, self };
    self->eventTestInterfaceEvent(this);
    struct {
        FScriptInterface InterfaceParm;
    } parms = { { this, self } };
    ProcessEvent(FindFunctionChecked(FName(TEXT("Test03_CallEventWithNativeInterface"))), &parms);
}

// 8247e6b0
void UTest0010_NativeObject::PerformDoubleLinkedListTest()
{
    TDoubleLinkedList<FString> list;
    list.AddHead(TEXT("Base"));
    for (INT i = 0; i < 10; i++)
        list.AddTail(appItoa(i));
    for (INT i = -1; i > -10; i--)
        list.AddHead(appItoa(i));
    list.InsertNode(TEXT("InsertedNode"), list.FindNode(TEXT("Base")));
    list.RemoveNode(list.FindNode(TEXT("5")));
}

// 8247e338
void UTest0010_NativeObject::PerformNativeTest(INT testNumber)
{
    switch (testNumber) {
    case 1:
        eventTest01_CallEventWithStruct({}, {}, {}, {}, 1);
        eventTest01_CallEventWithStruct({}, DefaultStringStruct, DefaultArrayStruct, DefaultComboStruct, 1);
        break;
    case 2:
        PerformDoubleLinkedListTest();
        break;
    case 3:
        if (void* const address = GetInterfaceAddress(UTest0002_InterfaceNative::StaticClass()))
            static_cast<ITest0002_InterfaceNative*>(address)->TestNativeFunction(1);
        break;
    case 4:
        static_cast<ITest0002_InterfaceNative*>(this)->TestNativeFunction(1);
        static_cast<ITest0002_InterfaceNative*>(this)->TestNativeFunction(1);
        break;
    case 5: {
        FTest0010_NativeObjectMyStruct item;
        item.MyFirstInt = 3;
        item.MyFirstFloat = 1.f;
        item.MyFirstString = TEXT("woyay");
        item.MyInt = 4;
        item.MyFloat = 0.2f;
        item.MyStrings[0] = TEXT("test0");
        item.MyStrings[1] = TEXT("test1");
        item.MyStrings[2] = TEXT("test2");
        MyArray.AddItem(item);
        ProcessEvent(FindFunctionChecked(FName(TEXT("Test05_StructInheritance"))), nullptr);
        break;
    }
    }
}

// 8247dae8
void UTest0011_NativeObjectBoolOrder::execPerformBoolOrderTest(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    PerformBoolOrderTest();
}
// 8247db68
void UTest0011_NativeObjectBoolOrder::execNativeTestBoolOrderFunction(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(boolParm);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = NativeTestBoolOrderFunction(boolParm);
}
// 8247eef8
void UTest0011_NativeObjectBoolOrder::PerformBoolOrderTest()
{
    struct {
        BITFIELD EventBoolParm : 1;
    } parms = { 1 };
    ProcessEvent(FindFunctionChecked(FName(TEXT("NativeTestBoolOrderEvent"))), &parms);
}
