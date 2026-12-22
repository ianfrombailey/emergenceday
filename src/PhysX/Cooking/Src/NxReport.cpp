#include "IceCore.h"
#include "NxFoundation.h"

// 828fc348
bool IceError(const char* message, const char* file, u32 line)
{
    NxReportError(NXE_INVALID_OPERATION, file, static_cast<int>(line), 0, message);
    return false;
}
