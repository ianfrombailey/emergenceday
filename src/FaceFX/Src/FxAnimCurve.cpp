#include "FxAnimCurve.h"

#include "FxFaceGraph.h"

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_CLASS(FxAnimCurve, 1, FxNamedObject)

FxArchive& operator<<(FxArchive& archive, FxAnimKey& key)
{
    u16 version = 0;
    return archive << version << key.Time << key.Value << key.SlopeIn << key.SlopeOut;
}

FxAnimCurve::FxAnimCurve(const FxAnimCurve& other)
    : FxNamedObject(other), FxDataContainer(other), Keys(other.Keys), Interpolation(other.Interpolation), Node(other.Node)
{
}

void FxAnimCurve::Serialize(FxArchive& archive)
{
    FxNamedObject::Serialize(archive);
    u16 version = FxSerializeVersion(archive, StaticClass());
    archive << Interpolation;
    if (archive.IsLoading() && version == 0)
        archive << Keys;
}

float FxAnimCurve::Evaluate(float time) const
{
    const u32 count = Keys.Size;
    const FxAnimKey* keys = Keys.Data;
    float value = 0.f;
    if (count) {
        if (!(keys[0].Time < time)) {
            value = keys[0].Value;
        } else if (!(time < keys[count - 1].Time)) {
            value = keys[count - 1].Value;
        } else if (count == 1) {
            value = keys[0].Value;
        } else {
            const u32 last = count - 1;
            u32 index = 0;
            if (LastKey != 0xffffffff && !(keys[LastKey].Time > time))
                index = LastKey;
            while (index < last && (keys[index].Time > time || !(time < keys[index + 1].Time)))
                index++;
            const FxAnimKey& a = keys[index == last ? index - 1 : index];
            const FxAnimKey& b = keys[index == last ? index : index + 1];
            LastKey = index;
            const float span = b.Time - a.Time;
            const float t = (time - a.Time) / span;
            if (Interpolation == IT_Hermite) {
                const float outSlope = a.SlopeOut * span;
                const float inSlope = b.SlopeIn * span;
                const float cubic = a.Value * 2.f - b.Value * 2.f + inSlope + outSlope;
                const float square = -(outSlope * 2.f - (b.Value * 3.f - a.Value * 3.f)) - inSlope;
                value = ((cubic * t + square) * t + outSlope) * t + a.Value;
            } else if (Interpolation == IT_Linear) {
                value = t * (b.Value - a.Value) + a.Value;
            }
        }
    }
    if (Node)
        Node->SetTrackValue(value);
    return value;
}

void FxAnimCurve::FindTimeExtents(float& start, float& end) const
{
    const float none = 3.40282347e+38f;  // 82136100
    const float least = 1.17549435e-38f; // 82033670
    start = none;
    end = least;
    if (Keys.Size) {
        end = Keys[Keys.Size - 1].Time;
        start = Keys[0].Time;
    }
    if (start == none && end == least) {
        start = 0.f;
        end = 0.f;
    }
}

void FxAnimCurve::Link(const FxFaceGraph& faceGraph) { Node = faceGraph.FindNode(Name); }

void FxAnimCurve::SetKeys(const float* values, u32 count)
{
    if (!values || !count)
        return;
    Keys.Clear();
    Keys.Reserve(count);
    for (; count; count--, values += 4)
        Keys.PushBack(FxAnimKey(values[0], values[1], values[2], values[3]));
    LastKey = 0xffffffff;
}

} // namespace Face
} // namespace OC3Ent
