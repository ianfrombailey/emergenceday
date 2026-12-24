// empty functions of the primitives and the script properties.
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnOctree.h"

UBOOL UPrimitiveComponent::LineCheck(FCheckResult& result, const FVector& end, const FVector& start, const FVector& extent, DWORD traceFlags) { return 1; } // 823e2388
UBOOL UPrimitiveComponent::PointCheck(FCheckResult& result, const FVector& location, const FVector& extent, DWORD traceFlags) { return 1; } // 823e2388
void PropagatePropertyChange(UObject* object, UProperty* property, INT offset) {} // slot 0xc of 82bbdeb0, 82482408

