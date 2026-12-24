// the names of the events native code of the script tests sends.
#pragma once

#include "UnNames.h"

extern FName UNREALSCRIPTTEST_NativeTestBoolOrderEvent;
extern FName UNREALSCRIPTTEST_Test01_CallEventWithStruct;
extern FName UNREALSCRIPTTEST_Test03_CallEventWithNativeInterface;
extern FName UNREALSCRIPTTEST_Test05_StructInheritance;
extern FName UNREALSCRIPTTEST_TestInterfaceEvent;

void AutoInitializeNamesUnrealScriptTest();
