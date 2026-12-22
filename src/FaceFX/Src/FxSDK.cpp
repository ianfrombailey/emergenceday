// FaceFX's start and end, and what it says about itself.
#include "FxAnimSet.h"

namespace OC3Ent {
namespace Face {

// 828f2828 also registers the bone, node, actor and unreal classes and starts the link functions and the actor list,
// which are not written yet.
void FxSDKStartup(const FxMemoryAllocationPolicy* policy)
{
    FxMemoryStartup(policy);
    FxClass::Startup();
    FxName::Startup();
    FxObject::StaticClass();
    FxRefObject::StaticClass();
    FxRefString::StaticClass();
    FxNamedObject::StaticClass();
    FxAnimCurve::StaticClass();
    FxAnimGroup::StaticClass();
    FxAnimSet::StaticClass();
    FxAnim::StaticClass();
    FxArchive::Startup();
}

void FxSDKShutdown()
{
    FxArchive::Shutdown();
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
