// vector distributions: constants, ranges, curves and parameters, with their curve editor side.
#include "UnInterpCurve.h"
#include "UnParticle.h"

// the locked axes take the value of the first one of them
static void LockAxes(FVector& value, BYTE axes)
{
    switch (axes) {
    case EDVLF_XY: value.Y = value.X; break;
    case EDVLF_XZ: value.Z = value.X; break;
    case EDVLF_YZ: value.Z = value.Y; break;
    case EDVLF_XYZ: value.Y = value.Z = value.X; break;
    }
}
static FVector Locked(FVector value, BYTE axes)
{
    LockAxes(value, axes);
    return value;
}
// how many of the three components are free
static INT NumFreeAxes(BYTE axes)
{
    return axes == EDVLF_XYZ ? 1 : axes >= EDVLF_XY && axes <= EDVLF_YZ ? 2 : 3;
}
static FLOAT AxisValue(const FVector& value, INT axis) { return axis == 0 ? value.X : axis == 1 ? value.Y : value.Z; }
static FLOAT Lowest(const FVector& value) { return SelectMin(SelectMin(value.X, value.Y), value.Z); }
static FLOAT Highest(const FVector& value) { return SelectMax(SelectMax(value.X, value.Y), value.Z); }
// red, green and blue for the three axes
static FColor AxisColor(INT axis, BYTE strength)
{
    FColor color{};
    color.A = 255;
    (axis == 0 ? color.R : axis == 1 ? color.G : color.B) = strength;
    return color;
}

// ---- constant

// 8251bd98
FVector UDistributionVectorConstant::GetValue(FLOAT, UObject*, INT) { return Locked(Constant, LockedAxes); }
// 8251c088
void UDistributionVectorConstant::GetRange(FVector& minOut, FVector& maxOut) { minOut = maxOut = Constant; }
INT UDistributionVectorConstant::GetNumKeys() { return 1; }
// 8251be50
INT UDistributionVectorConstant::GetNumSubCurves() { return NumFreeAxes(LockedAxes); }
// 8251be88
FLOAT UDistributionVectorConstant::GetKeyOut(INT sub, INT) { return AxisValue(Locked(Constant, LockedAxes), sub); }
// 8251c258
FColor UDistributionVectorConstant::GetKeyColor(INT sub, INT, FColor) { return AxisColor(sub, 255); }
// 8251c018
FLOAT UDistributionVectorConstant::EvalSub(INT sub, FLOAT) { return GetKeyOut(sub, 0); }
// 8251bee0
void UDistributionVectorConstant::GetOutRange(FLOAT& minOut, FLOAT& maxOut)
{
    const FVector value = Locked(Constant, LockedAxes);
    minOut = Lowest(value);
    maxOut = Highest(value);
}
// 8251c030
void UDistributionVectorConstant::SetKeyOut(INT sub, INT, FLOAT value)
{
    if (sub >= 0 && sub <= 2)
        Axis(Constant, sub) = value;
    bIsDirty = 1;
}

// ---- constant curve

