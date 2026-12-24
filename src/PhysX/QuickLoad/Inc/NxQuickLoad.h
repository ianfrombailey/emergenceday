// makes convex meshes with one allocation each. their cooked data starts with the sizes that takes.
#pragma once

#include "NxFoundation.h"
#include "NxMeshDescs.h"

class NxConvexMesh;
class NxPhysicsSDK;
class NxStream;

// stands between the sdk and the user's allocator.
NxUserAllocator* NxCreateQuickLoadAllocator(NxUserAllocator& allocator, u32 alignment = 4); // 8293d670
bool NxInitQuickLoad(NxPhysicsSDK* sdk);                                    // 8293cd78
bool NxCookConvexMeshQL(const NxConvexMeshDesc& desc, NxStream& stream);    // 8293ce20
NxConvexMesh* NxCreateConvexMeshQL(const NxStream& stream);                 // 8293d7f0
void NxReleaseConvexMeshQL(NxConvexMesh& mesh);                             // 8293d648
