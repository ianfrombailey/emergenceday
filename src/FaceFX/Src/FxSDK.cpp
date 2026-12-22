// FaceFX's start and end, and what it says about itself.
#include "FxActorInstance.h"
#include "FxUnrealNodes.h"

namespace OC3Ent {
namespace Face {

void FxSDKStartup(const FxMemoryAllocationPolicy* policy)
{
    FxMemoryStartup(policy);
    FxClass::Startup();
    FxName::Startup();
    FxObject::StaticClass();
    FxRefObject::StaticClass();
    FxRefString::StaticClass();
    FxNamedObject::StaticClass();
    FxBone::StaticClass();
    FxFaceGraphNode::StaticClass();
    FxFaceGraphNodeUserProperty::StaticClass();
    FxFaceGraphNodeLink::StaticClass();
    FxBonePoseNode::StaticClass();
    FxCombinerNode::StaticClass();
    FxCurrentTimeNode::StaticClass();
    FxDeltaNode::StaticClass();
    FxGenericTargetProxy::StaticClass();
    FxGenericTargetNode::StaticClass();
    FxMorphTargetNode::StaticClass();
    FxFaceGraph::StaticClass();
    FxAnimCurve::StaticClass();
    FxAnimGroup::StaticClass();
    FxAnimSet::StaticClass();
    FxAnim::StaticClass();
    FxActor::StaticClass();
    FxActorInstance::StaticClass();
    FUnrealFaceFXNode::StaticClass();
    FUnrealFaceFXMaterialParameterNode::StaticClass();
    FUnrealFaceFXMorphNode::StaticClass();
    FxLinkFn::Startup();
    FxArchive::Startup();
    FxActor::Startup();
}

void FxSDKShutdown()
{
    FxActor::Shutdown();
    FxArchive::Shutdown();
    FxLinkFn::Shutdown();
    FxName::Shutdown();
    FxClass::Shutdown();
    FxMemoryShutdown();
}

u32 FxSDKGetVersion() { return 1600; }
u32 FxSDKGetLicenseeVersion() { return 1000; }
FxString FxSDKGetLicenseeName() { return FxString("Unreal Engine 3 Licensee"); }
FxString FxSDKGetLicenseeProjectName() { return FxString("Unreal Engine 3 Project"); }

} // namespace Face
} // namespace OC3Ent