// 8251c0c0
FVector UDistributionVectorConstantCurve::GetValue(FLOAT time, UObject*, INT)
{
    return Locked(EvalCurve(ConstantCurve, time), LockedAxes);
}
// 8251c800
void UDistributionVectorConstantCurve::GetRange(FVector& minOut, FVector& maxOut)
{
    minOut = maxOut = FVector{};
    if (ConstantCurve.Points.Num())
        CalcCurveBounds(ConstantCurve, minOut, maxOut);
    LockAxes(minOut, LockedAxes);
    LockAxes(maxOut, LockedAxes);
}
INT UDistributionVectorConstantCurve::GetNumSubCurves() { return NumFreeAxes(LockedAxes); }
// 8251c1e0
FLOAT UDistributionVectorConstantCurve::GetKeyOut(INT sub, INT key)
{
    return AxisValue(Locked(ConstantCurve.Points(key).OutVal, LockedAxes), sub);
}
FColor UDistributionVectorConstantCurve::GetKeyColor(INT sub, INT, FColor) { return AxisColor(sub, 255); }
// 8251c4b8
FLOAT UDistributionVectorConstantCurve::EvalSub(INT sub, FLOAT time) { return AxisValue(EvalCurve(ConstantCurve, time), sub); }
// 8251c2f0
void UDistributionVectorConstantCurve::GetOutRange(FLOAT& minOut, FLOAT& maxOut)
{
    FVector low, high;
    UDistributionVectorConstantCurve::GetRange(low, high);
    minOut = Lowest(low);
    maxOut = Highest(high);
}
// 8251c440
void UDistributionVectorConstantCurve::GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave)
{
    if (sub < 0 || sub > 2)
        return;
    arrive = AxisValue(ConstantCurve.Points(key).ArriveTangent, sub);
    leave = AxisValue(ConstantCurve.Points(key).LeaveTangent, sub);
}
// 8251c690
void UDistributionVectorConstantCurve::SetKeyOut(INT sub, INT key, FLOAT value)
{
    Axis(ConstantCurve.Points(key).OutVal, sub) = value;
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}
// 8251c760
void UDistributionVectorConstantCurve::SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave)
{
    if (sub >= 0 && sub <= 2) {
        Axis(ConstantCurve.Points(key).ArriveTangent, sub) = arrive;
        Axis(ConstantCurve.Points(key).LeaveTangent, sub) = leave;
    }
    bIsDirty = 1;
}
INT UDistributionVectorConstantCurve::GetNumKeys() { return ConstantCurve.Points.Num(); }
// 8251c1d0
FLOAT UDistributionVectorConstantCurve::GetKeyIn(INT key) { return ConstantCurve.Points(key).InVal; }
// 8251c2a8
void UDistributionVectorConstantCurve::GetInRange(FLOAT& minIn, FLOAT& maxIn)
{
    const INT count = ConstantCurve.Points.Num();
    minIn = count ? ConstantCurve.Points(0).InVal : 0.f;
    maxIn = count ? ConstantCurve.Points(count - 1).InVal : 0.f;
}
// 8251c428
BYTE UDistributionVectorConstantCurve::GetKeyInterpMode(INT key) { return ConstantCurve.Points(key).InterpMode; }
// 8251c550
INT UDistributionVectorConstantCurve::CreateNewKey(FLOAT time)
{
    const INT key = AddCurvePoint(ConstantCurve, time, EvalCurve(ConstantCurve, time));
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
    return key;
}
// 8251c5e0
void UDistributionVectorConstantCurve::DeleteKey(INT key)
{
    ConstantCurve.Points.Remove(key);
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}
// 8251c648
INT UDistributionVectorConstantCurve::SetKeyIn(INT key, FLOAT time)
{
    const INT moved = MoveCurvePoint(ConstantCurve, key, time);
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
    return moved;
}
// 8251c708
void UDistributionVectorConstantCurve::SetKeyInterpMode(INT key, BYTE mode)
{
    ConstantCurve.Points(key).InterpMode = mode;
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}

// ---- uniform: a random value between two, the even sub curves are the low ends

// the low end is that of the highest one or its negative
static void Mirror(FVector& low, const FVector& high, const BYTE (&flags)[3])
{
    for (INT i = 0; i < 3; i++)
        if (flags[i] == EDVMF_Same)
            Axis(low, i) = AxisValue(high, i);
        else if (flags[i] == EDVMF_Mirror)
            Axis(low, i) = -AxisValue(high, i);
}
// 8251c930
FVector UDistributionVectorUniform::GetValue(FLOAT, UObject*, INT lastExtreme)
{
    FVector low = Min;
    Mirror(low, Max, MirrorFlags);
    if (bUseExtremes) {
        const bool useHigh = lastExtreme == 0 ? DistributionRand() > 0.5f : lastExtreme > 0;
        return Locked(useHigh ? Max : low, LockedAxes);
    }
    // a locked axis takes no random number
    const BYTE axes = LockedAxes;
    FVector value{};
    value.X = (low.X - Max.X) * DistributionRand() + Max.X;
    if (axes != EDVLF_XY && axes != EDVLF_XYZ)
        value.Y = (low.Y - Max.Y) * DistributionRand() + Max.Y;
    if (axes != EDVLF_XZ && axes != EDVLF_YZ && axes != EDVLF_XYZ)
        value.Z = (low.Z - Max.Z) * DistributionRand() + Max.Z;
    return Locked(value, axes);
}
// 8251d8f0
void UDistributionVectorUniform::GetRange(FVector& minOut, FVector& maxOut)
{
    minOut = Min;
    maxOut = Max;
}
// 8251d030
FVector UDistributionVectorUniform::GetMinValue()
{
    FVector low = Min;
    Mirror(low, Max, MirrorFlags);
    return Locked(low, LockedAxes);
}
// 8251d1c8
FVector UDistributionVectorUniform::GetMaxValue() { return Locked(Max, LockedAxes); }
INT UDistributionVectorUniform::GetNumKeys() { return 1; }
// 8251d2e8
INT UDistributionVectorUniform::GetNumSubCurves() { return 2 * NumFreeAxes(LockedAxes); }
// 8251d320: the high ends are not locked
FLOAT UDistributionVectorUniform::GetKeyOut(INT sub, INT)
{
    if (sub == 0 || sub == 2 || sub == 4)
        return AxisValue(UDistributionVectorUniform::GetMinValue(), sub / 2);
    return sub == 1 ? Max.X : sub == 3 ? Max.Y : Max.Z;
}
// 8251d4d0
FColor UDistributionVectorUniform::GetKeyColor(INT sub, INT, FColor)
{
    if (sub < 0 || sub > 5)
        sub = 5;
    return AxisColor(sub / 2, sub % 2 == 0 ? 128 : 255);
}
FLOAT UDistributionVectorUniform::EvalSub(INT sub, FLOAT) { return GetKeyOut(sub, 0); }
// 8251d590
void UDistributionVectorUniform::GetOutRange(FLOAT& minOut, FLOAT& maxOut)
{
    minOut = Lowest(UDistributionVectorUniform::GetMinValue());
    maxOut = Highest(UDistributionVectorUniform::GetMaxValue());
}
// 8251d808: the ends can not pass each other
void UDistributionVectorUniform::SetKeyOut(INT sub, INT, FLOAT value)
{
    if (sub < 0 || sub > 5)
        sub = 5;
    FLOAT& low = Axis(Min, sub / 2);
    FLOAT& high = Axis(Max, sub / 2);
    if (sub % 2 == 0)
        low = SelectMin(value, high);
    else
        high = SelectMax(value, low);
    bIsDirty = 1;
}

