#include "FxActorInstance.h"

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_ABSTRACT_CLASS(FxActorInstance, 0, FxNamedObject)

FxActorInstance::FxActorInstance(FxActor* actor) : Actor(nullptr), TickWhenStopped(false) { SetActor(actor); }

FxActorInstance::~FxActorInstance()
{
    if (!Actor)
        return;
    FxList<FxActorInstance*>::Node* node = Actor->Instances.Find(this);
    if (node != Actor->Instances.End())
        Actor->Instances.Erase(node);
}

void FxActorInstance::BeginFrame()
{
    for (u32 i = 0; i < DeltaValues.Size; i++)
        DeltaValues[i].Node->PreviousValue = DeltaValues[i].PreviousValue;
    for (u32 i = 0; i < Registers.Size; i++)
        Registers[i].Node->SetUserValue(Registers[i].RegisterValue, Registers[i].Operation);
}

void FxActorInstance::EndFrame()
{
    for (u32 i = 0; i < DeltaValues.Size; i++)
        DeltaValues[i].PreviousValue = DeltaValues[i].Node->PreviousValue;
    for (u32 i = 0; i < Registers.Size; i++)
        Registers[i].Value = Registers[i].Node->GetValue();
}

void FxActorInstance::SetActor(FxActor* actor)
{
    if (Actor || !actor)
        return;
    Actor = actor;
    DeltaValues.Clear();
    Registers.Clear();
    Player.SetActor(actor);
    actor->Instances.PushBack(this);
    const FxFaceGraph& graph = actor->FaceGraph;
    const FxClass* type = FxDeltaNode::StaticClass();
    DeltaValues.Reserve(graph.GetNumNodes(type));
    FxFaceGraphNode* const* end = graph.End(type);
    for (FxFaceGraphNode* const* node = graph.Begin(type); node != end; node++) {
        if (FxDeltaNode* delta = FxCast<FxDeltaNode>(*node))
            DeltaValues.PushBack({delta, FxInvalidValue});
    }
    Registers.Reserve(actor->RegisterNodes.Size);
    for (u32 i = 0; i < actor->RegisterNodes.Size; i++)
        AddRegister(actor->RegisterNodes[i]);
}

u32 FxActorInstance::Tick(double appTime, float audioTime)
{
    const float time = static_cast<float>(appTime);
    for (u32 i = 0; i < Registers.Size; i++) {
        FxRegister& reg = Registers[i];
        if (reg.FirstValue == FxInvalidValue)
            continue;
        if (reg.InterpStartTime == FxInvalidValue)
            reg.InterpStartTime = time;
        if (reg.FirstInterpInverse == 0.f) {
            reg.RegisterValue = reg.FirstValue;
            continue;
        }
        float t = (time - reg.InterpStartTime) * reg.FirstInterpInverse;
        if (!(t < 1.f) && reg.NextValue != FxInvalidValue) {
            reg.InterpStartTime = time;
            reg.InterpStartValue = reg.FirstValue;
            reg.FirstValue = reg.NextValue;
            reg.FirstInterpInverse = reg.NextInterpInverse;
            reg.NextValue = FxInvalidValue;
            t = 0.f;
        }
        const float from = reg.InterpStartValue;
        const float to = reg.FirstValue;
        float value = from;
        if (t > 0.f)
            value = t < 1.f ? ((from * 2.f - to * 2.f) * t + (to * 3.f - from * 3.f)) * t * t + from : to;
        reg.RegisterValue = value;
    }
    if (Player.State != PS_Stopped)
        return Player.Tick(appTime, audioTime);
    if (!TickWhenStopped)
        return PS_Stopped;
    FxFaceGraph& graph = Actor->FaceGraph;
    for (u32 i = 0; i < graph.Nodes.Size; i++) {
        graph.Nodes[i]->Value = FxInvalidValue;
        graph.Nodes[i]->TrackValue = FxInvalidValue;
        graph.Nodes[i]->UserValue = FxInvalidValue;
    }
    if (graph.CurrentTimeType != 0xffffffff) {
        const FxArray<FxFaceGraphNode*>& nodes = graph.NodeTypes[graph.CurrentTimeType].Nodes;
        for (u32 i = 0; i < nodes.Size; i++)
            nodes[i]->SetTrackValue(time);
    }
    return PS_Playing;
}

void FxActorInstance::EvaluateAnim(const FxName& animName, const FxName& groupName, float time)
{
    Player.Play(animName, groupName, false);
    Player.EvaluateAt(time);
    Player.Stop();
}

bool FxActorInstance::AddRegister(FxFaceGraphNode* node)
{
    for (u32 i = 0; i < Registers.Size; i++) {
        if (Registers[i].Node == node)
            return false;
    }
    Registers.PushBack({node, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, FxInvalidValue, FxFaceGraphNode::UserAdd});
    return true;
}

FxRegister* FxActorInstance::FindRegister(const FxName& name)
{
    for (u32 i = 0; i < Registers.Size; i++) {
        if (Registers[i].Node->GetName() == name)
            return &Registers[i];
    }
    return nullptr;
}

bool FxActorInstance::SetRegister(const FxName& name, u32 operation, float firstValue, float firstDuration,
                                  float nextValue, float nextDuration)
{
    FxRegister* reg = FindRegister(name);
    if (!reg) {
        if (!Actor->AddRegister(name))
            return false;
        reg = &Registers[Registers.Size - 1]; // the actor adds it to each of its instances
        if (firstValue == FxInvalidValue)
            reg->RegisterValue = FxInvalidValue;
    } else {
        if (firstValue == FxInvalidValue)
            reg->RegisterValue = FxInvalidValue;
        else if (reg->RegisterValue == FxInvalidValue)
            reg->RegisterValue = 0.f;
        reg->InterpStartValue = reg->RegisterValue;
        reg->InterpStartTime = FxInvalidValue;
    }
    reg->FirstValue = firstValue;
    reg->NextValue = nextValue;
    reg->FirstInterpInverse = firstDuration == 0.f ? 0.f : 1.f / firstDuration;
    reg->NextInterpInverse = nextDuration == 0.f ? 0.f : 1.f / nextDuration;
    reg->Operation = operation;
    return true;
}

float FxActorInstance::GetRegister(const FxName& name)
{
    if (const FxRegister* reg = FindRegister(name))
        return reg->Value;
    return Actor->AddRegister(name) ? Registers[Registers.Size - 1].Value : 0.f;
}

} // namespace Face
} // namespace OC3Ent
