// turns the user's points and triangles into the data the sdk loads its meshes from.
#pragma once

#include "NxFoundation.h"
#include "NxMeshDescs.h"

class NxStream;
struct NxClothMeshDesc;
struct NxSimpleTriangleMesh;

enum NxPlatform : u32
{
    PLATFORM_PC = 0,
    PLATFORM_XENON = 1,
    PLATFORM_PLAYSTATION3 = 2,
};

struct NxCookingParams
{
    NxPlatform targetPlatform;              // 00
    NxReal skinWidth;                       // 04
    bool hintCollisionSpeed;                // 08
};

bool NxInitCooking(NxUserAllocator* allocator, NxUserOutputStream* output); // 828fb220
void NxCloseCooking();                                                      // 828fb2c8
const NxCookingParams& NxGetCookingParams();                                // 828fb1d8
bool NxSetCookingParams(const NxCookingParams& params);                     // 828fb1a8
bool NxPlatformMismatch();                                                  // 828fb1e8
bool NxCookConvexMesh(const NxConvexMeshDesc& desc, NxStream& stream);      // 828fb3d8
bool NxCookTriangleMesh(const NxTriangleMeshDesc& desc, NxStream& stream);  // 828fb7b0
bool NxCookClothMesh(const NxClothMeshDesc& desc, NxStream& stream);        // 828fba28
// a cloth for the software without masses and vertex flags.
bool NxCookClothMesh(const NxSimpleTriangleMesh& desc, NxStream& stream);
bool NxCookingReady();
