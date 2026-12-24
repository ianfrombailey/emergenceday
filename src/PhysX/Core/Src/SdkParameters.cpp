#include "SdkParameters.h"

#include "NxFoundation.h"
#include "PxdBroadPhase.h"
#include "PxdConstraint.h"

#define SDK_FILE NX_SOURCE_FILE("Core\\Software\\src\\PhysicsSDK.cpp")

NxReal GNxSdkParameters[128];
u32 GNxSdkParameterChanges = 0;

namespace
{
struct Range
{
    NxReal min;
    NxReal max;
};

Range GetRange(u32 parameter)
{
    if (parameter == NX_BOUNCE_THRESHOLD)
        return {-NX_MAX_REAL, 0.0f};
    return {0.0f, parameter >= 66 && parameter <= 69 ? 1.0f : NX_MAX_REAL};
}
}

namespace
{
// 82965058
void* AllocateForLowLevel(size_t size, const char*, int) { return GNxAllocator->malloc(size, 0x68); }

// 82965080
void* AllocateForLowLevelDebug(size_t size, const char* file, int line)
{
    return GNxAllocator->mallocDEBUG(size, file, line, "LowLevel", 0x69);
}

// 829650b8
void FreeForLowLevel(void* memory, const char*, int)
{
    if (memory)
        GNxAllocator->free(memory);
}

// 829650e8: every level becomes an internal error.
void ReportLowLevelError(int, const char* message) { NxReportError(NXE_INTERNAL_ERROR, SDK_FILE, 0x150, nullptr, "%s", message); }
}

void NxConnectLowLevel()
{
    PxdCallbacks callbacks;
    callbacks.Allocate = AllocateForLowLevel;
    callbacks.Free = FreeForLowLevel;
    callbacks.AllocateDebug = AllocateForLowLevelDebug;
    callbacks.FreeDebug = FreeForLowLevel;
    callbacks.Error = ReportLowLevelError;
    PxdSetCallbacks(callbacks);
}

void NxResetSdkParameters()
{
    static constexpr struct
    {
        u32 parameter;
        NxReal value;
    } defaults[] = {
        {NX_PENALTY_FORCE, 0.8f}, {NX_SKIN_WIDTH, 0.025f},
        // the squares of 0.15 and 0.14.
        {NX_DEFAULT_SLEEP_LIN_VEL_SQUARED, 0.0225f}, {NX_DEFAULT_SLEEP_ANG_VEL_SQUARED, 0.0196f},
        {NX_BOUNCE_THRESHOLD, -2.0f}, {NX_DYN_FRICT_SCALING, 1.0f}, {NX_STA_FRICT_SCALING, 1.0f}, {NX_MAX_ANGULAR_VELOCITY, 7.0f},
        {65, 1.0f}, {66, 1.0f}, {67, 1.0f}, {70, 0.01f}, {72, 0.001f}, {73, 5.0f}, {74, 10.0f},
    };
    for (u32 i = 0; i < NX_PARAMS_NUM_VALUES; ++i)
        GNxSdkParameters[i] = 0.0f;
    for (const auto& entry : defaults)
        GNxSdkParameters[entry.parameter] = entry.value;
}

bool NxSetSdkParameter(NxParameter parameter, NxReal value)
{
    // the console counts refused changes too.
    ++GNxSdkParameterChanges;
    if (parameter == NX_MIN_SEPARATION_FOR_PENALTY)
    {
        parameter = NX_SKIN_WIDTH;
        value *= -0.5f;
    }
    else if (parameter >= NX_PARAMS_NUM_VALUES)
    {
        NxReportError(NXE_INVALID_PARAMETER, SDK_FILE, 0x196, nullptr, "setParameter: parameter value out of range.");
        return false;
    }
    const Range range = GetRange(parameter);
    if (!(range.min <= value && value <= range.max))
    {
        NxReportError(NXE_INVALID_PARAMETER, SDK_FILE, 0x1aa, nullptr, "setParameter: parameter value out of range.");
        return false;
    }
    GNxSdkParameters[parameter] = value;
    return true;
}

NxReal NxGetSdkParameter(NxParameter parameter)
{
    if (parameter == NX_MIN_SEPARATION_FOR_PENALTY)
        return GNxSdkParameters[NX_SKIN_WIDTH] * -2.0f;
    if (parameter < NX_PARAMS_NUM_VALUES)
        return GNxSdkParameters[parameter];
    NxReportError(NXE_INVALID_PARAMETER, SDK_FILE, 0x1bc, nullptr, "getParameter: param is not an enum.");
    return 0.0f;
}
