// curves made of keys, for scalars, FVector2D, FVector and FTwoVectors. every value is seen as a row of floats.
#pragma once

#include "CoreEnums.h"
#include "UnMath.h"
#include <cstddef>
#include <type_traits>
#include <utility>

// the picks for equal and NaN values are those of the console's select instruction
inline FLOAT SelectMin(FLOAT a, FLOAT b) { return a - b >= 0.f ? b : a; }
inline FLOAT SelectMax(FLOAT a, FLOAT b) { return a - b >= 0.f ? a : b; }

template<class Curve>
using TCurvePoint = std::remove_reference_t<decltype(std::declval<Curve&>().Points(0))>;
template<class Curve>
using TCurveValue = decltype(TCurvePoint<Curve>::OutVal);

template<class V>
FLOAT* Components(V& value) { return reinterpret_cast<FLOAT*>(&value); }
template<class V>
const FLOAT* Components(const V& value) { return reinterpret_cast<const FLOAT*>(&value); }

inline bool IsCurveMode(BYTE mode) { return mode == CIM_CurveAuto || mode == CIM_CurveUser || mode == CIM_CurveBreak; }

inline FLOAT CubicInterp(FLOAT p0, FLOAT t0, FLOAT p1, FLOAT t1, FLOAT a)
{
    const FLOAT a2 = a * a;
    const FLOAT a3 = a2 * a;
    return p0 * (2.f * a3 - 3.f * a2 + 1.f) + t0 * (a3 - 2.f * a2 + a) + t1 * (a3 - a2) + p1 * (3.f * a2 - 2.f * a3);
}

// 822126a8 8251ee70 8240f338 8251f358
template<class Curve>
TCurveValue<Curve> EvalCurve(const Curve& curve, FLOAT time, const TCurveValue<Curve>& defaultValue = {})
{
    const INT count = curve.Points.Num();
    if (count == 0)
        return defaultValue;
    if (count < 2 || time <= curve.Points(0).InVal)
        return curve.Points(0).OutVal;
    if (!(time < curve.Points(count - 1).InVal))
        return curve.Points(count - 1).OutVal;
    for (INT i = 1; i < count; i++) {
        if (!(time < curve.Points(i).InVal))
            continue;
        const auto& previous = curve.Points(i - 1);
        const auto& next = curve.Points(i);
        const FLOAT length = next.InVal - previous.InVal;
        if (length <= 0.f || previous.InterpMode == CIM_Constant)
            return previous.OutVal;
        const FLOAT alpha = (time - previous.InVal) / length;
        TCurveValue<Curve> value;
        const FLOAT* const from = Components(previous.OutVal);
        const FLOAT* const to = Components(next.OutVal);
        for (size_t c = 0; c < sizeof(value) / sizeof(FLOAT); c++)
            Components(value)[c] = previous.InterpMode == CIM_Linear
                ? from[c] + (to[c] - from[c]) * alpha
                : CubicInterp(from[c], Components(previous.LeaveTangent)[c], to[c], Components(next.ArriveTangent)[c], alpha);
        return value;
    }
    return curve.Points(count - 1).OutVal;
}

// 8240ee38 8251ed80 8240f150 8251f0a0: adds a linear key and returns its index
template<class Curve>
INT AddCurvePoint(Curve& curve, FLOAT time, const TCurveValue<Curve>& value)
{
    INT i = 0;
    while (i < curve.Points.Num() && !(curve.Points(i).InVal >= time))
        i++;
    TCurvePoint<Curve> point{};
    point.InVal = time;
    point.OutVal = value;
    curve.Points.InsertItem(point, i);
    return i;
}

// 8240ef20 8240f240 8251f1e0: the key at an other time, returns its new index
template<class Curve>
INT MoveCurvePoint(Curve& curve, INT index, FLOAT time)
{
    if (index < 0 || index >= curve.Points.Num())
        return index;
    TCurvePoint<Curve> point = curve.Points(index);
    curve.Points.Remove(index);
    const INT moved = AddCurvePoint(curve, time, point.OutVal);
    point.InVal = time;
    curve.Points(moved) = point;
    return moved;
}

