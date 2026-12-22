#include "PxsContext.h"

// 82a748f8
PxsContactManager::PxsContactManager(PxsContext* context, u32 index) : Context(context), Index(index)
{
    Link.Owner = this;
}

// 82a75828
void PxsContactManager::Initialize(const PxsContactManagerDesc& desc)
{
    PairCache.Reset();
    AtomA = Context->FindAtom(desc.AtomA);
    AtomB = Context->FindAtom(desc.AtomB);
    DynamicFriction = desc.DynamicFriction;
    StaticFriction = desc.StaticFriction;
    Restitution = desc.Restitution;
    RestOffset = desc.RestOffset;
    MatchDistance = desc.MatchDistance;
    UserData = desc.UserData;
    Flags = 0;
    if (desc.ReportTouch)
        Flags |= PXS_CM_REPORT_TOUCH;
    if (desc.ReportForce)
        Flags |= PXS_CM_REPORT_FORCE;
    if (desc.ModifyContacts)
        Flags |= PXS_CM_MODIFY_CONTACTS;
    if (desc.NoResponse)
        Flags |= PXS_CM_NO_RESPONSE;

    s32 low = AtomA->GetShape()->GetType();
    s32 high = AtomB->GetShape()->GetType();
    if (high < low)
    {
        const s32 type = low;
        low = high;
        high = type;
        Flags |= PXS_CM_SWAPPED;
    }
    Method = PxcGetContactMethod(low, high);

    // the body with the lower index keeps the list, the only one when the other atom is static.
    PxsBody* body = AtomA->GetBody();
    PxsBody* other = AtomB->GetBody();
    if (!body || (other && !(body->GetIndex() < other->GetIndex())))
        body = other;
    Link.InsertBefore(body->GetContactManagers());
    Context->ContactManagerDeactivated(this);

    if (!(Flags & PXS_CM_MODIFY_CONTACTS))
        Flags |= PXS_CM_PATCH_FRICTION;
    Unit = Context->CreateWorkUnit(this);
    Unit->Initialize();
    TestStamp = 0;
}

// 82a74998
void PxsContactManager::Release()
{
    Link.Unlink();
    Context->DestroyWorkUnit(Unit, (Flags & PXS_CM_PATCH_FRICTION) != 0);
    Unit = nullptr;
    Context->ReleaseContactManager(this);
}

// 82a74750
PxdHandle PxsContactManager::GetHandle() const
{
    return PxdMakeHandle(Context->GetIndex(), PXD_HANDLE_CONTACT_MANAGER, Index);
}

// 82a74808
void PxsContactManager::GetAtoms(PxsAtom*& a, PxsAtom*& b) const
{
    a = AtomA;
    b = AtomB;
}

// 82a74840
void PxsContactManager::Activate()
{
    Flags |= PXS_CM_ACTIVE;
    Context->ContactManagerActivated(this);
}

// 82a74858
void PxsContactManager::Deactivate()
{
    Flags &= ~static_cast<u32>(PXS_CM_ACTIVE);
    Unit->Reset();
    Context->ContactManagerDeactivated(this);
}

// 82a653b8
PxsContactManager* PxsContext::CreateContactManager(const PxsContactManagerDesc& desc)
{
    PxsContactManager* manager = ContactManagers.Get();
    if (manager)
        manager->Initialize(desc);
    return manager;
}

// 82a64950
PxsContactManager* PxsContext::FindContactManager(PxdHandle handle)
{
    return ContactManagers.Find(handle & 0xfffff);
}

// 82a64ae8
void PxsContext::ReleaseContactManager(PxsContactManager* manager)
{
    ActiveManagers.Reset(manager->GetIndex());
    TouchChanges.Reset(manager->GetIndex());
    ContactManagers.Put(manager);
}

// 82a63fd8
void PxsContext::ContactManagerActivated(PxsContactManager* manager)
{
    ActiveManagers.Set(manager->GetIndex());
}

// 82a64038
void PxsContext::ContactManagerDeactivated(PxsContactManager* manager)
{
    ActiveManagers.Reset(manager->GetIndex());
}

PxsWorkUnit* PxsContext::CreateWorkUnit(PxsContactManager* manager)
{
    if (manager->GetFlags() & PXS_CM_PATCH_FRICTION)
        return PatchUnits.Construct(manager);
    return PointUnits.Construct(manager);
}

void PxsContext::DestroyWorkUnit(PxsWorkUnit* unit, bool patchUnit)
{
    if (patchUnit)
        PatchUnits.Destroy(static_cast<PxsPatchUnit*>(unit));
    else
        PointUnits.Destroy(static_cast<PxsPointUnit*>(unit));
}

// 82a6e3e8
PxdHandle PxsDynamicsContext::AddContact(PxsContactManager* manager, u32 index)
{
    Contacts.PushBack({manager, index});
    return PxdMakeHandle(Context->GetIndex(), PXD_HANDLE_CONTACT, Contacts.GetSize() - 1);
}
