// natives that do nothing in the shipped game. the linker made one function of those that are equal.
#include "EngineClasses.h"
#include "UnClass.h"

// 82299000
void AFileWriter::execCloseFile(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
}

// 82299000
void AWorldInfo::execVerifyNavList(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
}

// 821d8710
void AWorldInfo::execIsDemoBuild(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = 0;
}
