#include "FxAnimPlayer.h"

#include <cmath>

#include "FxActor.h"

namespace OC3Ent {
namespace Face {

// 82055600: a time that is not known yet
static const double InvalidTime = -2147483648.0;

FxAnimPlayer::FxAnimPlayer(FxActor* actor) : Actor(actor), ReportEnds(false) { Reset(); }

void FxAnimPlayer::Reset()
{
    Anim = nullptr;
    StartTime = InvalidTime;
    Unknown1C = InvalidTime;
    Unknown24 = InvalidTime;
    CurrentTime = FxInvalidValue;
    StartOffset = FxInvalidValue;
    Started = false;
    StartAtZero = false;
    State = PS_Stopped;
}

void FxAnimPlayer::Stop()
{
    if (!Actor)
        return;
    GroupName = FxName::NullName;
    AnimName = FxName::NullName;
    Reset();
}

bool FxAnimPlayer::Play(const FxName& animName, const FxName& groupName, bool startAtZero)
{
    if (!Actor)
        return false;
    Stop();
    FxAnim* anim = nullptr;
    u32 index = Actor->FindAnimGroup(groupName);
    if (index != 0xffffffff) {
        FxAnimGroup& group = Actor->GetAnimGroup(index);
        for (u32 i = 0; i < group.Anims.Size && !anim; i++) {
            if (group.Anims[i].GetName() == animName)
                anim = &group.Anims[i];
        }
    }
    Anim = anim;
    if (!anim)
        return false;
    if (!anim->IsLinked())
        anim->Link(Actor->FaceGraph);
    GroupName = groupName;
    AnimName = animName;
    StartAtZero = startAtZero;
    State = ReportEnds ? PS_Starting : PS_Playing;
    return true;
}

void FxAnimPlayer::Prepare()
{
    FxFaceGraph& graph = Actor->FaceGraph;
    for (u32 i = 0; i < graph.Nodes.Size; i++) {
        graph.Nodes[i]->Value = FxInvalidValue;
        graph.Nodes[i]->TrackValue = FxInvalidValue;
        graph.Nodes[i]->UserValue = FxInvalidValue;
    }
    FxArray<FxMasterBoneListEntry>& bones = Actor->MasterBoneList.Entries;
    for (u32 i = 0; i < bones.Size; i++)
        bones[i].CurrentWeight = bones[i].Weight;
    for (u32 i = 0; i < Anim->BoneWeights.Size; i++) {
        for (u32 j = 0; j < bones.Size; j++) {
            if (bones[j].RefBone.GetName() == Anim->BoneWeights[i].BoneName) {
                bones[j].CurrentWeight = Anim->BoneWeights[i].Weight;
                break;
            }
        }
    }
}

u32 FxAnimPlayer::Tick(double appTime, float audioTime)
{
    if (!Actor || !Anim)
        return State;
    Prepare();
    const FxFaceGraph& graph = Actor->FaceGraph;
    if (graph.CurrentTimeType != 0xffffffff) {
        const FxArray<FxFaceGraphNode*>& nodes = graph.NodeTypes[graph.CurrentTimeType].Nodes;
        for (u32 i = 0; i < nodes.Size; i++)
            nodes[i]->SetTrackValue(static_cast<float>(appTime));
    }
    switch (State) {
    case PS_Playing: {
        const double unset = StartTime - InvalidTime;
        if (unset < 1.1920928955078125e-07 && unset > -1.1920928955078125e-07) {
            StartOffset = Anim->StartTime < 0.f && !StartAtZero ? std::fabs(Anim->StartTime) : 0.f;
            StartTime = appTime;
        }
        if (audioTime < 0.f) {
            CurrentTime = static_cast<float>(appTime - StartTime) - StartOffset;
        } else {
            CurrentTime = audioTime;
            StartTime = (appTime - audioTime) - StartOffset;
        }
        if (!Anim->Tick(CurrentTime) && audioTime < 0.f) {
            if (ReportEnds)
                State = PS_Ending;
            else
                Stop();
        }
        if (!Started && !(CurrentTime < 0.f)) {
            Started = true;
            return PS_StartAudio;
        }
        break;
    }
    case PS_StartAudio:
        State = PS_Playing;
        if (!ReportEnds) {
            Started = true;
            return PS_StartAudio;
        }
        break;
    case PS_Starting:
        State = PS_Playing;
        break;
    case PS_Ending:
        State = PS_Stopped;
        break;
    default:
        break;
    }
    return State;
}

void FxAnimPlayer::EvaluateAt(float time)
{
    if (!Actor || !Anim)
        return;
    Prepare();
    Anim->Tick(time);
}

} // namespace Face
} // namespace OC3Ent
