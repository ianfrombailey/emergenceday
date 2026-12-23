// natives that do nothing in the shipped game. the linker made one function of those that are equal.
#include "WarfareGameClasses.h"
#include "UnClass.h"

// 82299000
void UVince::execTerminate(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
}

// 82299000
void UVince::execCycleLog(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
}

// 82299000
void UVince::execCloseLog(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
}

// 82299000
void UVince::execOpenLog(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
}

// 82316788
void UVinceEvents::execSetVinceOn(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bOn);
    P_FINISH;
}

// 821d8710
void UVinceEvents::execIsVinceOn(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = 0;
}

// 82299000
void UVinceEvents::execRoadieRunStartEvent(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
}

// 82299000
void AWarPC::execPreCacheAnimations(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
}
