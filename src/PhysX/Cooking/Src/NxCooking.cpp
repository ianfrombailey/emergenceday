#include "NxCooking.h"

#include "ConvexMeshBuilder.h"
#include "FoundationSDK.h"
#include "HullLibrary.h"
#include "IceCore.h"
#include "NxStream.h"
#include "TriangleMesh.h"
#include "TriangleMeshBuilder.h"

namespace
{
// hands the memory calls of ice and opcode to the user's allocator.
class IceAllocatorAdaptor final : public IceAllocator
{
public:
    // 828fb398
    void* malloc(size_t size, u32 type) override { return User->malloc(size, static_cast<int>(type)); }
    // 828fb3b8
    void* mallocDebug(size_t size, const char* file, u32 line, const char* className, u32 type) override
    {
        return User->mallocDEBUG(size, file, static_cast<int>(line), className, static_cast<int>(type));
    }
    void* realloc(void* memory, size_t size) override { return User->realloc(memory, size); }
    void free(void* memory) override { User->free(memory); }

    NxUserAllocator* User = nullptr;
};

NxCookingParams GCookingParams{PLATFORM_XENON, 0.025f, false};  // 82bd26d0
bool GCookingInitialized = false;                               // 82bd26dc
FoundationSDK* GCookingFoundation = nullptr;                    // 82bd26e0
IceAllocatorAdaptor GIceAllocatorAdaptor;                       // 82bb4cf4

constexpr const char* COOKING_FILE = NX_SOURCE_FILE("Cooking\\Src\\Cooking.cpp");
constexpr u32 NX_CF_USE_LEGACY_COOKER = 0x10;
}

bool IsValid(const NxConvexMeshDesc& desc)
{
    if (desc.numVertices < 3 || (desc.numVertices > 0xffff && desc.flags & NX_CF_16_BIT_INDICES))
        return false;
    if (!desc.points || desc.pointStrideBytes < sizeof(NxVec3))
        return false;
    if (!desc.triangles)
        return desc.flags & NX_CF_COMPUTE_CONVEX;
    if (desc.numTriangles < 2)
        return false;
    return desc.triangleStrideBytes >= 3 * (desc.flags & NX_CF_16_BIT_INDICES ? sizeof(u16) : sizeof(u32));
}

bool IsValid(const NxTriangleMeshDesc& desc)
{
    if (desc.numVertices < 3 || (!desc.triangles && desc.numVertices % 3 != 0))
        return false;
    if (desc.materialIndices && desc.materialIndexStride < sizeof(u16))
        return false;
    if (desc.numVertices > 0xffff && desc.flags & NX_MF_16_BIT_INDICES)
        return false;
    if (!desc.points || desc.pointStrideBytes < sizeof(NxVec3))
        return false;
    return !desc.triangles
        || desc.triangleStrideBytes >= 3 * (desc.flags & NX_MF_16_BIT_INDICES ? sizeof(u16) : sizeof(u32));
}

// 828fb1a8
bool NxSetCookingParams(const NxCookingParams& params)
{
    GCookingParams = params;
    return true;
}

// 828fb1d8
const NxCookingParams& NxGetCookingParams()
{
    return GCookingParams;
}

// 828fb1e8
bool NxPlatformMismatch()
{
    return NxHostIsBigEndian == (GCookingParams.targetPlatform == PLATFORM_PC);
}

// 828fb220
bool NxInitCooking(NxUserAllocator* allocator, NxUserOutputStream* output)
{
    if (GCookingInitialized)
        return true;
    GCookingInitialized = true;
    if (GCookingFoundation)
        return true;
    GCookingFoundation = FoundationSDK::Create(NX_FOUNDATION_SDK_VERSION, output, allocator);
    if (!GCookingFoundation)
        return false;
    if (allocator)
    {
        GIceAllocatorAdaptor.User = allocator;
        SetIceAllocator(&GIceAllocatorAdaptor);
    }
    GCookingParams = {PLATFORM_XENON, 0.025f, false};
    return true;
}

// 828fb2c8
void NxCloseCooking()
{
    if (!GCookingInitialized)
        return;
    GCookingInitialized = false;
    if (GCookingFoundation)
        GCookingFoundation->release();
    GCookingFoundation = nullptr;
}

