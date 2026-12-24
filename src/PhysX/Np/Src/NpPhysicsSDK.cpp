// the outer layer of the sdk: parameters, scenes and meshes.
#include "FoundationSDK.h"
#include "ConvexShapeSim.h"
#include "LoadedHeightField.h"
#include "LoadedTriangleMesh.h"
#include "PruningHandles.h"
#include "NpClothMesh.h"
#include "NpAllScenes.h"
#include "NpSceneImpl.h"
#include "Scene.h"
#include "SdkParameters.h"
#include "SimCCDSkeleton.h"
#include "VolumeIntegrals.h"

#define SDK_FILE NX_SOURCE_FILE("Physics\\src\\NpPhysicsSDK.cpp")

namespace
{
constexpr u32 HARDWARE_PAGE_SIZE = 0x10000;
constexpr u32 INTERNAL_VERSION = 0xfa;
constexpr u32 MAX_SKELETON_VERTICES = 64;

// 82bd2920: the reference that the sdk holds.
FoundationSDK* GSdkFoundation;

class PhysicsSDKImpl final : public NxPhysicsSDK, public NpPhysicsSDK, public NxParameterSource
{
public:
    PhysicsSDKImpl();
    virtual ~PhysicsSDKImpl();
    PhysicsSDKImpl(const PhysicsSDKImpl&) = delete;
    PhysicsSDKImpl& operator=(const PhysicsSDKImpl&) = delete;

    void release() override;
    bool setParameter(NxParameter parameter, NxReal value) override;
    NxReal getParameter(NxParameter parameter) const override { return NxGetSdkParameter(parameter); }  // 829515a0
    NxScene* createScene(const NxSceneDesc& desc) override;
    void releaseScene(NxScene& scene) override;
    u32 getNbScenes() const override { return Scenes.Size(); }                                          // 82951e08
    NxScene* getScene(u32 index) override { return Scenes[index]->Api; }                                // 82951e20
    NxTriangleMesh* createTriangleMesh(const NxStream& stream) override;
    void releaseTriangleMesh(NxTriangleMesh& mesh) override;
    NxHeightField* createHeightField(const NxHeightFieldDesc& desc) override;
    void releaseHeightField(NxHeightField& heightField) override;
    NpCCDSkeleton* createCCDSkeleton(const void* data, u32 size) override;
    NpCCDSkeleton* createCCDSkeleton(const NxSimpleTriangleMesh& mesh) override;
    void releaseCCDSkeleton(NpCCDSkeleton& skeleton) override;
    NxConvexMesh* createConvexMesh(const NxStream& stream) override;
    void releaseConvexMesh(NxConvexMesh& mesh) override;
    NxClothMesh* createClothMesh(NxStream& stream) override;
    void releaseClothMesh(NxClothMesh& mesh) override;
    u32 getNbClothMeshes() const override { return ClothMeshes.Size(); }
    NxClothMesh** getClothMeshes() override { return ClothMeshes.begin(); }
    u32 getInternalVersion(u32& apiRevision, u32& descRevision, u32& branchId) const override;
    void forgetConvexMesh(NxConvexMesh& mesh) override;
    NxFoundationSDK& getFoundationSDK() const override { return *GNxFoundation; }                       // 829515b8

private:
    NpCCDSkeleton* AddSkeleton(SimCCDSkeleton* core);

