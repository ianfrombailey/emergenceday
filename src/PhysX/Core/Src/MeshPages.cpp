#include "MeshShapeSim.h"

#include "Body.h"
#include "BodyShape.h"
#include "BroadPhaseVolume.h"
#include "ContactPair.h"
#include "PxdBroadPhase.h"
#include "PxdContact.h"
#include "Scene.h"

namespace
{
const char MeshFile[] = "Core\\Common\\src\\TriangleMeshShape.cpp";

bool PairHasPages(const MeshShapeSim& shape) { return shape.PagingMode == MESH_PAGING_FALLBACK || shape.PagingMode == MESH_PAGING_AUTO; }
}

// 829da958
MeshPage::MeshPage(Scene* scene, MeshShapeSim* shape, u32 page, u32 group)
    : PxActor(&scene->Framework, false, PX_ACTOR_MESH_PAGE), Page(page), OwnerShape(shape)
{
    PxdBroadPhaseEntityDesc desc;
    desc.type = PXD_ENTITY_BOX;
    desc.group = group;
    desc.owner = static_cast<PxActor*>(this);
    BroadPhaseEntity = PxdBroadPhaseEntityCreate(scene->LowLevelScene, desc);
    if (!BroadPhaseEntity)
        NxReportError(NXE_INTERNAL_ERROR, MeshFile, 0x2d, nullptr, "Unable to create broadphase entity.");
    ShapeOwner = shape->GetActor();
    UpdateEntity();
}

// 829da4e0
NxBounds3 MeshPage::GetWorldBounds() const
{
    const NxBounds3 local = OwnerShape->Mesh->GetPageBBox(Page);
    const NxMat34& pose = OwnerShape->GetWorldPose();
    const NxVec3 center = pose.Multiply((local.max + local.min) * 0.5f);
    const NxVec3 extents = RotatedExtents(pose.M, (local.max - local.min) * 0.5f);
    return {center - extents, center + extents};
}

void MeshPage::UpdateEntity()
{
    const NxBounds3 bounds = GetWorldBounds();
    if (!BroadPhaseEntity)
        return;
    PxdBroadPhaseEntitySetVec3(BroadPhaseEntity, PXD_ENTITY_CENTER, (bounds.max + bounds.min) * 0.5f);
    PxdBroadPhaseEntitySetVec3(BroadPhaseEntity, PXD_ENTITY_EXTENTS, (bounds.max - bounds.min) * 0.5f);
}

// 829dab38
void MeshPage::Destroy()
{
    if (BroadPhaseEntity)
        PxdBroadPhaseEntityRelease(BroadPhaseEntity);
    BroadPhaseEntity = 0;
    for (u32 i = Interactions.Size(); i-- > 0;)
        delete Interactions[i];
    PxActor::Destroy();
}

// 829dc160
MeshPageInteraction::MeshPageInteraction(MeshPage* page, PxActor* other) : Interaction(page, other, INTERACTION_MESH_PAGE), Pair(nullptr)
{
    OtherShape = other->Type == PX_ACTOR_BODY ? static_cast<ShapeSim*>(static_cast<Body*>(other)->RootShape) : static_cast<ShapeActor*>(other)->OwnShape;
    PxActor* actor = OtherShape->GetActor();
    for (Interaction* interaction : actor->Interactions)
    {
        const bool matches = (interaction->Actors[0] == actor && interaction->Actors[1] == page->ShapeOwner)
            || (interaction->Actors[0] == page->ShapeOwner && interaction->Actors[1] == actor);
        if (matches && (interaction->Type == INTERACTION_CONTACT || interaction->Type == INTERACTION_TRIGGER))
        {
            Pair = static_cast<ContactPair*>(interaction);
            break;
        }
    }
    Register();
    Flags |= PAGE_ASLEEP;
    if (Pair->IsActive())
        Acquire();
}

// 829dc938
MeshPageInteraction::~MeshPageInteraction()
{
    if (Flags & PAGE_IN_CONTACT)
        ReleasePage(true);
    Unregister();
}

bool MeshPageInteraction::IsActive() const { return Pair->IsActive(); }

template<class Function>
void MeshPageInteraction::ForEachPageOfPair(Function function) const
{
    for (Interaction* interaction : OtherShape->GetActor()->Interactions)
    {
        if (interaction->Type != INTERACTION_MESH_PAGE)
            continue;
        auto& other = *static_cast<MeshPageInteraction*>(interaction);
        if (other.Pair == Pair)
            function(other);
    }
}

// 829d62a8
bool MeshPageInteraction::AreAllPagesMapped() const
{
    bool all = true;
    ForEachPageOfPair([&](const MeshPageInteraction& other) {
        const MeshPage& page = *other.GetPage();
        all = all && page.OwnerShape->Pages[page.Page].Instance != 0;
    });
    return all;
}

