// values that go from the members of a sequence op to the variables linked to it.
#include "UnNavigation.h"

// 82347cb8: whether variables of the class fit the link. a union stands for all of its classes
static UBOOL SupportsVariableType(const FSeqVarLink& link, const UClass* variableClass, UBOOL bRequireExactClass)
{
    const UClass* const expected = link.ExpectedType;
    if (!expected || !expected->IsChildOf(USequenceVariable::StaticClass()))
        return 0;
    if (variableClass == expected || (!bRequireExactClass && variableClass->IsChildOf(expected)))
        return 1;
    if (variableClass != USeqVar_Union::StaticClass())
        return 0;
    const TArray<UClass*>& supported = static_cast<USeqVar_Union*>(USeqVar_Union::StaticClass()->GetDefaultObject())->SupportedVariableClasses;
    for (INT i = 0; i < supported.Num(); i++)
        if (expected == supported(i) || (!bRequireExactClass && supported(i) && expected->IsChildOf(supported(i))))
            return 1;
    return 0;
}

// 823491c8: the objects of every linked variable, of all links or of those with the description
void USequenceOp::GetObjectVars(TArray<UObject**>& objects, const TCHAR* description)
{
    for (INT i = 0; i < VariableLinks.Num(); i++) {
        const FSeqVarLink& link = VariableLinks(i);
        if (description && *description && appStricmp(*link.LinkDesc, description) != 0)
            continue;
        if (SupportsVariableType(link, USeqVar_ObjectList::StaticClass(), 1)) {
            for (INT j = 0; j < link.LinkedVariables.Num(); j++)
                if (USeqVar_ObjectList* const list = Cast<USeqVar_ObjectList>(link.LinkedVariables(j)))
                    for (INT k = 0; k < list->ObjList.Num(); k++)
                        if (UObject** const object = list->GetObjectRef(k))
                            objects.AddItem(object);
        } else if (SupportsVariableType(link, USeqVar_Object::StaticClass(), 0)) {
            for (INT j = 0; j < link.LinkedVariables.Num(); j++) {
                USequenceVariable* const variable = link.LinkedVariables(j);
                if (!variable)
                    continue;
                INT k = 0;
                while (UObject** const object = variable->GetObjectRef(k++))
                    objects.AddItem(object);
            }
        }
    }
}

// 8234e310
void USequenceEvent::InitializeLinkedVariableValues()
{
    TArray<UObject**> objects;
    GetObjectVars(objects, TEXT("Instigator"));
    for (INT i = 0; i < objects.Num(); i++)
        *objects(i) = Instigator;
}

// 8234a658
void USequenceOp::PopulateLinkedVariableValues()
{
    for (INT i = 0; i < VariableLinks.Num(); i++) {
        FSeqVarLink& link = VariableLinks(i);
        if (!link.LinkedVariables.Num())
            continue;
        if (link.PropertyName != NAME_None) {
            if (!link.CachedProperty)
                link.CachedProperty = Class->FindField<UProperty, CLASS_IsAUProperty>(link.PropertyName);
            if (link.CachedProperty) {
                // only the first variable gets the value
                for (INT j = 0; j < link.LinkedVariables.Num(); j++) {
                    if (USequenceVariable* const variable = link.LinkedVariables(j)) {
                        variable->PopulateValue(this, link.CachedProperty, link);
                        break;
                    }
                }
            }
        }
        for (INT j = 0; j < link.LinkedVariables.Num(); j++)
            if (USequenceVariable* const variable = link.LinkedVariables(j))
                variable->PostPopulateValue(this, link);
    }
}

// 8234d588: the ops run from the end of the list
UBOOL USequence::QueueSequenceOp(USequenceOp* op, UBOOL bPushTop)
{
    if (!op)
        return 0;
    if (ActiveSequenceOps.FindItem(op) == -1)
        ActiveSequenceOps.InsertItem(op, bPushTop ? ActiveSequenceOps.Num() : 0);
    return 1;
}

// 823505e8: an object goes to all variables, an array gives one element to each
void USeqVar_Object::PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property)
        return;
    TArray<UObject**> objects;
    op->GetObjectVars(objects, *link.LinkDesc);
    BYTE* const value = reinterpret_cast<BYTE*>(op) + property->Offset;
    if (Cast<UObjectProperty>(property)) {
        for (INT i = 0; i < objects.Num(); i++)
            *objects(i) = *reinterpret_cast<UObject**>(value);
    } else if (UArrayProperty* const array = Cast<UArrayProperty>(property)) {
        if (!Cast<UObjectProperty>(array->Inner))
            return;
        const TArray<UObject*>& elements = *reinterpret_cast<const TArray<UObject*>*>(value);
        for (INT i = 0; i < objects.Num() && i < elements.Num(); i++)
            *objects(i) = elements(i);
    }
}

// 82350d80
UObject** USeqVar_ObjectList::GetObjectRef(INT index) { return index >= 0 && index < ObjList.Num() ? &ObjList(index) : nullptr; }

// 82346a18
UBOOL USeqEvent_AISeeEnemy::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    if (!originator || !instigator)
        return 0;
    if (MaxSightDistance > 0.f && MaxSightDistance < Size(originator->Location - instigator->Location))
        return 0;
    return USequenceEvent::CheckActivate(originator, instigator, bTest, outputs);
}

// 82357258: only an inventory item starts it
UBOOL USeqEvent_GetInventory::CheckActivate(AActor* originator, AActor* instigator, UBOOL bTest, const TArray<INT>* outputs)
{
    const UBOOL bActivate = USequenceEvent::CheckActivate(originator, instigator, bTest, outputs);
    if (!bActivate || !bEnabled || bTest)
        return bActivate;
    if (!Cast<AInventory>(instigator))
        return 0;
    TArray<UObject**> objects;
    GetObjectVars(objects, TEXT("Inventory"));
    for (INT i = 0; i < objects.Num(); i++)
        *objects(i) = instigator;
    return bActivate;
}