// ---- uniform curve: a random value between two curves, v1 is the high one and has the even sub curves

static FLOAT& SubValue(FTwoVectors& value, INT sub) { return Axis(sub % 2 == 0 ? value.v1 : value.v2, sub / 2); }

// 8251d930
FVector UDistributionVectorUniformCurve::GetValue(FLOAT time, UObject*, INT lastExtreme)
{
    FTwoVectors range = EvalCurve(ConstantCurve, time);
    // the other way round than in the uniform distribution
    const bool useHigh = bUseExtremes && (lastExtreme == 0 ? DistributionRand() > 0.5f : lastExtreme < 0);
    LockAndMirror(range);
    if (bUseExtremes)
        return useHigh ? range.v1 : range.v2;
    FVector value;
    value.Z = (range.v2.Z - range.v1.Z) * DistributionRand() + range.v1.Z;
    value.Y = (range.v2.Y - range.v1.Y) * DistributionRand() + range.v1.Y;
    value.X = (range.v2.X - range.v1.X) * DistributionRand() + range.v1.X;
    return value;
}
// 8251e7e0
void UDistributionVectorUniformCurve::GetRange(FVector& minOut, FVector& maxOut)
{
    FTwoVectors low{}, high{};
    if (ConstantCurve.Points.Num())
        CalcCurveBounds(ConstantCurve, low, high);
    LockAndMirror(low);
    LockAndMirror(high);
    for (INT i = 0; i < 3; i++) {
        const FLOAT a = AxisValue(low.v1, i), b = AxisValue(high.v1, i);
        Axis(minOut, i) = a < b ? a : b;
        const FLOAT c = AxisValue(low.v2, i), d = AxisValue(high.v2, i);
        Axis(maxOut, i) = c > d ? c : d;
    }
}
// 8251db90
FTwoVectors UDistributionVectorUniformCurve::GetMinMaxValue(FLOAT time, UObject*) { return EvalCurve(ConstantCurve, time); }
// 8251e648: the first entry of LockedAxes locks both sides
void UDistributionVectorUniformCurve::LockAndMirror(FTwoVectors& value)
{
    Mirror(value.v2, value.v1, MirrorFlags);
    LockAxes(value.v1, LockedAxes[0]);
    LockAxes(value.v2, LockedAxes[0]);
}
// 8251dbf0
INT UDistributionVectorUniformCurve::GetNumSubCurves() { return 6; }
// 8251dc10
FLOAT UDistributionVectorUniformCurve::GetKeyOut(INT sub, INT key)
{
    FTwoVectors value = ConstantCurve.Points(key).OutVal;
    LockAndMirror(value);
    return SubValue(value, sub);
}
// 8251dd08
FColor UDistributionVectorUniformCurve::GetKeyColor(INT sub, INT, FColor)
{
    if (sub < 0 || sub > 5)
        sub = 5;
    return AxisColor(sub / 2, sub % 2 == 0 ? 255 : 128);
}
// 8251e150
FLOAT UDistributionVectorUniformCurve::EvalSub(INT sub, FLOAT time)
{
    FTwoVectors value = EvalCurve(ConstantCurve, time);
    LockAndMirror(value);
    return SubValue(value, sub);
}
// 8251de18
void UDistributionVectorUniformCurve::GetOutRange(FLOAT& minOut, FLOAT& maxOut)
{
    FTwoVectors low{}, high{};
    if (ConstantCurve.Points.Num())
        CalcCurveBounds(ConstantCurve, low, high);
    LockAndMirror(low);
    LockAndMirror(high);
    minOut = SelectMin(SelectMin(Lowest(low.v1), Lowest(low.v2)), SelectMin(Lowest(high.v1), Lowest(high.v2)));
    maxOut = SelectMax(SelectMax(Highest(low.v1), Highest(low.v2)), SelectMax(Highest(high.v1), Highest(high.v2)));
}
// 8251e030
void UDistributionVectorUniformCurve::GetTangents(INT sub, INT key, FLOAT& arrive, FLOAT& leave)
{
    if (sub < 0 || sub > 5)
        return;
    arrive = SubValue(ConstantCurve.Points(key).ArriveTangent, sub);
    leave = SubValue(ConstantCurve.Points(key).LeaveTangent, sub);
}
// 8251e380: the ends can not pass each other
void UDistributionVectorUniformCurve::SetKeyOut(INT sub, INT key, FLOAT value)
{
    if (sub >= 0 && sub <= 5) {
        FTwoVectors& point = ConstantCurve.Points(key).OutVal;
        FLOAT& high = Axis(point.v1, sub / 2);
        FLOAT& low = Axis(point.v2, sub / 2);
        if (sub % 2 == 0)
            high = SelectMax(value, low);
        else
            low = SelectMin(value, high);
    }
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}
// 8251e4e0
void UDistributionVectorUniformCurve::SetTangents(INT sub, INT key, FLOAT arrive, FLOAT leave)
{
    if (sub >= 0 && sub <= 5) {
        SubValue(ConstantCurve.Points(key).ArriveTangent, sub) = arrive;
        SubValue(ConstantCurve.Points(key).LeaveTangent, sub) = leave;
    }
    bIsDirty = 1;
}
INT UDistributionVectorUniformCurve::GetNumKeys() { return ConstantCurve.Points.Num(); }
// 8251dbf8
FLOAT UDistributionVectorUniformCurve::GetKeyIn(INT key) { return ConstantCurve.Points(key).InVal; }
// 8251ddc8
void UDistributionVectorUniformCurve::GetInRange(FLOAT& minIn, FLOAT& maxIn)
{
    const INT count = ConstantCurve.Points.Num();
    minIn = count ? ConstantCurve.Points(0).InVal : 0.f;
    maxIn = count ? ConstantCurve.Points(count - 1).InVal : 0.f;
}
// 8251e010
BYTE UDistributionVectorUniformCurve::GetKeyInterpMode(INT key) { return ConstantCurve.Points(key).InterpMode; }
// 8251e230
INT UDistributionVectorUniformCurve::CreateNewKey(FLOAT time)
{
    const INT key = AddCurvePoint(ConstantCurve, time, EvalCurve(ConstantCurve, time));
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
    return key;
}
// 8251e2d0
void UDistributionVectorUniformCurve::DeleteKey(INT key)
{
    ConstantCurve.Points.Remove(key);
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}
// 8251e338
INT UDistributionVectorUniformCurve::SetKeyIn(INT key, FLOAT time)
{
    const INT moved = MoveCurvePoint(ConstantCurve, key, time);
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
    return moved;
}
// 8251e480
void UDistributionVectorUniformCurve::SetKeyInterpMode(INT key, BYTE mode)
{
    ConstantCurve.Points(key).InterpMode = mode;
    AutoSetTangents(ConstantCurve);
    bIsDirty = 1;
}

// ---- parameters

// 8251ea68
FVector UDistributionVectorParameterBase::GetValue(FLOAT, UObject* data, INT)
{
    FVector value{};
    if (!GetParamValue(data, ParameterName, value))
        value = Constant;
    for (INT i = 0; i < 3; i++)
        Axis(value, i) = MapParameter(Axis(value, i), ParamModes[i], Axis(MinInput, i), Axis(MaxInput, i), Axis(MinOutput, i),
                                      Axis(MaxOutput, i));
    return value;
}
// 824e71e0: a float parameter of the name fills all three
UBOOL UDistributionVectorParticleParameter::GetParamValue(UObject* data, FName, FVector& value)
{
    UParticleSystemComponent* component = Cast<UParticleSystemComponent>(data);
    if (!component)
        return 0;
    if (component->GetVectorParameter(ParameterName, value))
        return 1;
    FLOAT single;
    if (!component->GetFloatParameter(ParameterName, single))
        return 0;
    value.X = value.Y = value.Z = single;
    return 1;
}
