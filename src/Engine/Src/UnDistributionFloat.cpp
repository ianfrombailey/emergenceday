// float distributions: constants, ranges, curves and parameters, with their curve editor side.
#include "EngineEnums.h"
#include "UnInterpCurve.h"
#include "UnParticle.h"
#include <cmath>

// 8238bd20
void CurveSegmentBounds(FLOAT start, FLOAT leaveTangent, FLOAT startTime, FLOAT end, FLOAT arriveTangent, FLOAT endTime, FLOAT& minOut,
                        FLOAT& maxOut, UBOOL isCurve)
{
    minOut = SelectMin(start, end);
    maxOut = SelectMax(start, end);
    if (!isCurve)
        return;
    // the slope is a square function, its roots are the extremes
    const FLOAT a = 6.f * start + 3.f * (leaveTangent + arriveTangent) - 6.f * end;
    const FLOAT b = 6.f * end - (4.f * leaveTangent + 2.f * arriveTangent + 6.f * start);
    const FLOAT discriminant = b * b - 4.f * a * leaveTangent;
    if (!(discriminant > 0.f))
        return;
    const FLOAT root = std::sqrt(discriminant);
    for (const FLOAT alpha : { (root - b) / (2.f * a), (-b - root) / (2.f * a) }) {
        const FLOAT time = (endTime - startTime) * alpha + startTime;
        if (time > startTime && time < endTime) {
            const FLOAT value = CubicInterp(start, leaveTangent, end, arriveTangent, alpha);
            minOut = SelectMin(minOut, value);
            maxOut = SelectMax(maxOut, value);
        }
    }
}

template<class Curve>
static void GetTimeRange(const Curve& curve, FLOAT& minIn, FLOAT& maxIn)
{
    const INT count = curve.Points.Num();
    minIn = count ? curve.Points(0).InVal : 0.f;
    maxIn = count ? curve.Points(count - 1).InVal : 0.f;
}

// ---- constant

// 8251b2a8
FLOAT UDistributionFloatConstant::GetValue(FLOAT, UObject*) { return Constant; }
// 823e2388
INT UDistributionFloatConstant::GetNumKeys() { return 1; }
INT UDistributionFloatConstant::GetNumSubCurves() { return 1; }
// 8251b2b0
FLOAT UDistributionFloatConstant::GetKeyOut(INT, INT) { return Constant; }
FLOAT UDistributionFloatConstant::EvalSub(INT, FLOAT) { return Constant; }
// 8251b2b8
void UDistributionFloatConstant::GetOutRange(FLOAT& minOut, FLOAT& maxOut) { minOut = maxOut = Constant; }
// 8251b2d0
void UDistributionFloatConstant::SetKeyOut(INT, INT, FLOAT value)
{
    Constant = value;
    bIsDirty = 1;
}

// ---- uniform: a random value between two, sub curve 0 is the lowest one

// 8251b678
FLOAT UDistributionFloatUniform::GetValue(FLOAT, UObject*) { return Max + (Min - Max) * DistributionRand(); }
INT UDistributionFloatUniform::GetNumKeys() { return 1; }
// 823820e8
INT UDistributionFloatUniform::GetNumSubCurves() { return 2; }
// 8251b718
FLOAT UDistributionFloatUniform::GetKeyOut(INT sub, INT) { return sub == 0 ? Min : Max; }
FLOAT UDistributionFloatUniform::EvalSub(INT sub, FLOAT) { return sub == 0 ? Min : Max; }
// 8251b6e8
void UDistributionFloatUniform::GetOutRange(FLOAT& minOut, FLOAT& maxOut)
{
    minOut = Min;
    maxOut = Max;
}
// 8251b730: the ends can not pass each other
void UDistributionFloatUniform::SetKeyOut(INT sub, INT, FLOAT value)
{
    if (sub == 0)
        Min = SelectMin(value, Max);
    else
        Max = SelectMax(value, Min);
    bIsDirty = 1;
}

// ---- constant curve

