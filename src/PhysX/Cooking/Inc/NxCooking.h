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

struct NxPMap;
class TriangleMesh;

// 820560c4: the functions above as an object, for a cooking library that is loaded on its own.
class NxCookingInterface
{
public:
    virtual bool NxSetCookingParams(const NxCookingParams& params) = 0;                                         // 00
    virtual const NxCookingParams& NxGetCookingParams() = 0;                                                    // 04
    virtual bool NxPlatformMismatch() = 0;                                                                      // 08
    virtual bool NxInitCooking(NxUserAllocator* allocator, NxUserOutputStream* output) = 0;                     // 0c
    virtual void NxCloseCooking() = 0;                                                                          // 10
    virtual bool NxCookTriangleMesh(const NxTriangleMeshDesc& desc, NxStream& stream) = 0;                      // 14
    virtual bool NxCookConvexMesh(const NxConvexMeshDesc& desc, NxStream& stream) = 0;                          // 18
    virtual bool NxCookClothMesh(const NxClothMeshDesc& desc, NxStream& stream) = 0;                            // 1c
    virtual bool NxCreatePMap(NxPMap& pmap, const TriangleMesh& mesh, u32 density, NxUserOutputStream* output) = 0; // 20
    virtual bool NxReleasePMap(NxPMap& pmap) = 0;                                                               // 24
    virtual ~NxCookingInterface() = default;                                                                    // 28: 828fb758
};
// 82bb4cfc
NxCookingInterface& NxGetCookingInterface();