// 8240eff8 824e73b8 8240f4f8 824e7528, 824e84b0 the tangents of one key: automatic keys, and the outer sides of the ends
template<class Curve>
void AutoSetTangents(Curve& curve, FLOAT tension = 0.f)
{
    const INT count = curve.Points.Num();
    for (INT i = 0; i < count; i++) {
        auto& point = curve.Points(i);
        const bool automatic = point.InterpMode == CIM_CurveAuto;
        if (i == 0) {
            if (count == 1 || automatic)
                point.LeaveTangent = {};
        } else if (i == count - 1) {
            if (automatic)
                point.ArriveTangent = {};
        } else if (automatic) {
            const auto& previous = curve.Points(i - 1);
            const auto& next = curve.Points(i + 1);
            if (IsCurveMode(previous.InterpMode)) {
                for (size_t c = 0; c < sizeof(point.OutVal) / sizeof(FLOAT); c++) {
                    const FLOAT value = Components(point.OutVal)[c];
                    Components(point.ArriveTangent)[c] =
                        ((value - Components(previous.OutVal)[c]) + (Components(next.OutVal)[c] - value)) * ((1.f - tension) * 0.5f);
                }
                point.LeaveTangent = point.ArriveTangent;
            } else if (previous.InterpMode == CIM_Constant) {
                point.ArriveTangent = {};
                point.LeaveTangent = {};
            }
        }
    }
}

// the lowest and highest value of a curve between two keys
void CurveSegmentBounds(FLOAT start, FLOAT leaveTangent, FLOAT startTime, FLOAT end, FLOAT arriveTangent, FLOAT endTime, FLOAT& minOut,
                        FLOAT& maxOut, UBOOL isCurve);

// 8251ec90 8251eff8 8251f628, 8238bec0 8238bfa8 8238c0e0 one segment: the bounds of every component, the curve has keys
template<class Curve>
void CalcCurveBounds(const Curve& curve, TCurveValue<Curve>& minOut, TCurveValue<Curve>& maxOut)
{
    minOut = maxOut = curve.Points(0).OutVal;
    for (INT i = 1; i < curve.Points.Num(); i++) {
        const auto& previous = curve.Points(i - 1);
        const auto& next = curve.Points(i);
        for (size_t c = 0; c < sizeof(minOut) / sizeof(FLOAT); c++) {
            FLOAT low, high;
            CurveSegmentBounds(Components(previous.OutVal)[c], Components(previous.LeaveTangent)[c], previous.InVal,
                               Components(next.OutVal)[c], Components(next.ArriveTangent)[c], next.InVal, low, high,
                               IsCurveMode(previous.InterpMode));
            FLOAT& minimum = Components(minOut)[c];
            FLOAT& maximum = Components(maxOut)[c];
            minimum = SelectMin(minimum, low);
            maximum = SelectMax(maximum, high);
        }
    }
}

// what the tracks of a matinee do with their curve
template<class Curve>
void GetCurveTimeRange(const Curve& curve, FLOAT& startTime, FLOAT& endTime)
{
    const INT count = curve.Points.Num();
    startTime = count ? curve.Points(0).InVal : 0.f;
    endTime = count ? curve.Points(count - 1).InVal : 0.f;
}
template<class Curve>
FLOAT GetCurveKeyTime(const Curve& curve, INT index)
{
    return index >= 0 && index < curve.Points.Num() ? curve.Points(index).InVal : 0.f;
}
// a copy of the key at an other time, returns its index
template<class Curve>
INT DuplicateCurveKey(Curve& curve, INT index, FLOAT time)
{
    TCurvePoint<Curve> point = curve.Points(index);
    point.InVal = time;
    const INT added = AddCurvePoint(curve, time, {});
    curve.Points(added) = point;
    return added;
}
// the key time that lies closest, without the keys to ignore. false when there is none.
template<class Curve>
UBOOL GetClosestCurveKey(const Curve& curve, FLOAT position, const TArray<INT>& ignoreKeys, FLOAT& snapPosition)
{
    if (curve.Points.Num() == 0)
        return 0;
    UBOOL found = 0;
    FLOAT closest = 0.f;
    FLOAT smallest = 3.4e38f;
    for (INT i = 0; i < curve.Points.Num(); i++) {
        if (ignoreKeys.FindItem(i) != -1)
            continue;
        const FLOAT distance = std::fabs(curve.Points(i).InVal - position);
        if (distance < smallest) {
            smallest = distance;
            closest = curve.Points(i).InVal;
            found = 1;
        }
    }
    snapPosition = closest;
    return found;
}