// 8251b2e8
FLOAT UDistributionFloatConstantCurve::GetValue(FLOAT time, UObject*) { return EvalCurve(ConstantCurve, time); }
// 8261db40
INT UDistributionFloatConstantCurve::GetNumKeys() { return ConstantCurve.Points.Num(); }
INT UDistributionFloatConstantCurve::GetNumSubCurves() { return 1; }
// 8251b320
FLOAT UDistributionFloatConstantCurve::GetKeyIn(INT key) { return ConstantCurve.Points(key).InVal; }
// 8251b338
FLOAT UDistributionFloatConstantCurve::GetKeyOut(INT, INT key) { return ConstantCurve.Points(key).OutVal; }
// 8251b358
void UDistributionFloatConstantCurve::GetInRange(FLOAT& minIn, FLOAT& maxIn) { GetTimeRange(ConstantCurve, minIn, maxIn); }
// 8251b3a8
void UDistributionFloatConstantCurve::GetOutRange(FLOAT& minOut, FLOAT& maxOut)
{
    minOut = maxOut = 0.f;
    if (ConstantCurve.Points.Num())
        CalcCurveBounds(ConstantCurve, minOut, maxOut);
}
// 8251b3d0
BYTE UDistributionFloatConstantCurve::GetKeyInterpMode(INT key) { return ConstantCurve.Points(key).InterpMode; }
// 8251b3f0
void UDistributionFloatConstantCurve::GetTangents(INT, INT key, FLOAT& arrive, FLOAT& leave)
{
    arrive = ConstantCurve.Points(key).ArriveTangent;
    leave = ConstantCurve.Points(key).LeaveTangent;
}
// 8251b418
FLOAT UDistributionFloatConstantCurve::EvalSub(INT, FLOAT time) { return EvalCurve(ConstantCurve, time); }
// 8251b450
INT UDistributionFloatConstantCurve::CreateNewKey(FLOAT time)
{
    const INT key = AddCurvePoint(ConstantCurve, time, EvalCurve(ConstantCurve, time));
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
    return key;
}
// 8251b4d0
void UDistributionFloatConstantCurve::DeleteKey(INT key)
{
    ConstantCurve.Points.Remove(key);
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}
// 8251b538
INT UDistributionFloatConstantCurve::SetKeyIn(INT key, FLOAT time)
{
    const INT moved = MoveCurvePoint(ConstantCurve, key, time);
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
    return moved;
}
// 8251b580
void UDistributionFloatConstantCurve::SetKeyOut(INT, INT key, FLOAT value)
{
    ConstantCurve.Points(key).OutVal = value;
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}
// 8251b5e0
void UDistributionFloatConstantCurve::SetKeyInterpMode(INT key, BYTE mode)
{
    ConstantCurve.Points(key).InterpMode = mode;
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}
// 8251b640
void UDistributionFloatConstantCurve::SetTangents(INT, INT key, FLOAT arrive, FLOAT leave)
{
    ConstantCurve.Points(key).ArriveTangent = arrive;
    ConstantCurve.Points(key).LeaveTangent = leave;
    bIsDirty = 1;
}

// ---- uniform curve: a random value between two curves, X is the lowest one

static FLOAT& SubValue(FVector2D& value, INT sub) { return sub == 0 ? value.X : value.Y; }