    NxArray<NxClothMesh*> ClothMeshes;                  // 08
    NxArray<NpTriangleMesh*> TriangleMeshes;            // 30
    NxArray<NpConvexMesh*> ConvexMeshes;                // 44
    NxArray<NpHeightField*> HeightFields;               // 58
    NxArray<NpCCDSkeleton*> Skeletons;                  // 6c
};

// runs body with all scenes locked.
template<class Result, class Body>
Result Locked(const char* function, int line, Result failed, const Body& body)
{
    return NpWithAllScenes(SDK_FILE, line, function, failed, body);
}

struct ReleaseErrors
{
    int lockLine;
    const char* function;
    int usedLine;
    const char* usedMessage;
    int missingLine;
    const char* missingMessage;
};

// deletes an object of the sdk that no shape uses any more.
template<class T, class Base>
void ReleaseObject(NxArray<T*>& objects, Base& object, u32 useCount, const ReleaseErrors& errors)
{
    Locked(errors.function, errors.lockLine, false, [&] {
        if (useCount != 0)
        {
            NxReportError(NXE_INVALID_OPERATION, SDK_FILE, errors.usedLine, nullptr, errors.usedMessage);
            return false;
        }
        for (u32 i = 0; i < objects.Size(); ++i)
        {
            if (objects[i] != &object)
                continue;
            delete objects[i];
            objects[i] = objects[objects.Size() - 1];
            objects.Truncate(objects.Size() - 1);
            return true;
        }
        NxReportError(NXE_INVALID_OPERATION, SDK_FILE, errors.missingLine, nullptr, errors.missingMessage);
        return false;
    });
}

// inline in 829542a8
bool IsValid(const NxSimpleTriangleMesh& mesh)
{
    const bool has16BitIndices = mesh.flags & NX_MF_16_BIT_INDICES;
    if (mesh.numVertices >= 0x10000 && has16BitIndices)
        return false;
    if (!mesh.points || mesh.pointStrideBytes < sizeof(NxVec3))
        return false;
    return !mesh.triangles || mesh.triangleStrideBytes >= (has16BitIndices ? 3 * sizeof(u16) : 3 * sizeof(u32));
}

// 82952de8 82965770
PhysicsSDKImpl::PhysicsSDKImpl()
{
    GNpPhysicsSDK = this;
    GNxParameters = this;
    NxResetSdkParameters();
    NxConnectLowLevel();
}

// 829553c0
PhysicsSDKImpl::~PhysicsSDKImpl()
{
    NpForgetObjectNames();
    for (NpScene* scene : Scenes)
        delete static_cast<NpSceneImpl*>(scene);
    for (NpTriangleMesh* mesh : TriangleMeshes)
        delete mesh;
    for (NpConvexMesh* mesh : ConvexMeshes)
        delete mesh;
    for (NpHeightField* heightField : HeightFields)
        delete heightField;
    for (NpCCDSkeleton* skeleton : Skeletons)
    {
        delete static_cast<SimCCDSkeleton*>(skeleton->Core);
        delete skeleton;
    }
    FreePrunerHandles();
    GNpPhysicsSDK = nullptr;
    GNxParameters = nullptr;
}

// 82951528
void PhysicsSDKImpl::release()
{
    delete this;
    if (GSdkFoundation)
        GSdkFoundation->release();
    GSdkFoundation = nullptr;
}

// 82951c80
bool PhysicsSDKImpl::setParameter(NxParameter parameter, NxReal value)
{
    return Locked("NpPhysicsSDK::setParameter", 0xb8, false, [&] { return NxSetSdkParameter(parameter, value); });
}

// 82953090
NxScene* PhysicsSDKImpl::createScene(const NxSceneDesc& desc)
{
    return Locked("NpPhysicsSDK::createScene", 0xd7, static_cast<NxScene*>(nullptr), [&]() -> NxScene* {
        if (!desc.isValid())
        {
            NxReportError(NXE_INVALID_PARAMETER, SDK_FILE, 0xd8, nullptr, "PhysicsSDK::createScene: desc.isValid() is false!");
            return nullptr;
        }
        auto* scene = new NpSceneImpl;
        SceneCoreDesc core;
        core.Gravity = desc.gravity;
        core.TriggerReport = desc.userTriggerReport;
        core.ContactReport = desc.userContactReport;
        if (desc.maxBounds)
            core.WorldBox = *desc.maxBounds;
        if (desc.limits)
            core.Limits = *desc.limits;
        core.ApiScene = scene;
        core.Scheduler = scene->SelectScheduler(desc.customScheduler);
        core.Flags = desc.flags;
        core.IsHardware = desc.simType == NX_SIMULATION_HW;
        // 82965268
        auto* simulation = new Scene(core);
        if (!simulation->LowLevelScene)
        {
            delete simulation;
            delete scene;
            NxReportError(NXE_INTERNAL_ERROR, SDK_FILE, 0x102, nullptr, "Unable to create scene.");
            return nullptr;
        }
        simulation->ContactModify = desc.userContactModify;
        scene->AttachCore(simulation);
        scene->LoadFromDesc(desc);
        Scenes.PushBack(scene);
        return scene;
    });
}

// 82951eb0
void PhysicsSDKImpl::releaseScene(NxScene& scene)
{
    // the lock goes with the scene, so the locks of all scenes are given back first.
    NpSceneImpl* found = Locked("NpPhysicsSDK::releaseScene", 0x117, static_cast<NpSceneImpl*>(nullptr), [&]() -> NpSceneImpl* {
        for (u32 i = 0; i < Scenes.Size(); ++i)
            if (Scenes[i]->Api == &scene)
                return static_cast<NpSceneImpl*>(Scenes[i]);
        NxReportError(NXE_INVALID_OPERATION, SDK_FILE, 0x131, nullptr, "PhysicsSDK::releaseScene: double deletion detected!");
        return nullptr;
    });
    if (!found)
        return;
    for (u32 i = 0; i < Scenes.Size(); ++i)
    {
        if (Scenes[i] != found)
            continue;
        Scenes[i] = Scenes[Scenes.Size() - 1];
        Scenes.Truncate(Scenes.Size() - 1);
        break;
    }
    delete found;
}

// 82953658
NxTriangleMesh* PhysicsSDKImpl::createTriangleMesh(const NxStream& stream)
{
    return Locked("NpPhysicsSDK::createTriangleMesh", 0x148, static_cast<NxTriangleMesh*>(nullptr), [&]() -> NxTriangleMesh* {
        auto* core = new LoadedTriangleMesh;
        auto* mesh = new NpTriangleMesh(core);
        core->SetNxMesh(mesh);
        if (!core->Load(stream))
        {
            delete mesh;
            return nullptr;
        }
        TriangleMeshes.PushBack(mesh);
        return mesh;
    });
}

// 82952110
void PhysicsSDKImpl::releaseTriangleMesh(NxTriangleMesh& mesh)
{
    ReleaseObject(TriangleMeshes, mesh, mesh.UseCount,
                  {0x16f, "NpPhysicsSDK::releaseTriangleMesh", 0x174, "PhysicsSDK::releaseTriangleMesh: instances of this mesh still exist!", 0x189,
                   "PhysicsSDK::releaseTriangleMesh: double deletion detected!"});
}

// 82953a68
NxConvexMesh* PhysicsSDKImpl::createConvexMesh(const NxStream& stream)
{
    return Locked("NpPhysicsSDK::createConvexMesh", 0x191, static_cast<NxConvexMesh*>(nullptr), [&]() -> NxConvexMesh* {
        auto* core = new SimConvexMesh;
        auto* mesh = new NpConvexMesh(core);
        core->ApiMesh = mesh;
        if (!core->Load(stream))
        {
            delete mesh;
            return nullptr;
        }
        ConvexMeshes.PushBack(mesh);
        return mesh;
    });
}

// 829523b0
void PhysicsSDKImpl::releaseConvexMesh(NxConvexMesh& mesh)
{
    ReleaseObject(ConvexMeshes, mesh, mesh.UseCount,
                  {0x1b6, "NpPhysicsSDK::releaseConvexMesh", 0x1bc, "PhysicsSDK::releaseConvexMesh: instances of this mesh still exist!", 0x1cf,
                   "PhysicsSDK::releaseConvexMesh: can't delete mesh: shape instances still exist or already deleted!"});
}

// in 8293d7f0: the mesh belongs to the caller from now on.
void PhysicsSDKImpl::forgetConvexMesh(NxConvexMesh& mesh)
{
    for (u32 i = 0; i < ConvexMeshes.Size(); ++i)
    {
        if (ConvexMeshes[i] == &mesh)
        {
            ConvexMeshes.ReplaceWithLast(i);
            return;
        }
    }
}

// 82953e88
NxHeightField* PhysicsSDKImpl::createHeightField(const NxHeightFieldDesc& desc)
{
    return Locked("NpPhysicsSDK::createHeightField", 0x1d7, static_cast<NxHeightField*>(nullptr), [&]() -> NxHeightField* {
        auto* core = new LoadedHeightField;
        auto* heightField = new NpHeightField(core);
        core->SetNxHeightField(heightField);
        if (!core->LoadFromDesc(desc))
        {
            delete heightField;
            return nullptr;
        }
        HeightFields.PushBack(heightField);
        return heightField;
    });
}

// 82952650
void PhysicsSDKImpl::releaseHeightField(NxHeightField& heightField)
{
    ReleaseObject(HeightFields, heightField, static_cast<NpHeightField&>(heightField).UseCount,
                  {0x1fc, "NpPhysicsSDK::releaseHeightField", 0x202, "PhysicsSDK::releaseHeightField: instances of this heightfield still exist!", 0x215,
                   "PhysicsSDK::releaseHeightField: can't delete heightfield: shape instances still exist or already deleted!"});
}

// 82951ac0 with the array around it
NpCCDSkeleton* PhysicsSDKImpl::AddSkeleton(SimCCDSkeleton* core)
{
    auto* skeleton = new NpCCDSkeleton;
    skeleton->Core = core;
    core->ApiSkeleton = skeleton;
    Skeletons.PushBack(skeleton);
    return skeleton;
}

// 829542a8
NpCCDSkeleton* PhysicsSDKImpl::createCCDSkeleton(const NxSimpleTriangleMesh& mesh)
{
    return Locked("NpPhysicsSDK::createCCDSkeleton", 0x21d, static_cast<NpCCDSkeleton*>(nullptr), [&]() -> NpCCDSkeleton* {
        if (!IsValid(mesh))
        {
            NxReportError(NXE_INVALID_PARAMETER, SDK_FILE, 0x21f, nullptr, "PhysicsSDK::createCCDSkeleton: desc.isValid() is false!");
            return nullptr;
        }
        if (mesh.numVertices > MAX_SKELETON_VERTICES)
        {
            NxReportError(NXE_INVALID_PARAMETER, SDK_FILE, 0x220, nullptr,
                          "PhysicsSDK::createCCDSkeleton: at the moment CCDSkeletons of more than 64 vertices are not supported!");
            return nullptr;
        }
        auto* core = new SimCCDSkeleton;
        if (core->Create(mesh))
            return AddSkeleton(core);
        delete core;
        return nullptr;
    });
}

// 82954780
NpCCDSkeleton* PhysicsSDKImpl::createCCDSkeleton(const void* data, u32 size)
{
    return Locked("NpPhysicsSDK::createCCDSkeleton", 0x23c, static_cast<NpCCDSkeleton*>(nullptr), [&]() -> NpCCDSkeleton* {
        if (!data || size == 0)
        {
            NxReportError(NXE_INVALID_PARAMETER, SDK_FILE, 0x23e, nullptr, "PhysicsSDK::createCCDSkeleton: both parameters must be nonzero!");
            return nullptr;
        }
        auto* core = new SimCCDSkeleton;
        if (core->Load(data, size) == size)
            return AddSkeleton(core);
        delete core;
        return nullptr;
    });
}

// 829528f0
void PhysicsSDKImpl::releaseCCDSkeleton(NpCCDSkeleton& skeleton)
{
    auto* core = static_cast<SimCCDSkeleton*>(skeleton.Core);
    const u32 count = Skeletons.Size();
    ReleaseObject(Skeletons, skeleton, skeleton.RefCount,
                  {0x264, "NpPhysicsSDK::releaseCCDSkeleton", 0x26a, "PhysicsSDK::releaseCCDSkeleton: instances of this mesh still exist!", 0x27d,
                   "PhysicsSDK::releaseCCDSkeleton: double deletion detected!"});
    if (Skeletons.Size() != count)
        delete core;
}

// 82954bf8: the mesh is given back even when the stream was not one.
NxClothMesh* PhysicsSDKImpl::createClothMesh(NxStream& stream)
{
    return Locked("NpPhysicsSDK::createClothMesh", 0x287, static_cast<NxClothMesh*>(nullptr), [&]() -> NxClothMesh* {
        auto* core = new ClothMeshBuilder;
        auto* mesh = new NpClothMesh(core);
        core->SetApiMesh(mesh);
        ClothMeshes.PushBack(mesh);
        core->Load(stream);
        return mesh;
    });
}

// 82952b90
void PhysicsSDKImpl::releaseClothMesh(NxClothMesh& mesh)
{
    Locked("NpPhysicsSDK::releaseClothMesh", 0x2a7, false, [&] {
        static_cast<NpClothMesh&>(mesh).Core.reset();
        for (u32 i = 0; i < ClothMeshes.Size(); ++i)
        {
            if (ClothMeshes[i] != &mesh)
                continue;
            ClothMeshes[i] = ClothMeshes[ClothMeshes.Size() - 1];
            ClothMeshes.Truncate(ClothMeshes.Size() - 1);
            delete &mesh;
            return true;
        }
        return false;
    });
}

// 829515c8
u32 PhysicsSDKImpl::getInternalVersion(u32& apiRevision, u32& descRevision, u32& branchId) const
{
    apiRevision = 5;
    descRevision = 2;
    branchId = 0;
    return INTERNAL_VERSION;
}
}

// 82959e38
NxPhysicsSDK& NpSceneImpl::getPhysicsSDK() { return *static_cast<PhysicsSDKImpl*>(GNpPhysicsSDK); }

// 829552e0
NxPhysicsSDK* NxCreatePhysicsSDK(u32 version, NxUserAllocator* allocator, NxUserOutputStream* output, const NxPhysicsSDKDesc& desc)
{
    if (version != NX_PHYSICS_SDK_VERSION || desc.hwPageSize != HARDWARE_PAGE_SIZE)
        return nullptr;
    // one sdk for the whole process.
    if (!GSdkFoundation)
        GSdkFoundation = FoundationSDK::Create(version, output, allocator);
    if (!GSdkFoundation)
        return nullptr;
    if (!GNpPhysicsSDK)
        new PhysicsSDKImpl;
    return static_cast<PhysicsSDKImpl*>(GNpPhysicsSDK);
}
