// FaceFX's animation curves: keys that drive a face graph node.
#pragma once

#include "FxNamedObject.h"

namespace OC3Ent {
namespace Face {

class FxFaceGraph;
class FxFaceGraphNode;

// a key (0x14 bytes)
struct FxAnimKey {
    FxAnimKey() = default;
    // 828fb068
    FxAnimKey(float time, float value, float slopeIn, float slopeOut)
        : Time(time), Value(value), SlopeIn(slopeIn), SlopeOut(slopeOut), UserData(0)
    {
    }

    float Time = 0.f;     // 0x00
    float Value = 0.f;    // 0x04
    float SlopeIn = 0.f;  // 0x08
    float SlopeOut = 0.f; // 0x0c
    u32 UserData = 0;     // 0x10
};

// 828fb0b8: a version word (0), then the time, value and slopes
FxArchive& operator<<(FxArchive& archive, FxAnimKey& key);

enum FxInterpolationType { IT_Hermite = 0, IT_Linear = 1 };

// a curve, named after the node it drives (0x24 bytes)
class FxAnimCurve : public FxNamedObject, public FxDataContainer {
    // 828fa690, 828fa6d0, 828fa610 (version 1 under FxNamedObject, size 0x24), 828fa5d8. 82bd26c0
    FX_DECLARE_CLASS(FxAnimCurve)
public:
    // 828fa480
    FxAnimCurve() {}
    // 828fa360: the key found last is not copied
    FxAnimCurve(const FxAnimCurve& other);
    // 828fa3e8 (deleting 828fa4e8)
    ~FxAnimCurve() override {}
    // 0x0c 828fa710: the interpolation, and in version 0 the keys (an animation keeps them for its curves since)
    void Serialize(FxArchive& archive) override;

    // 828f9d00: the value at a time, given to the node the curve is linked to
    float Evaluate(float time) const;
    // 828f9ec8: the first and last key's times, zeros without keys
    void FindTimeExtents(float& start, float& end) const;
    // 828f9c60: linked to the node of its name
    void Link(const FxFaceGraph& faceGraph);
    // 828fa538: keys from count times four floats
    void SetKeys(const float* values, u32 count);

    FxArray<FxAnimKey> Keys;            // 0x0c
    mutable u32 LastKey = 0xffffffff;   // 0x18: the key the last evaluation started from
    u32 Interpolation = IT_Hermite;     // 0x1c
    FxFaceGraphNode* Node = nullptr;    // 0x20
};

inline FxArchive& operator<<(FxArchive& archive, FxAnimCurve& curve) { return FxSerializeObject(archive, curve); }

} // namespace Face
} // namespace OC3Ent
