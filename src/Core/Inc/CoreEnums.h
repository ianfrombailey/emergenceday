// script enums of Core's native classes. written by tools/gen_enums.py, do not edit.
#pragma once

// DistributionVector
enum EDistributionVectorLockFlags
{
    EDVLF_None = 0,
    EDVLF_XY = 1,
    EDVLF_XZ = 2,
    EDVLF_YZ = 3,
    EDVLF_XYZ = 4,
    EDVLF_MAX = 5,
};

// DistributionVector
enum EDistributionVectorMirrorFlags
{
    EDVMF_Same = 0,
    EDVMF_Different = 1,
    EDVMF_Mirror = 2,
    EDVMF_MAX = 3,
};

// Object
enum EAxis
{
    AXIS_NONE = 0,
    AXIS_X = 1,
    AXIS_Y = 2,
    AXIS_BLANK = 3,
    AXIS_Z = 4,
    AXIS_MAX = 5,
};

// Object
enum EInputEvent
{
    IE_Pressed = 0,
    IE_Released = 1,
    IE_Repeat = 2,
    IE_DoubleClick = 3,
    IE_Axis = 4,
    IE_MAX = 5,
};

// Object
enum EInterpCurveMode
{
    CIM_Linear = 0,
    CIM_CurveAuto = 1,
    CIM_Constant = 2,
    CIM_CurveUser = 3,
    CIM_CurveBreak = 4,
    CIM_MAX = 5,
};

// Object
enum ETickingGroup
{
    TG_PreAsyncWork = 0,
    TG_DuringAsyncWork = 1,
    TG_PostAsyncWork = 2,
    TG_MAX = 3,
};
