#include "FxUnrealNodes.h"

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_NODE(FUnrealFaceFXNode, FxGenericTargetNode)
FX_IMPLEMENT_NODE(FUnrealFaceFXMaterialParameterNode, FUnrealFaceFXNode)
FX_IMPLEMENT_NODE(FUnrealFaceFXMorphNode, FUnrealFaceFXNode)

FUnrealFaceFXMaterialParameterNode::FUnrealFaceFXMaterialParameterNode()
{
    IsPlaceable = true;
    FxFaceGraphNodeUserProperty slot(FxFaceGraphNodeUserProperty::Integer);
    slot.SetName("Material Slot Id");
    slot.SetIntegerProperty(0);
    AddUserProperty(slot);
    FxFaceGraphNodeUserProperty parameter(FxFaceGraphNodeUserProperty::String);
    parameter.SetName("Parameter Name");
    parameter.SetStringProperty("Param");
    AddUserProperty(parameter);
}

FUnrealFaceFXMorphNode::FUnrealFaceFXMorphNode()
{
    IsPlaceable = true;
    FxFaceGraphNodeUserProperty target(FxFaceGraphNodeUserProperty::String);
    target.SetName("Target Name");
    target.SetStringProperty("Target");
    AddUserProperty(target);
}

} // namespace Face
} // namespace OC3Ent
