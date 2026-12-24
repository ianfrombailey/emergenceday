// the triangle mesh shape and its pages. numbers are console offsets.
#pragma once

#include "InteractionScene.h"
#include "SimpleShapes.h"
#include "SimTriangleMesh.h"

class ContactPair;
class MeshShapeSim;

enum MeshPagingMode : u32
{
    MESH_PAGING_MANUAL = 0,     // the game maps the pages
    MESH_PAGING_FALLBACK = 1,   // the game maps them, a pair with a page that is not mapped is left to the software
    MESH_PAGING_AUTO = 2,       // a page is mapped while something touches it
};

// 820767e8: a page of a mesh in the broad phase.
class MeshPage final : public PxActor
{
public:
    MeshPage(Scene* scene, MeshShapeSim* shape, u32 page, u32 group);

    void Destroy() override;
    bool IsReadyForSleeping() override { return true; }
    void UpdateEntity();

    u32 Page;                                           // 58
    MeshShapeSim* OwnerShape;                           // 5c
    PxActor* ShapeOwner;                                // 60: the actor of the mesh shape itself

private:
    NxBounds3 GetWorldBounds() const;
};

enum PageInteractionFlag : u32
{
    PAGE_COUNTED = 0x1,         // the page is in use because of this interaction
    PAGE_ASLEEP = 0x2,
    PAGE_IN_CONTACT = 0x4,      // the low level contacts of the pair have the page
};

// 82076aa0: something that touches a page. the pair with the mesh itself is made before it.
class MeshPageInteraction final : public Interaction
{
public:
    MeshPageInteraction(MeshPage* page, PxActor* other);
    ~MeshPageInteraction() override;

    bool IsActive() const override;                     // 829d5fd8
    void OnActivate() override { Acquire(); }           // 829dbb08
    void OnDeactivate() override { Sleep(); }           // 829dc6f0

    void Acquire();
    bool Sleep();
    void ReleasePage(bool always);
    // false when a low level contact did not take the page.
    bool AddPageToContacts();
    void RemovePageFromContacts();
    bool AreAllPagesMapped() const;
    // the software makes the contacts of the pair while a page is missing.
    void SetPairMapped(bool mapped);

    MeshPage* GetPage() const { return static_cast<MeshPage*>(Actors[0]); }     // 20

    ShapeSim* OtherShape;                               // 1c
    u32 Flags = 0;                                      // 24
    ContactPair* Pair;                                  // 28

private:
    template<class Function> void ForEachPageOfPair(Function function) const;
};

struct MeshPageSlot
{
    static constexpr u32 MAPPED_BY_GAME = 0x40000000;

    PxdHandle Instance;                                 // 00
    MeshPage* Actor;                                    // 04
    u32 UseCount;                                       // 08: with the bit above
    bool Unused;                                        // 0c: the instance can go
};

// 82076c28
class MeshShapeSim final : public SingleShapeSim<MeshShapeSim, TriangleMeshShape>
{
public:
    MeshShapeSim(const TriangleMeshCoreDesc& desc, Scene* scene, u32 id);
    void DeleteThis() override;

    void SetMesh(SimTriangleMesh* mesh);
    CoreTriangleMesh* GetMesh() const override { return Mesh; }
    NxTriangleMesh* GetNxMesh() const override { return Mesh->GetNxMesh(); }    // 829d6048
    bool MapPageInstance(u32 page) override;
    void UnmapPageInstance(u32 page) override;
    bool IsPageInstanceMapped(u32 page) const override;                         // 829da2e8
    u32 GetMeshFlags() const override { return MeshFlags; }                     // 829e4390
    bool GetTriangle(NxTriangle& world, NxTriangle* edge, u32* flags, u32 index, bool worldTranslation, bool worldRotation) const override;
    bool OverlapAABBTriangles(const NxBounds3& bounds, u32 flags, NxU32& count, const NxU32*& triangles) const override;

    void GetLocalBounds(NxBounds3& bounds) override { bounds = Mesh->Bounds; }  // 829d6008
    NxSphere GetLocalSphere() const override { return Mesh->Sphere; }           // 829d5fe0
    void ComputeWorldBounds(NxBounds3& bounds) override;
    void GetWorldSphere(NxSphere& sphere) const override;
    void OnBodyMoved() override;
    bool FollowsBodyAtOnce() const override { return true; }
    void OnMassFrameChanged() override;
    void LeaveScene() override;
    u16 GetTriangleMaterial(u32 triangle) const override { return Mesh->Materials ? Mesh->Materials[triangle] : Material; }
    bool HasTriangleMaterials() const override { return Mesh->Materials; }
    bool IsHeightField() const override { return Mesh->HeightFieldAxis != SimTriangleMesh::NO_AXIS; }
    bool HasPenetrationMap() const override { return Mesh->HasPMap(); }
    u32 GetApiTriangle(u32 triangle) const override { return Mesh->FaceRemap ? Mesh->FaceRemap[triangle] : triangle; }
    void OnLowLevelContactMade(ContactPair& pair) override;
    bool Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const override;
    bool CheckOverlapSphere(const NxSphere& sphere) const override;
    bool CheckOverlapOBB(const NxBox& box) const override;
    bool CheckOverlapAABB(const NxBounds3& bounds) const override;
    bool CheckOverlapCapsule(const NxCapsule& capsule) const override;

    void Visualize(NxDebugRenderable& renderable) override;
    void ReleaseShape() override;
    void ReleaseAllPages();
    // the instances of the pages that nothing needs any more.
    void ReleaseUnusedPages();
    void MapPageIfUsed(u32 page);
    void UnmapPage(u32 page);
    // the page has lost its last user.
    void QueueIfUnused(u32 page);

    SimTriangleMesh* Mesh = nullptr;                    // 14c
    u32 MeshFlags;                                      // 150
    u32 PagingMode;                                     // 154
    CoreArray<MeshPageSlot> Pages;                      // 158
    bool PagesQueued = false;                           // 16c: the shape is in the list of the scene

private:
    void SetPagePoses(const PxdAtomPose& pose);
    void CreatePageInstance(u32 page);
    // 829da888: the pairs that touch the page go to the low level or back to the software.
    void UpdatePairs(u32 page);
};
