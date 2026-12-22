// packages and the objects they give a network index.
#include "UnLinker.h"
#include "UnClass.h"

IMPLEMENT_CLASS(UPackage)

TArray<UPackage*> UPackage::NetPackages;

// 82410c80
void UPackage::AddNetObject(UObject* object)
{
    const INT index = object->NetIndex;
    if (index < 0 || index >= NetObjects.Num() || NetObjects(index))
        return;
    NetObjects(index) = object;
    if (++CurrentNumNetObjects == 1) {
        NetPackages.AddItem(this);
        if (GNetObjectNotify)
            GNetObjectNotify->NotifyNetPackageAdded(this);
    }
}

// 82410d50
void UPackage::RemoveNetObject(UObject* object)
{
    const INT index = object->NetIndex;
    if (index < 0 || index >= NetObjects.Num() || NetObjects(index) != object)
        return;
    NetObjects(index) = nullptr;
    CurrentNumNetObjects--;
    if (GNetObjectNotify)
        GNetObjectNotify->NotifyNetObjectRemoved(object);
    if (CurrentNumNetObjects == 0) {
        for (INT i = 0; i < NetPackages.Num(); i++)
            if (NetPackages(i) == this)
                NetPackages.Remove(i--);
        if (GNetObjectNotify)
            GNetObjectNotify->NotifyNetPackageRemoved(this);
    }
}

// 82410e58
void UPackage::ClearAllNetObjectsInside(UObject* outer)
{
    for (INT i = 0; i < NetObjects.Num(); i++) {
        UObject* object = NetObjects(i);
        if (!object)
            continue;
        UBOOL inside = !outer;
        for (UObject* o = object->Outer; o && !inside; o = o->Outer)
            inside = o == outer;
        if (inside)
            object->SetNetIndex(-1);
    }
}

// 824107a0: this build sets the flag whatever it is given
void UPackage::SetDirtyFlag(UBOOL dirty)
{
    if (GetOutermost() == GObjTransientPkg)
        return;
    if (GUndo && !(static_cast<UPackage*>(GetOutermost())->PackageFlags & PKG_PlayInEditor)) {
        ObjectFlags |= RF_Transactional;
        GUndo->SaveObject(this);
    }
    bDirty = 1;
}

UObject* ULinkerLoad::CreateExport(INT index) { NOT_DECOMPILED(0x82498aa0); }
void ULinkerLoad::Detach(UBOOL) { NOT_DECOMPILED(0x824993a0); }
