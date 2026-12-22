#include "FxFaceGraphNode.h"

namespace OC3Ent {
namespace Face {

// 82136100: nothing corrected yet
static const float NoCorrection = 3.40282347e+38f;

FX_IMPLEMENT_CLASS_BASE(FxFaceGraphNodeUserProperty, 0, FxNamedObject::StaticClass(), ConstructObject)
FxObject* FxFaceGraphNodeUserProperty::ConstructObject() { return FxNew<FxFaceGraphNodeUserProperty>(); }
FX_IMPLEMENT_CLASS(FxFaceGraphNodeLink, 0, FxObject)
FX_IMPLEMENT_ABSTRACT_CLASS(FxFaceGraphNode, 2, FxNamedObject)
FX_IMPLEMENT_NODE(FxCombinerNode, FxFaceGraphNode)
FX_IMPLEMENT_NODE(FxCurrentTimeNode, FxFaceGraphNode)
FX_IMPLEMENT_NODE(FxDeltaNode, FxFaceGraphNode)
FX_IMPLEMENT_CLASS(FxBonePoseNode, 0, FxFaceGraphNode)
FX_IMPLEMENT_NODE_CLONE(FxBonePoseNode)
FX_IMPLEMENT_ABSTRACT_CLASS(FxGenericTargetProxy, 0, FxObject)
FX_IMPLEMENT_NODE(FxGenericTargetNode, FxFaceGraphNode)
FX_IMPLEMENT_NODE(FxMorphTargetNode, FxGenericTargetNode)

// user properties

FxFaceGraphNodeUserProperty::FxFaceGraphNodeUserProperty(u32 type) : Type(type), IntegerProperty(0), RealProperty(0.f)
{
    if (Type == String) {
        Strings.Reserve(1);
        Strings.PushBack(FxString(0u));
    }
}

void FxFaceGraphNodeUserProperty::Serialize(FxArchive& archive)
{
    FxNamedObject::Serialize(archive);
    FxSerializeVersion(archive, StaticClass());
    archive << Type << IntegerProperty << RealProperty << Strings;
}

// links

void FxFaceGraphNodeLink::Serialize(FxArchive& archive)
{
    FxObject::Serialize(archive);
    FxSerializeVersion(archive, StaticClass());
    archive << InputName << LinkFnName << Params;
    if (archive.IsLoading())
        LinkFn = FxLinkFn::FindLinkFn(LinkFnName);
}

void FxFaceGraphNodeLink::SetNode(FxFaceGraphNode* node)
{
    if (node) {
        Node = node;
        InputName = node->GetName();
    } else {
        InputName = FxName::NullName;
    }
}

float FxFaceGraphNodeLink::GetTransformedValue() const { return LinkFn->Evaluate(Node->GetValue(), Params); }

float FxFaceGraphNodeLink::GetCorrection(float correction) const
{
    if (correction == NoCorrection)
        correction = 0.f;
    float value = Node->GetValue();
    float share = 0.f;
    if (value > 0.f)
        share = value / Node->Max;
    else if (value < 0.f)
        share = -value / Node->Min;
    const float factor = Params.Parameters.Size ? Params.Parameters[0] : LinkFn->GetParamDefaultValue(0);
    correction = factor * share + correction;
    return correction < 1.f ? correction : 1.f;
}

// the node base

void FxFaceGraphNode::Serialize(FxArchive& archive)
{
    FxNamedObject::Serialize(archive);
    u16 version = FxSerializeVersion(archive, StaticClass());
    archive << Min << Max << InputOperation << Inputs;
    if (version != 0)
        archive << UserProperties;
    if (version > 1) {
        u32 outputs = Outputs.Size;
        archive << outputs;
        if (archive.IsLoading())
            Outputs.Reserve(outputs);
    }
}

void FxFaceGraphNode::CopyData(FxFaceGraphNode* other)
{
    if (!other)
        return;
    other->SetName(Name);
    other->Min = Min;
    other->Max = Max;
    other->InputOperation = InputOperation;
    for (u32 i = 0; i < UserProperties.Size; i++)
        other->ReplaceUserProperty(UserProperties[i]);
}

float FxFaceGraphNode::GetValue()
{
    if (Value != FxInvalidValue)
        return Value;
    if (Inputs.Size == 0) {
        if (TrackValue != FxInvalidValue)
            Value = TrackValue;
        if (UserValue != FxInvalidValue) {
            if (Value == FxInvalidValue)
                Value = UserOperation == UserAdd ? 0.f : 1.f;
            if (UserOperation == UserAdd)
                Value = UserValue + Value;
            else if (UserOperation == UserMultiply)
                Value = UserValue * Value;
            else if (UserOperation == UserReplace)
                Value = UserValue;
        }
    } else {
        float value = InputOperation == InputSum ? 0.f : 1.f;
        float correction = NoCorrection;
        for (u32 i = 0; i < Inputs.Size; i++) {
            const FxFaceGraphNodeLink& link = Inputs[i];
            if (link.LinkFn->IsCorrective)
                correction = link.GetCorrection(correction);
            else if (InputOperation == InputSum)
                value = link.GetTransformedValue() + value;
            else if (InputOperation == InputProduct)
                value = link.GetTransformedValue() * value;
        }
        if (TrackValue != FxInvalidValue)
            value = TrackValue + value;
        if (UserValue != FxInvalidValue) {
            if (UserOperation == UserAdd)
                value = UserValue + value;
            else if (UserOperation == UserMultiply)
                value = UserValue * value;
            else if (UserOperation == UserReplace)
                value = UserValue;
        }
        if (correction != NoCorrection)
            value = (1.f - correction) * value;
        Value = value;
    }
    if (Value == FxInvalidValue) {
        Value = 0.f;
    } else {
        float value = Value > Max ? Max : Value;
        Value = value < Min ? Min : value;
    }
    return Value;
}

u32 FxFaceGraphNode::FindUserProperty(const FxName& name) const
{
    for (u32 i = 0; i < UserProperties.Size; i++) {
        if (UserProperties[i].GetName() == name)
            return i;
    }
    return 0xffffffff;
}

void FxFaceGraphNode::ReplaceUserProperty(const FxFaceGraphNodeUserProperty& property)
{
    u32 index = FindUserProperty(property.GetName());
    if (index != 0xffffffff)
        UserProperties[index] = property;
}

void FxFaceGraphNode::AddUserProperty(const FxFaceGraphNodeUserProperty& property)
{
    if (FindUserProperty(property.GetName()) == 0xffffffff)
        UserProperties.PushBack(property);
}

// the node types

float FxCurrentTimeNode::GetValue()
{
    if (Value == FxInvalidValue) {
        Value = TrackValue;
        if (UserValue != FxInvalidValue) {
            if (UserOperation == UserAdd)
                Value = UserValue + TrackValue;
            else if (UserOperation == UserMultiply)
                Value = UserValue * TrackValue;
            else if (UserOperation == UserReplace)
                Value = UserValue;
        }
    }
    if (Value == FxInvalidValue)
        Value = 0.f;
    return Value;
}

float FxDeltaNode::GetValue()
{
    if (Value == FxInvalidValue && Inputs.Size != 0) {
        float value = Inputs[0].GetTransformedValue();
        Value = PreviousValue == FxInvalidValue ? 0.f : value - PreviousValue;
        PreviousValue = value;
    }
    if (Value == FxInvalidValue)
        Value = 0.f;
    return Value;
}

bool FxDeltaNode::AddInputLink(const FxFaceGraphNodeLink& link)
{
    if (Inputs.Size != 0)
        return false;
    FxFaceGraphNode::AddInputLink(link);
    if (FxFaceGraphNode* input = Inputs[0].Node) {
        float span = input->Max - input->Min;
        SetMax(span);
        SetMin(-span);
    }
    return true;
}

void FxBonePoseNode::Serialize(FxArchive& archive)
{
    FxFaceGraphNode::Serialize(archive);
    FxSerializeVersion(archive, StaticClass());
    archive << Bones;
}

void FxBonePoseNode::CopyData(FxFaceGraphNode* other)
{
    if (!other)
        return;
    FxFaceGraphNode::CopyData(other);
    if (FxBonePoseNode* pose = FxCast<FxBonePoseNode>(other))
        pose->Bones = Bones;
}

void FxGenericTargetNode::DeleteProxy()
{
    if (!Proxy)
        return;
    u32 size = Proxy->GetClassDesc()->GetSize();
    Proxy->Destroy();
    FxFree(Proxy, size);
    Proxy = nullptr;
}

void FxGenericTargetNode::SetProxy(FxGenericTargetProxy* proxy)
{
    DeleteProxy();
    Proxy = proxy;
    proxy->Node = this;
}

void FxGenericTargetNode::UpdateTarget()
{
    if (Proxy)
        Proxy->Update(FxFaceGraphNode::GetValue());
}

void FxGenericTargetNode::CopyData(FxFaceGraphNode* other)
{
    if (!other)
        return;
    FxFaceGraphNode::CopyData(other);
    FxGenericTargetNode* target = FxCast<FxGenericTargetNode>(other);
    if (!target || !Proxy)
        return;
    FxGenericTargetProxy* proxy = FxCast<FxGenericTargetProxy>(Proxy->GetClassDesc()->ConstructObject());
    proxy->Copy(Proxy);
    proxy->Node = target;
    target->SetProxy(proxy);
}

FxMorphTargetNode::FxMorphTargetNode()
{
    IsPlaceable = true;
    FxFaceGraphNodeUserProperty target(FxFaceGraphNodeUserProperty::String);
    target.SetName("Morph Target Name");
    target.SetStringProperty("Target");
    AddUserProperty(target);
}

} // namespace Face
} // namespace OC3Ent
