// the natives and classes of UnrealScriptTest. written by tools/gen_registrants.py, do not edit.
#include "UnClass.h"
#include "UnrealScriptTestClasses.h"

static const FNativeFunction UnrealScriptTestNatives[] = {
    { "intUTest0011_NativeObjectBoolOrderexecNativeTestBoolOrderFunction", -1, static_cast<Native>(&UTest0011_NativeObjectBoolOrder::execNativeTestBoolOrderFunction) },
    { "intUTest0011_NativeObjectBoolOrderexecPerformBoolOrderTest", -1, static_cast<Native>(&UTest0011_NativeObjectBoolOrder::execPerformBoolOrderTest) },
    { "intUTest0010_NativeObjectexecTestNativeFunction", -1, static_cast<Native>(&UTest0010_NativeObject::execTestNativeFunction) },
    { "intUTest0010_NativeObjectexecTest02_PassNativeInterfaceToNativeFunction", -1, static_cast<Native>(&UTest0010_NativeObject::execTest02_PassNativeInterfaceToNativeFunction) },
    { "intUTest0010_NativeObjectexecPerformNativeTest", -1, static_cast<Native>(&UTest0010_NativeObject::execPerformNativeTest) },
    {}, // the end
};

static const void* FindUnrealScriptTestNative(const char* name) { return FindNative(UnrealScriptTestNatives, name); }

void AutoInitializeRegistrantsUnrealScriptTest(INT& lookup)
{
    RegisterNatives(UnrealScriptTestNatives);
    GNativeLookups[lookup++] = FindUnrealScriptTestNative;
    AComponentTestActorBase::StaticClass();
    UTestComponentsBase::StaticClass();
    UCTComplexNestChild::StaticClass();
    UCTComplexNestGrandchild::StaticClass();
    UCTComplexNestParent::StaticClass();
    UTestClassBase::StaticClass();
    UCTSimpleNestChild::StaticClass();
    UCTSimpleNestObject::StaticClass();
    ACTComplexNestRoot::StaticClass();
    ACTInheritTestRoot::StaticClass();
    UCTNoNesting::StaticClass();
    ACTNoNestRoot::StaticClass();
    UCTSimpleNestParent::StaticClass();
    ACTSimpleNestRoot::StaticClass();
    UTest0002_InterfaceNative::StaticClass();
    UTest0010_NativeObject::StaticClass();
    UTest0011_NativeObjectBoolOrder::StaticClass();
}