// 829d6350
void MeshPageInteraction::SetPairMapped(bool mapped)
{
    Pair->SetWaitingForPages(GetPage()->OwnerShape, !mapped);
    ForEachPageOfPair([&](MeshPageInteraction& other) {
        if (mapped && (other.Flags & PAGE_COUNTED))
            other.AddPageToContacts();
        else if (!mapped)
            other.Flags &= ~u32(PAGE_IN_CONTACT);
    });
}

// 829d60d0
bool MeshPageInteraction::AddPageToContacts()
{
    const MeshShapeSim* shape = GetPage()->OwnerShape;
    if (!shape->IsPageInstanceMapped(GetPage()->Page))
        return false;
    const PxdHandle instance = shape->Pages[GetPage()->Page].Instance;
    bool added = true;
    for (u32 i = 0; i < Pair->PartCount; ++i)
    {
        const ContactPart& part = Pair->Parts[i];
        if (part.Contact && (part.Shapes[0] == shape || part.Shapes[1] == shape))
            added = added && PxdContactAddPage(part.Contact, instance) == 1;
    }
    if (added)
        Flags |= PAGE_IN_CONTACT;
    else
        Flags &= ~u32(PAGE_IN_CONTACT);
    return added;
}

// 829d61e0
void MeshPageInteraction::RemovePageFromContacts()
{
    const MeshShapeSim* shape = GetPage()->OwnerShape;
    if (!shape->IsPageInstanceMapped(GetPage()->Page))
        return;
    const PxdHandle instance = shape->Pages[GetPage()->Page].Instance;
    for (u32 i = 0; i < Pair->PartCount; ++i)
    {
        const ContactPart& part = Pair->Parts[i];
        if (part.Contact && (part.Shapes[0] == shape || part.Shapes[1] == shape))
            PxdContactRemovePage(part.Contact, instance);
    }
    Flags &= ~u32(PAGE_IN_CONTACT);
}

// 829dabb8
void MeshPageInteraction::Acquire()
{
    Flags &= ~u32(PAGE_ASLEEP);
    MeshShapeSim& shape = *GetPage()->OwnerShape;
    const u32 page = GetPage()->Page;
    const bool follows = PairHasPages(shape);
    if (!(Flags & PAGE_COUNTED))
    {
        Flags |= PAGE_COUNTED;
        ++shape.Pages[page].UseCount;
        if (shape.PagingMode == MESH_PAGING_AUTO)
            shape.MapPageIfUsed(page);
        if (!follows)
            Flags = AddPageToContacts() ? Flags | PAGE_COUNTED : Flags & ~u32(PAGE_COUNTED);
    }
    if (!follows || (Flags & PAGE_IN_CONTACT))
        return;
    const bool mapped = AreAllPagesMapped();
    const bool waits = Pair->IsWaitingForPages(&shape);
    if (mapped == waits)
        SetPairMapped(mapped);
    else if (!waits)
        AddPageToContacts();
}

// 829dc2e0
bool MeshPageInteraction::Sleep()
{
    Flags |= PAGE_ASLEEP;
    if (!(Flags & PAGE_COUNTED))
        return false;
    MeshShapeSim& shape = *GetPage()->OwnerShape;
    if (!PairHasPages(shape) || (Flags & PAGE_IN_CONTACT))
    {
        shape.OwnerScene->SleepingPages.PushBack(this);
        return true;
    }
    Flags &= ~u32(PAGE_COUNTED);
    --shape.Pages[GetPage()->Page].UseCount;
    shape.QueueIfUnused(GetPage()->Page);
    return true;
}

// 829dc6f8
void MeshPageInteraction::ReleasePage(bool always)
{
    if (!(Flags & PAGE_COUNTED) || (!(Flags & PAGE_ASLEEP) && !always))
        return;
    Flags &= ~u32(PAGE_COUNTED);
    MeshShapeSim& shape = *GetPage()->OwnerShape;
    if (PairHasPages(shape) && AreAllPagesMapped() && Pair->IsWaitingForPages(&shape))
        SetPairMapped(true);
    if (Flags & PAGE_IN_CONTACT)
        RemovePageFromContacts();
    --shape.Pages[GetPage()->Page].UseCount;
    shape.QueueIfUnused(GetPage()->Page);
}

void MeshShapeSim::QueueIfUnused(u32 page)
{
    if (PagingMode != MESH_PAGING_AUTO || Pages[page].UseCount != 0 || PagesQueued)
        return;
    Pages[page].Unused = true;
    OwnerScene->ShapesWithUnusedPages.PushBack(this);
    PagesQueued = true;
}

