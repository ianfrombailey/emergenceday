#include "FxAnimSet.h"

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_CLASS(FxAnim, 6, FxNamedObject)
FX_IMPLEMENT_CLASS(FxAnimGroup, 0, FxNamedObject)
FX_IMPLEMENT_CLASS(FxAnimSet, 0, FxNamedObject)

FxArchive& operator<<(FxArchive& archive, FxAnimBoneWeight& weight)
{
    u16 version = 0;
    return archive << version << weight.BoneName << weight.Weight;
}

bool FxAnim::Tick(float time) const
{
    if (!(time <= EndTime))
        return false;
    for (u32 i = 0; i < Curves.Size; i++)
        Curves[i].Evaluate(time);
    return true;
}

void FxAnim::Link(const FxFaceGraph& faceGraph)
{
    for (u32 i = 0; i < Curves.Size; i++)
        Curves[i].Link(faceGraph);
    Linked = true;
}

void FxAnim::Unlink()
{
    for (u32 i = 0; i < Curves.Size; i++)
        Curves[i].Node = nullptr;
    Linked = false;
}

void FxAnim::FindBounds()
{
    const float none = 3.40282347e+38f;  // 82136100
    const float least = 1.17549435e-38f; // 82033670
    StartTime = none;
    EndTime = least;
    for (u32 i = 0; i < Curves.Size; i++) {
        float start = 0.f;
        float end = 0.f;
        Curves[i].FindTimeExtents(start, end);
        if (!(StartTime <= start))
            StartTime = start;
        if (EndTime < end)
            EndTime = end;
    }
    if (StartTime == none && EndTime == least) {
        StartTime = 0.f;
        EndTime = 1.f;
    }
}

void FxAnim::Serialize(FxArchive& archive)
{
    FxNamedObject::Serialize(archive);
    u16 version = FxSerializeVersion(archive, StaticClass());
    if (archive.IsSaving()) {
        archive << Curves;
        // all keys in one block, then how many each curve has
        u32 total = 0;
        FxArray<u32> counts;
        counts.Reserve(Curves.Size);
        for (u32 i = 0; i < Curves.Size; i++) {
            counts.PushBack(Curves[i].Keys.Size);
            total += Curves[i].Keys.Size;
        }
        archive << total;
        if (total) {
            FxArray<float> values(total * 4);
            for (u32 i = 0; i < Curves.Size; i++) {
                for (u32 j = 0; j < counts[i]; j++) {
                    const FxAnimKey& key = Curves[i].Keys[j];
                    values.PushBack(key.Time);
                    values.PushBack(key.Value);
                    values.PushBack(key.SlopeIn);
                    values.PushBack(key.SlopeOut);
                }
            }
            FxSerializeWords(archive, values.Data, total * 4);
            archive << counts;
        }
        archive << BlendInTime << BlendOutTime << BoneWeights << SoundCuePath << SoundNodeWave << SoundCueIndex;
        return;
    }
    u32 unused = 0;
    if (version < 4)
        archive << unused;
    archive << Curves;
    if (version > 5) {
        u32 total = 0;
        archive << total;
        if (total) {
            FxArray<float> values(total * 4);
            FxSerializeWords(archive, values.Data, total * 4);
            FxArray<u32> counts;
            archive << counts;
            const float* next = values.Data;
            for (u32 i = 0; i < Curves.Size; i++) {
                Curves[i].SetKeys(next, counts[i]);
                next += counts[i] * 4;
            }
        }
    }
    if (version < 5) {
        u16 unused16 = 0;
        archive << unused16 << unused;
    }
    archive << BlendInTime << BlendOutTime;
    if (version > 1)
        archive << BoneWeights;
    if (version != 0)
        archive << SoundCuePath << SoundNodeWave;
    if (version > 2)
        archive << SoundCueIndex;
    FindBounds();
}

void FxAnimGroup::Serialize(FxArchive& archive)
{
    FxNamedObject::Serialize(archive);
    FxSerializeVersion(archive, StaticClass());
    archive << Anims;
}

void FxAnimGroup::Link(const FxFaceGraph& faceGraph)
{
    for (u32 i = 0; i < Anims.Size; i++)
        Anims[i].Link(faceGraph);
}

void FxAnimGroup::Unlink()
{
    for (u32 i = 0; i < Anims.Size; i++)
        Anims[i].Unlink();
}

void FxAnimSet::Serialize(FxArchive& archive)
{
    FxNamedObject::Serialize(archive);
    FxSerializeVersion(archive, StaticClass());
    archive << OwningActorName;
    Group.Serialize(archive);
}

} // namespace Face
} // namespace OC3Ent
