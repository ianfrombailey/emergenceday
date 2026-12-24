// the names of the events native code of the script tests sends.
#include "UnrealScriptTestNames.h"

FName UNREALSCRIPTTEST_NativeTestBoolOrderEvent(NoInit);
FName UNREALSCRIPTTEST_Test01_CallEventWithStruct(NoInit);
FName UNREALSCRIPTTEST_Test03_CallEventWithNativeInterface(NoInit);
FName UNREALSCRIPTTEST_Test05_StructInheritance(NoInit);
FName UNREALSCRIPTTEST_TestInterfaceEvent(NoInit);

// 8247e170
void AutoInitializeNamesUnrealScriptTest()
{
    UNREALSCRIPTTEST_NativeTestBoolOrderEvent = FName(TEXT("NativeTestBoolOrderEvent"));
    UNREALSCRIPTTEST_Test01_CallEventWithStruct = FName(TEXT("Test01_CallEventWithStruct"));
    UNREALSCRIPTTEST_Test03_CallEventWithNativeInterface = FName(TEXT("Test03_CallEventWithNativeInterface"));
    UNREALSCRIPTTEST_Test05_StructInheritance = FName(TEXT("Test05_StructInheritance"));
    UNREALSCRIPTTEST_TestInterfaceEvent = FName(TEXT("TestInterfaceEvent"));
}
