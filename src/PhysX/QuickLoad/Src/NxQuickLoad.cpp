#include "NxQuickLoad.h"

#include "MemoryStreams.h"
#include "NpMeshes.h"
#include "NpSceneLock.h"
#include "NxCooking.h"
#include "NxScene.h"
#include "QuickLoadAllocator.h"

#include <algorithm>
#include <cstdio>

// 8293cd08
static void WriteSize(u32 value, bool mismatch, NxStream& stream)
{
    stream.storeDword(mismatch ? __builtin_bswap32(value) : value);
}

static u32 ReadSize(bool mismatch, const NxStream& stream)
{
    const u32 value = stream.readDword();
    return mismatch ? __builtin_bswap32(value) : value;
}

// 8293cd78
bool NxInitQuickLoad(NxPhysicsSDK* sdk)
{
    if (GQuickLoad.Sdk)
    {
        GQuickLoad.ReportError(NXE_INTERNAL_ERROR, "NxQuickLoad alreay initialized.", 0x344);
        return false;
    }
    if (!sdk)
        return false;
    GQuickLoad.Sdk = sdk;
    return true;
}

#if defined(EDAY_CENSUS)
// the last convex meshes let go of with the count they had. a shape that still has one is told and leaves it alone
static struct FReleased { const void* Mesh; u32 Count; } GReleased[512];
static u32 GReleasedNext;
bool WasConvexMeshReleased(const void* mesh)
{
    for (u32 i = 0; i < 512; i++) {
        const u32 at = (GReleasedNext - 1 - i) & 511;
        if (GReleased[at].Mesh != mesh)
            continue;
        std::fprintf(stderr, "CONVEX MESH GONE BEFORE ITS SHAPE: %p, let go %u meshes ago with a count of %d\n", mesh, i, static_cast<int>(GReleased[at].Count));
        return true;
    }
    return false;
}
#endif

// port: a step may run beside the game. what its thread asks for while the allocator serves a mesh would lie in the mesh's block and go with it
static void EndStepFirst()
{
    if (GNpSettleStep)
        GNpSettleStep();
}

// 8293ce20: loads the mesh once to measure it.
bool NxCookConvexMeshQL(const NxConvexMeshDesc& desc, NxStream& stream)
{
    MemoryWriteStream cooked;
    if (!NxCookConvexMesh(desc, cooked))
    {
        GQuickLoad.ReportError(NXE_INTERNAL_ERROR, "Failed to perform standard cooking of convex mesh.", 0x35a);
        return false;
    }

    EndStepFirst();
    GQuickLoad.SetTracking(true);
    NxConvexMesh* mesh = GQuickLoad.Sdk->createConvexMesh(MemoryReadStream(cooked.Data));
    GQuickLoad.SetTracking(false);
    if (!mesh)
    {
        GQuickLoad.ReportError(NXE_INTERNAL_ERROR, "Failed to create convex mesh.", 0x366);
        return false;
    }
    GQuickLoad.Sdk->releaseConvexMesh(*mesh);

    const bool mismatch = NxPlatformMismatch();
    WriteSize(GQuickLoad.PersistentSize, mismatch, stream);
    WriteSize(GQuickLoad.TemporarySize, mismatch, stream);
    WriteSize(GQuickLoad.Alignment, mismatch, stream);
    return NxCookConvexMesh(desc, stream);
}

// 8293d7f0
NxConvexMesh* NxCreateConvexMeshQL(const NxStream& stream)
{
    const bool mismatch = NxPlatformMismatch();
    const u32 persistentSize = ReadSize(mismatch, stream);
    const u32 temporarySize = ReadSize(mismatch, stream);
    const u32 alignment = ReadSize(mismatch, stream);
    EndStepFirst();
    // the sizes are those of the console, objects with 64 bit pointers need more.
    GQuickLoad.SetAccelerating(true, persistentSize * 2, temporarySize * 2, std::max(alignment, 16u));
    NxConvexMesh* mesh = GQuickLoad.Sdk->createConvexMesh(stream);
    GQuickLoad.SetAccelerating(false, 0, 0, 0);
    // the mesh is freed with its block, the sdk must not delete it again.
    if (mesh)
        GQuickLoad.Sdk->forgetConvexMesh(*mesh);
#if defined(EDAY_CENSUS)
    for (FReleased& one : GReleased)
        if (mesh && one.Mesh == static_cast<NpConvexMesh&>(*mesh).Core)
            one.Mesh = nullptr;
#endif
    return mesh;
}

// 8293d648: the inner mesh is the first object in the block.
void NxReleaseConvexMeshQL(NxConvexMesh& mesh)
{
#if defined(EDAY_CENSUS)
    GReleased[GReleasedNext++ & 511] = {static_cast<NpConvexMesh&>(mesh).Core, mesh.UseCount};
#endif
    GQuickLoad.Inner->free(dynamic_cast<void*>(static_cast<NpConvexMesh&>(mesh).Core));
}