bool NxCookingReady()
{
    return GCookingFoundation;
}

// 828fb3d8
bool NxCookConvexMesh(const NxConvexMeshDesc& userDesc, NxStream& stream)
{
    if (!GCookingFoundation || !IsValid(userDesc))
        return false;

    NxConvexMeshDesc desc = userDesc;
    const bool compute = desc.flags & NX_CF_COMPUTE_CONVEX;
    const bool inflate = compute && desc.flags & NX_CF_INFLATE_CONVEX;
    const bool legacy = compute && desc.flags & NX_CF_USE_LEGACY_COOKER;
    if (legacy)
    {
        NxReportError(NXE_INVALID_PARAMETER, COOKING_FILE, 0x108, nullptr,
            "NxCookConvexMesh: Warning, NX_CF_USE_LEGACY_COOKER is deprecated and should not be used.");
    }

    HullResult hull;
    if (!legacy)
    {
        HullDesc hullDesc;
        hullDesc.Flags = HULL_TRIANGLES | HULL_SKIN_WIDTH;
        hullDesc.VertexCount = desc.numVertices;
        hullDesc.Vertices = desc.points;
        hullDesc.VertexStride = desc.pointStrideBytes;
        hullDesc.SkinWidth = inflate ? GCookingParams.skinWidth : 0.0f;
        if (CreateConvexHull(hullDesc, hull))
        {
            desc.numVertices = hull.VertexCount;
            desc.points = hull.Vertices;
            desc.pointStrideBytes = sizeof(NxVec3);
            desc.numTriangles = hull.FaceCount;
            desc.triangles = hull.Indices;
            desc.triangleStrideBytes = 3 * sizeof(u32);
            desc.flags &= NX_CF_USE_UNCOMPRESSED_NORMALS;
        }
    }

    ConvexMeshBuilder builder;
    const bool loaded = builder.LoadFromDesc(desc);
    if (loaded)
        builder.Save(stream, desc.flags & NX_CF_USE_UNCOMPRESSED_NORMALS);
    // the original only does this for an inflated hull.
    ReleaseHullResult(hull);
    return loaded;
}

// 828fb7b0
bool NxCookTriangleMesh(const NxTriangleMeshDesc& desc, NxStream& stream)
{
    if (!GCookingFoundation || !IsValid(desc))
        return false;
    TriangleMeshBuilder builder;
    if (!builder.LoadFromDesc(desc))
        return false;
    builder.Save(stream);
    return true;
}

namespace
{
class CookingLibrary final : public NxCookingInterface
{
public:
    bool NxSetCookingParams(const NxCookingParams& params) override { return ::NxSetCookingParams(params); }    // 828fb700
    const NxCookingParams& NxGetCookingParams() override { return ::NxGetCookingParams(); }
    bool NxPlatformMismatch() override { return ::NxPlatformMismatch(); }
    // 828fb728
    bool NxInitCooking(NxUserAllocator* allocator, NxUserOutputStream* output) override { return ::NxInitCooking(allocator, output); }
    void NxCloseCooking() override { ::NxCloseCooking(); }
    // 828fb978
    bool NxCookTriangleMesh(const NxTriangleMeshDesc& desc, NxStream& stream) override { return ::NxCookTriangleMesh(desc, stream); }
    bool NxCookConvexMesh(const NxConvexMeshDesc& desc, NxStream& stream) override { return ::NxCookConvexMesh(desc, stream); }  // 828fb7a0
    bool NxCookClothMesh(const NxClothMeshDesc& desc, NxStream& stream) override { return ::NxCookClothMesh(desc, stream); }     // 828fbbc0
    // 828fb738
    bool NxCreatePMap(NxPMap& pmap, const TriangleMesh& mesh, u32 density, NxUserOutputStream* output) override
    {
        return CreatePMap(pmap, mesh, density, output);
    }
    bool NxReleasePMap(NxPMap& pmap) override { return ReleasePMap(pmap); }     // 828fb750
};

CookingLibrary GCookingLibrary;
}

NxCookingInterface& NxGetCookingInterface() { return GCookingLibrary; }