// 8251b778
FLOAT UDistributionFloatUniformCurve::GetValue(FLOAT time, UObject*)
{
    const FVector2D range = EvalCurve(ConstantCurve, time);
    return range.X + (range.Y - range.X) * DistributionRand();
}
// 8251b820
FVector2D UDistributionFloatUniformCurve::GetMinMaxValue(FLOAT time, UObject*) { return EvalCurve(ConstantCurve, time); }
INT UDistributionFloatUniformCurve::GetNumKeys() { return ConstantCurve.Points.Num(); }
INT UDistributionFloatUniformCurve::GetNumSubCurves() { return 2; }
// 8251b870
FLOAT UDistributionFloatUniformCurve::GetKeyIn(INT key) { return ConstantCurve.Points(key).InVal; }
// 8251b880
FLOAT UDistributionFloatUniformCurve::GetKeyOut(INT sub, INT key) { return SubValue(ConstantCurve.Points(key).OutVal, sub); }
// 8251b8a8
FColor UDistributionFloatUniformCurve::GetKeyColor(INT sub, INT, FColor)
{
    FColor color{};
    color.A = 255;
    (sub == 0 ? color.R : color.G) = 255;
    return color;
}
// 8251b8d8
void UDistributionFloatUniformCurve::GetInRange(FLOAT& minIn, FLOAT& maxIn) { GetTimeRange(ConstantCurve, minIn, maxIn); }
// 8251b920
void UDistributionFloatUniformCurve::GetOutRange(FLOAT& minOut, FLOAT& maxOut)
{
    FVector2D low{}, high{};
    if (ConstantCurve.Points.Num())
        CalcCurveBounds(ConstantCurve, low, high);
    minOut = SelectMin(low.X, low.Y);
    maxOut = SelectMax(high.X, high.Y);
}
// 8251b9f8
BYTE UDistributionFloatUniformCurve::GetKeyInterpMode(INT key) { return ConstantCurve.Points(key).InterpMode; }
// 8251ba10
void UDistributionFloatUniformCurve::GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave)
{
    arrive = SubValue(ConstantCurve.Points(key).ArriveTangent, sub);
    leave = SubValue(ConstantCurve.Points(key).LeaveTangent, sub);
}
// 8251ba50
FLOAT UDistributionFloatUniformCurve::EvalSub(INT sub, FLOAT time)
{
    FVector2D value = EvalCurve(ConstantCurve, time);
    return SubValue(value, sub);
}
// 8251bac0
INT UDistributionFloatUniformCurve::CreateNewKey(FLOAT time)
{
    const INT key = AddCurvePoint(ConstantCurve, time, EvalCurve(ConstantCurve, time));
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
    return key;
}
// 8251bb48
void UDistributionFloatUniformCurve::DeleteKey(INT key)
{
    ConstantCurve.Points.Remove(key);
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}
// 8251bbb0
INT UDistributionFloatUniformCurve::SetKeyIn(INT key, FLOAT time)
{
    const INT moved = MoveCurvePoint(ConstantCurve, key, time);
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
    return moved;
}
// 8251bc80
void UDistributionFloatUniformCurve::SetKeyOut(INT sub, INT key, FLOAT value)
{
    SubValue(ConstantCurve.Points(key).OutVal, sub) = value;
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}
// 8251bce8
void UDistributionFloatUniformCurve::SetKeyInterpMode(INT key, BYTE mode)
{
    ConstantCurve.Points(key).InterpMode = mode;
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}
// 8251bd40
void UDistributionFloatUniformCurve::SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave)
{
    SubValue(ConstantCurve.Points(key).ArriveTangent, sub) = arrive;
    SubValue(ConstantCurve.Points(key).LeaveTangent, sub) = leave;
    bIsDirty = 1;
}

// ---- parameters

FLOAT MapParameter(FLOAT value, BYTE mode, FLOAT minInput, FLOAT maxInput, FLOAT minOutput, FLOAT maxOutput)
{
    if (mode == DPM_Direct)
        return value;
    if (mode == DPM_Abs)
        value = std::fabs(value);
    const FLOAT scale = maxInput <= minInput ? 0.f : (maxOutput - minOutput) / (maxInput - minInput);
    value = value < minInput ? minInput : value < maxInput ? value : maxInput;
    return (value - minInput) * scale + minOutput;
}
// 8251e998: the parameter, or the constant when there is none, from the input range to the output range
FLOAT UDistributionFloatParameterBase::GetValue(FLOAT, UObject* data)
{
    FLOAT value = 0.f;
    if (!GetParamValue(data, ParameterName, value))
        value = Constant;
    return MapParameter(value, ParamMode, MinInput, MaxInput, MinOutput, MaxOutput);
}
// 824e7198
UBOOL UDistributionFloatParticleParameter::GetParamValue(UObject* data, FName name, FLOAT& value)
{
    UParticleSystemComponent* component = Cast<UParticleSystemComponent>(data);
    return component && component->GetFloatParameter(ParameterName, value);
}
// 82471f28
UBOOL UDistributionFloatSoundParameter::GetParamValue(UObject* data, FName, FLOAT& value)
{
    UAudioComponent* component = Cast<UAudioComponent>(data);
    if (!component || ParameterName == FName(NAME_None))
        return 0;
    for (INT i = 0; i < component->InstanceParameters.Num(); i++)
        if (component->InstanceParameters(i).ParamName == ParameterName) {
            value = component->InstanceParameters(i).FloatParam;
            return 1;
        }
    return 0;
}