void MeshShapeSim::CreatePageInstance(u32 page)
{
    PxdShapeDesc desc;
    desc.type = PXD_SHAPE_INSTANCE;
    desc.atom = OwnerBody ? OwnerBody->LowLevelBody : 0;
    desc.shape = PhysicalShape;
    desc.pose = GetInstancePose();
    desc.pageTriangleCount = Mesh->GetPageData(page, desc.pageTriangles);
    MeshPageSlot& slot = Pages[page];
    slot.Instance = PxdShapeCreate(OwnerScene->LowLevel, desc);
    if (!slot.Instance || !slot.Actor)
        return;
    for (Interaction* interaction : slot.Actor->Interactions)
        if (interaction->IsActive())
            static_cast<MeshPageInteraction*>(interaction)->Acquire();
}

void MeshShapeSim::MapPageIfUsed(u32 page)
{
    MeshPageSlot& slot = Pages[page];
    if (static_cast<s32>(slot.UseCount) <= 0 || slot.Instance)
        return;
    slot.Unused = false;
    CreatePageInstance(page);
}

void MeshShapeSim::UnmapPage(u32 page)
{
    MeshPageSlot& slot = Pages[page];
    if (!slot.Instance)
        return;
    if (slot.Actor)
        for (Interaction* interaction : slot.Actor->Interactions)
            static_cast<MeshPageInteraction*>(interaction)->ReleasePage(true);
    PxdShapeRelease(slot.Instance);
    slot.Instance = 0;
}

void MeshShapeSim::UpdatePairs(u32 page)
{
    const bool mapped = Pages[page].Instance != 0;
    for (Interaction* interaction : Pages[page].Actor->Interactions)
    {
        auto& user = *static_cast<MeshPageInteraction*>(interaction);
        if (user.AreAllPagesMapped() == mapped && user.Pair->IsWaitingForPages(this) == mapped)
            user.SetPairMapped(mapped);
    }
}

bool MeshShapeSim::IsPageInstanceMapped(u32 page) const { return page < Pages.Size() && Pages[page].Instance != 0; }

// 829dcf70
bool MeshShapeSim::MapPageInstance(u32 page)
{
    if (page >= Pages.Size())
        return false;
    MeshPageSlot& slot = Pages[page];
    if (PagingMode != MESH_PAGING_AUTO)
    {
        slot.Unused = false;
        if (!slot.Instance)
            CreatePageInstance(page);
    }
    else if (!(slot.UseCount & MeshPageSlot::MAPPED_BY_GAME))
    {
        slot.UseCount |= MeshPageSlot::MAPPED_BY_GAME;
        MapPageIfUsed(page);
        if (!slot.Instance)
            slot.UseCount &= ~MeshPageSlot::MAPPED_BY_GAME;
    }
    if (PairHasPages(*this))
        UpdatePairs(page);
    return slot.Instance != 0;
}

// 829de630
void MeshShapeSim::UnmapPageInstance(u32 page)
{
    if (page >= Pages.Size())
        return;
    if (PagingMode != MESH_PAGING_AUTO)
        UnmapPage(page);
    else if (Pages[page].UseCount & MeshPageSlot::MAPPED_BY_GAME)
    {
        Pages[page].UseCount &= ~MeshPageSlot::MAPPED_BY_GAME;
        QueueIfUnused(page);
    }
    if (PairHasPages(*this))
        UpdatePairs(page);
}

void MeshShapeSim::ReleaseAllPages()
{
    for (u32 i = 0; i < Pages.Size(); ++i)
        UnmapPage(i);
}

// 829de3c8
void MeshShapeSim::ReleaseShape()
{
    ReleaseAllPages();
    ShapeSim::ReleaseShape();
}

// 829de860
void MeshShapeSim::ReleaseUnusedPages()
{
    for (u32 i = 0; i < Pages.Size(); ++i)
        if (Pages[i].Unused)
            UnmapPage(i);
    PagesQueued = false;
}

// 829da328
void MeshShapeSim::OnLowLevelContactMade(ContactPair& pair)
{
    if (Pages.Size() == 0 || pair.IsWaitingForPages(this))
        return;
    const ShapeSim* root = Compound ? Compound : this;
    const ShapeSim* other = pair.Shapes[0] == root ? pair.Shapes[1] : pair.Shapes[0];
    for (Interaction* interaction : other->GetActor()->Interactions)
    {
        if (interaction->Type != INTERACTION_MESH_PAGE)
            continue;
        auto& user = *static_cast<MeshPageInteraction*>(interaction);
        if (user.GetPage()->OwnerShape == this && (user.Flags & PAGE_IN_CONTACT))
            user.AddPageToContacts();
    }
}
