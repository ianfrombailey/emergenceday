// values that go from the members of a sequence op to the variables linked to it.
#include "UnNavigation.h"
#include "Crt.h"

// 82347cb8: whether variables of the class fit the link. a union stands for all of its classes
UBOOL SupportsVariableType(const FSeqVarLink& link, const UClass* variableClass, UBOOL bRequireExactClass)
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

// the values of the variables of one class, of all links or of those with the description
template <class T>
static void GetLinkedValues(USequenceOp* op, TArray<T*>& values, const TCHAR* description, const UClass* variableClass, T* (USequenceVariable::*getRef)())
{
    for (INT i = 0; i < op->VariableLinks.Num(); i++) {
        const FSeqVarLink& link = op->VariableLinks(i);
        if (!SupportsVariableType(link, variableClass, 1) || (description && appStricmp(*link.LinkDesc, description) != 0))
            continue;
        for (INT j = 0; j < link.LinkedVariables.Num(); j++)
            if (USequenceVariable* const variable = link.LinkedVariables(j))
                if (T* const value = (variable->*getRef)())
                    values.AddItem(value);
    }
}

// 82348c08
void USequenceOp::GetBoolVars(TArray<INT*>& values, const TCHAR* description)
{
    GetLinkedValues(this, values, description, USeqVar_Bool::StaticClass(), &USequenceVariable::GetBoolRef);
}

// 82348d78
void USequenceOp::GetIntVars(TArray<INT*>& values, const TCHAR* description)
{
    GetLinkedValues(this, values, description, USeqVar_Int::StaticClass(), &USequenceVariable::GetIntRef);
}

// 82348ee8
void USequenceOp::GetFloatVars(TArray<FLOAT*>& values, const TCHAR* description)
{
    GetLinkedValues(this, values, description, USeqVar_Float::StaticClass(), &USequenceVariable::GetFloatRef);
}

// 823494e8
void USequenceOp::GetStringVars(TArray<FString*>& values, const TCHAR* description)
{
    GetLinkedValues(this, values, description, USeqVar_String::StaticClass(), &USequenceVariable::GetStringRef);
}

static const TCHAR* DescriptionOrNull(const FString& description) { return appStricmp(*description, TEXT("")) ? *description : nullptr; }

// 82349658
void USequenceOp::execGetObjectVars(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<UObject*>, objVars, TArray<UObject*>());
    P_GET_OPTX(FString, inDesc, FString());
    P_FINISH;
    TArray<UObject**> objects;
    GetObjectVars(objects, DescriptionOrNull(inDesc));
    for (INT i = 0; i < objects.Num(); i++)
        objVars->AddItem(*objects(i));
}

// 823499c0
void USequenceOp::execGetBoolVars(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<BYTE>, boolVars, TArray<BYTE>());
    P_GET_OPTX(FString, inDesc, FString());
    P_FINISH;
    TArray<INT*> values;
    GetBoolVars(values, DescriptionOrNull(inDesc));
    for (INT i = 0; i < values.Num(); i++)
        boolVars->AddItem(*values(i) != 0);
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

// a property of the class, or an array of them
template <class T>
static UBOOL IsPropertyOrArrayOf(UProperty* property)
{
    if (property->IsA(T::StaticClass()))
        return 1;
    const UArrayProperty* const array = Cast<UArrayProperty>(property);
    return array && array->Inner->IsA(T::StaticClass());
}

// a member gets the sum of the variables, an array one element from each
template <class PropertyType, class T>
static void PublishNumbers(USequenceOp* op, UProperty* property, const TArray<T*>& values)
{
    BYTE* const member = reinterpret_cast<BYTE*>(op) + property->Offset;
    if (property->IsA(PropertyType::StaticClass())) {
        T sum = 0;
        for (INT i = 0; i < values.Num(); i++)
            sum += *values(i);
        *reinterpret_cast<T*>(member) = sum;
    } else if (IsPropertyOrArrayOf<PropertyType>(property)) {
        TArray<T>& array = *reinterpret_cast<TArray<T>*>(member);
        array.Empty(values.Num());
        for (INT i = 0; i < values.Num(); i++)
            array.AddItem(*values(i));
    }
}

// a member goes to all variables, the elements of an array to one each
template <class PropertyType, class T>
static void PopulateNumbers(USequenceOp* op, UProperty* property, const TArray<T*>& values)
{
    const BYTE* const member = reinterpret_cast<const BYTE*>(op) + property->Offset;
    if (property->IsA(PropertyType::StaticClass())) {
        const T value = *reinterpret_cast<const T*>(member);
        for (INT i = 0; i < values.Num(); i++)
            *values(i) = value;
    } else if (IsPropertyOrArrayOf<PropertyType>(property)) {
        const TArray<T>& array = *reinterpret_cast<const TArray<T>*>(member);
        for (INT i = 0; i < values.Num() && i < array.Num(); i++)
            *values(i) = array(i);
    }
}

// 823441f0
FString USeqVar_Bool::GetValueStr() { return FString(bValue == 1 ? TEXT("True") : TEXT("False")); }

// 82344248
UBOOL USeqVar_Bool::SupportsProperty(UProperty* property) { return property->IsA(UBoolProperty::StaticClass()); }

// 8234fa48: true when all variables are, or when there is none
void USeqVar_Bool::PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property)
        return;
    TArray<INT*> values;
    op->GetBoolVars(values, *link.LinkDesc);
    UBOOL value = 1;
    for (INT i = 0; i < values.Num() && value; i++)
        value = *values(i) != 0;
    if (const UBoolProperty* const flag = Cast<UBoolProperty>(property)) {
        DWORD& flags = *reinterpret_cast<DWORD*>(reinterpret_cast<BYTE*>(op) + property->Offset);
        flags = value ? flags | flag->BitMask : flags & ~flag->BitMask;
    }
}

// 8234fb70: true is the bit of the flag, not 1
void USeqVar_Bool::PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property)
        return;
    TArray<INT*> values;
    op->GetBoolVars(values, *link.LinkDesc);
    if (const UBoolProperty* const flag = Cast<UBoolProperty>(property)) {
        const DWORD flags = *reinterpret_cast<const DWORD*>(reinterpret_cast<const BYTE*>(op) + property->Offset);
        for (INT i = 0; i < values.Num(); i++)
            *values(i) = static_cast<INT>(flags & flag->BitMask);
    }
}

// 82344440
FString USeqVar_Float::GetValueStr() { return Printf(TEXT("%2.3f"), FloatValue); }

// 82344488
UBOOL USeqVar_Float::SupportsProperty(UProperty* property) { return IsPropertyOrArrayOf<UFloatProperty>(property); }

// 8234fc40
void USeqVar_Float::PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property)
        return;
    TArray<FLOAT*> values;
    op->GetFloatVars(values, *link.LinkDesc);
    PublishNumbers<UFloatProperty>(op, property, values);
}

// 8234fe48
void USeqVar_Float::PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property)
        return;
    TArray<FLOAT*> values;
    op->GetFloatVars(values, *link.LinkDesc);
    PopulateNumbers<UFloatProperty>(op, property, values);
}

// 82344668: a new value each time it is asked for
FLOAT* USeqVar_RandomFloat::GetFloatRef()
{
    FloatValue = (Max - Min) * static_cast<FLOAT>(appRand()) * (1.f / 32767.f) + Min;
    return &FloatValue;
}

// 823446d0
FString USeqVar_RandomFloat::GetValueStr() { return Printf(TEXT("%2.1f..%2.1f"), Min, Max); }

// 82344798
FString USeqVar_Int::GetValueStr() { return Printf(TEXT("%d"), IntValue); }

// 823447d8
UBOOL USeqVar_Int::SupportsProperty(UProperty* property) { return IsPropertyOrArrayOf<UIntProperty>(property); }

// 8234ffe8
void USeqVar_Int::PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property)
        return;
    TArray<INT*> values;
    op->GetIntVars(values, *link.LinkDesc);
    PublishNumbers<UIntProperty>(op, property, values);
}

// 823501d8
void USeqVar_Int::PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property)
        return;
    TArray<INT*> values;
    op->GetIntVars(values, *link.LinkDesc);
    PopulateNumbers<UIntProperty>(op, property, values);
}

// 823449b8
INT* USeqVar_RandomInt::GetIntRef()
{
    IntValue = appRand() % (Max - Min + 1) + Min;
    return &IntValue;
}

// 82344a28
FString USeqVar_RandomInt::GetValueStr() { return Printf(TEXT("%d..%d"), Min, Max); }

// 82350378: a member gets the first object that fits it, an array has null where one does not fit
void USeqVar_Object::PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property)
        return;
    TArray<UObject**> objects;
    op->GetObjectVars(objects, *link.LinkDesc);
    BYTE* const member = reinterpret_cast<BYTE*>(op) + property->Offset;
    if (const UObjectProperty* const single = Cast<UObjectProperty>(property)) {
        for (INT i = 0; i < objects.Num(); i++)
            if (*objects(i) && (*objects(i))->IsA(single->PropertyClass)) {
                *reinterpret_cast<UObject**>(member) = *objects(i);
                return;
            }
    } else if (const UArrayProperty* const array = Cast<UArrayProperty>(property)) {
        const UObjectProperty* const inner = Cast<UObjectProperty>(array->Inner);
        if (!inner)
            return;
        TArray<UObject*>& elements = *reinterpret_cast<TArray<UObject*>*>(member);
        elements.Empty(objects.Num());
        for (INT i = 0; i < objects.Num(); i++)
            elements.AddItem(*objects(i) && (*objects(i))->IsA(inner->PropertyClass) ? *objects(i) : nullptr);
    }
}

// 82350d48
void USeqVar_ObjectList::OnCreated()
{
    Super::OnCreated();
    ObjList.Empty();
}

// 82350db8
FString USeqVar_ObjectList::GetValueStr()
{
    FString text = Printf(TEXT("ObjectList Entries(%d):  "), ObjList.Num());
    for (INT i = 0; i < ObjList.Num(); i++)
        if (ObjList(i))
            text = Printf(TEXT("%s|%s"), *text, *ObjList(i)->GetName());
    return text;
}

// 823509b8: the players in the order they came
UObject** USeqVar_Player::GetObjectRef(INT index)
{
    Players.Empty(Players.ArrayMax);
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
        if (controller->IsPlayerController())
            Players.InsertItem(controller, 0);
    if (bAllPlayers)
        return index >= 0 && index < Players.Num() ? &Players(index) : nullptr;
    if (index)
        return nullptr;
    if (PlayerIdx >= 0 && PlayerIdx < Players.Num())
        ObjValue = Players(PlayerIdx);
    return &ObjValue;
}

// 82344da8
FString USeqVar_Player::GetValueStr() { return bAllPlayers ? FString(TEXT("Player")) : Printf(TEXT("Player %d"), PlayerIdx); }

// 82350ac8: the actors in the volume. they are looked for once a frame.
UObject** USeqVar_ObjectVolume::GetObjectRef(INT index)
{
    if (!GWorld->PersistentLevel->Actors.Num() || !GWorld->GetWorldInfo()->bBegunPlay)
        return index ? nullptr : &ObjValue;
    if (LastUpdateTime != GWorld->GetTimeSeconds()) {
        LastUpdateTime = GWorld->GetTimeSeconds();
        ContainedObjects.Empty();
        AVolume* const volume = ObjValue && ObjValue->IsA(AVolume::StaticClass()) ? static_cast<AVolume*>(ObjValue) : nullptr;
        if (volume && bCollidingOnly) {
            for (INT i = 0; i < volume->Touching.Num(); i++) {
                AActor* const actor = volume->Touching(i);
                if (actor && !actor->bDeleteMe && ExcludeClassList.FindItem(actor->Class) == -1)
                    ContainedObjects.AddUniqueItem(actor);
            }
        } else if (volume) {
            for (FActorIterator it; it; ++it) {
                AActor* const actor = *it;
                if (actor && !actor->IsPendingKill() && volume->Encompasses(actor->Location) && ExcludeClassList.FindItem(actor->Class) == -1)
                    ContainedObjects.AddItem(actor);
            }
        }
    }
    return index >= 0 && index < ContainedObjects.Num() ? &ContainedObjects(index) : nullptr;
}

// 82344f38
UBOOL USeqVar_String::SupportsProperty(UProperty* property) { return property->IsA(UStrProperty::StaticClass()); }

// 82350788: the strings one after the other
void USeqVar_String::PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property)
        return;
    TArray<FString*> values;
    op->GetStringVars(values, *link.LinkDesc);
    FString text;
    for (INT i = 0; i < values.Num(); i++)
        text += **values(i);
    if (property->IsA(UStrProperty::StaticClass()))
        *reinterpret_cast<FString*>(reinterpret_cast<BYTE*>(op) + property->Offset) = text;
}

// 823508b8
void USeqVar_String::PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property)
        return;
    TArray<FString*> values;
    op->GetStringVars(values, *link.LinkDesc);
    if (!property->IsA(UStrProperty::StaticClass()))
        return;
    const FString text = *reinterpret_cast<const FString*>(reinterpret_cast<const BYTE*>(op) + property->Offset);
    for (INT i = 0; i < values.Num(); i++)
        *values(i) = text;
}

// 8234f340
FString USeqVar_Union::GetValueStr()
{
    if (ObjectValue)
        return ObjectValue->GetPathName();
    if (StringValue.Len() > 0)
        return StringValue;
    if (IntValue)
        return appItoa(IntValue);
    if (FloatValue != 0.f)
        return Printf(TEXT("%2.3f"), FloatValue);
    return FString(BoolValue ? TEXT("True") : TEXT(""));
}

// the class of the union's list that the link wants, null when it wants another
static UClass* FindSupportedClass(const USeqVar_Union* variable, const FSeqVarLink& link)
{
    for (INT i = 0; i < variable->SupportedVariableClasses.Num(); i++)
        if (link.ExpectedType && link.ExpectedType->IsChildOf(variable->SupportedVariableClasses(i)))
            return variable->SupportedVariableClasses(i);
    return nullptr;
}

// 8234f420
void USeqVar_Union::PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (op && property && FindSupportedClass(this, link))
        static_cast<USequenceVariable*>(link.ExpectedType->GetDefaultObject())->PublishValue(op, property, link);
}

// 8234f4d0
void USeqVar_Union::PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (op && property && FindSupportedClass(this, link))
        static_cast<USequenceVariable*>(link.ExpectedType->GetDefaultObject())->PopulateValue(op, property, link);
}

// 8234f580: the value that was set goes into the other kinds of values
void USeqVar_Union::PostPopulateValue(USequenceOp* op, FSeqVarLink& link)
{
    if (!op || !link.ExpectedType)
        return;
    const UClass* const type = FindSupportedClass(this, link);
    if (type == USeqVar_Bool::StaticClass()) {
        IntValue = BoolValue;
        FloatValue = static_cast<FLOAT>(BoolValue);
        StringValue = BoolValue ? TEXT("True") : TEXT("False");
        ObjectValue = nullptr;
    } else if (type == USeqVar_Int::StaticClass()) {
        BoolValue = IntValue != 0;
        FloatValue = static_cast<FLOAT>(IntValue);
        StringValue = appItoa(IntValue);
        ObjectValue = nullptr;
    } else if (type == USeqVar_Object::StaticClass()) {
        IntValue = 0;
        FloatValue = 0.f;
        BoolValue = ObjectValue != nullptr;
        StringValue = ObjectValue ? ObjectValue->GetPathName() : FString(TEXT("None"));
    } else if (type == USeqVar_String::StaticClass()) {
        const auto isText = [this](const TCHAR* text) { return !appStricmp(*StringValue, text); };
        BoolValue = StringValue.Len() > 0;
        if (BoolValue) {
            const UBOOL isFalse = isText(TEXT("0")) || isText(TEXT("False")) || isText(TEXT("No"));
            if (isFalse || isText(TEXT("1")) || isText(TEXT("True")) || isText(TEXT("Yes"))) {
                BoolValue = !isFalse;
                IntValue = !isFalse;
                FloatValue = 0.f;
                ObjectValue = nullptr;
                return;
            }
        }
        IntValue = appAtoi(*StringValue);
        FloatValue = static_cast<FLOAT>(CrtWtof(*StringValue));
        ObjectValue = StringValue.Len() > 0 ? UObject::StaticFindObject(UObject::StaticClass(), ANY_PACKAGE, *StringValue) : nullptr;
    } else if (type == USeqVar_Float::StaticClass()) {
        BoolValue = FloatValue != 0.f;
        IntValue = static_cast<INT>(FloatValue);
        StringValue = Printf(TEXT("%f"), FloatValue);
        ObjectValue = nullptr;
    }
}

// 823516d8: takes the type and the colour of the link
void USeqVar_External::OnConnect(USequenceObject* object, INT linkIndex)
{
    if (const USequenceOp* const op = Cast<USequenceOp>(object)) {
        const FSeqVarLink& link = op->VariableLinks(linkIndex);
        if (link.LinkedVariables.FindItem(this) != -1) {
            ExpectedType = link.ExpectedType;
            ObjColor = static_cast<USequenceVariable*>(ExpectedType->GetDefaultObject())->ObjColor;
        }
    }
    static_cast<USequence*>(Outer)->UpdateConnectors();
}

// 8234dca8: the named variables may lie in any level, so every matinee looks at its data again
void USequence::UpdateInterpActionConnectors()
{
    TArray<USequenceObject*> objects;
    FindSeqObjectsByClass(USeqAct_Interp::StaticClass(), objects, 1);
    for (INT i = 0; i < objects.Num(); i++)
        static_cast<USeqAct_Interp*>(objects(i))->UpdateConnectorsFromData();
}

// the sequence at the top of those the object lies in
static USequence* GetRootSequence(USequenceObject* object)
{
    USequence* root = Cast<USequence>(object);
    for (USequence* parent = object->ParentSequence; parent; parent = parent->ParentSequence)
        root = parent;
    return root;
}

// a variable has another name: what looks for one by name may have found or lost it
static void UpdateNamedVariables(USequenceVariable* variable)
{
    const TArray<USequenceObject*>& objects = variable->ParentSequence->SequenceObjects;
    for (INT i = 0; i < objects.Num(); i++)
        if (USeqVar_Named* const named = Cast<USeqVar_Named>(objects(i)))
            named->UpdateStatus();
    GetRootSequence(variable)->UpdateInterpActionConnectors();
}

// 8234f1f8
void USequenceVariable::PostEditChange(UProperty* property)
{
    if (property && property->GetFName() == FName(TEXT("VarName")))
        UpdateNamedVariables(this);
    Super::PostEditChange(property);
}

// 82351970
void USeqVar_Named::PostEditChange(UProperty* property)
{
    if (property && property->GetFName() == FName(TEXT("FindVarName")))
        UpdateNamedVariables(this);
    Super::PostEditChange(property);
}

// 82351a88: good when the nearest sequence that has a variable of the name has one of the right type
void USeqVar_Named::UpdateStatus()
{
    bStatusIsOk = 0;
    if (!ExpectedType || FindVarName == NAME_None)
        return;
    const ULevel* const level = GWorld->PersistentLevel;
    for (USequence* sequence = ParentSequence; sequence;) {
        for (INT i = 0; i < sequence->SequenceObjects.Num(); i++) {
            const USequenceVariable* const variable = Cast<USequenceVariable>(sequence->SequenceObjects(i));
            if (variable && variable->VarName == FindVarName) {
                bStatusIsOk = variable->Class->IsChildOf(ExpectedType);
                return;
            }
        }
        // the last place to look is the sequence of the level
        USequence* const root = level->GameSequences.Num() > 0 ? level->GameSequences(0) : nullptr;
        sequence = sequence->ParentSequence ? sequence->ParentSequence : sequence != root ? root : nullptr;
    }
}

// 82351788
FString USeqVar_External::GetValueStr()
{
    if (!ExpectedType || ExpectedType == USequenceVariable::StaticClass())
        return TEXT("Ext. ???");
    return Printf(TEXT("Ext. %s"), *static_cast<USequenceVariable*>(ExpectedType->GetDefaultObject())->ObjName);
}

// 82338c58
FString USeqVar_UIRange::GetValueStr()
{
    return Printf(TEXT("%.2f (%.2f/%.2f)"), RangeValue.GetCurrentValue(), RangeValue.MinValue, RangeValue.MaxValue);
}

// 82338cd8: a range, or an array of them
UBOOL USeqVar_UIRange::SupportsProperty(UProperty* property)
{
    const UStructProperty* range = Cast<UStructProperty>(property);
    if (!range) {
        const UArrayProperty* const array = Cast<UArrayProperty>(property);
        range = array ? Cast<UStructProperty>(array->Inner) : nullptr;
    }
    if (!range)
        return 0;
    static const UScriptStruct* const rangeStruct = static_cast<UScriptStruct*>(
        UObject::StaticFindObject(UScriptStruct::StaticClass(), UUIRoot::StaticClass(), TEXT("UIRangeData")));
    for (const UField* type = range->Struct; type; type = type->SuperField)
        if (type == rangeStruct)
            return 1;
    return 0;
}

// 82338af0
static void GetRangeVars(USequenceOp* op, TArray<FUIRangeData*>& values, const FString& description)
{
    for (INT i = 0; i < op->VariableLinks.Num(); i++) {
        const FSeqVarLink& link = op->VariableLinks(i);
        if ((description.Len() > 0 && appStricmp(*link.LinkDesc, *description) != 0) || !SupportsVariableType(link, USeqVar_UIRange::StaticClass(), 0))
            continue;
        for (INT j = 0; j < link.LinkedVariables.Num(); j++)
            if (USequenceVariable* const variable = link.LinkedVariables(j))
                if (FUIRangeData* const value = variable->GetRangeRef())
                    values.AddItem(value);
    }
}

static FUIRangeData& RangeAt(BYTE* data, const UProperty* property, INT index)
{
    return *reinterpret_cast<FUIRangeData*>(data + property->ElementSize * index);
}

// 82338dd0
void USeqVar_UIRange::PublishValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property || !SupportsProperty(property))
        return;
    TArray<FUIRangeData*> values;
    GetRangeVars(op, values, link.LinkDesc);
    BYTE* const member = reinterpret_cast<BYTE*>(op) + property->Offset;
    if (property->IsA(UStructProperty::StaticClass())) {
        for (INT i = 0; i < std::min(property->ArrayDim, values.Num()); i++)
            RangeAt(member, property, i) = *values(i);
    } else {
        TArray<FUIRangeData>& array = *reinterpret_cast<TArray<FUIRangeData>*>(member);
        array.Empty(values.Num());
        for (INT i = 0; i < values.Num(); i++)
            array.AddItem(*values(i));
    }
}

// 82338fd8: variables beyond the elements of the member take the first one
void USeqVar_UIRange::PopulateValue(USequenceOp* op, UProperty* property, FSeqVarLink& link)
{
    if (!op || !property || !SupportsProperty(property))
        return;
    TArray<FUIRangeData*> values;
    GetRangeVars(op, values, link.LinkDesc);
    BYTE* const member = reinterpret_cast<BYTE*>(op) + property->Offset;
    if (property->IsA(UStructProperty::StaticClass())) {
        for (INT i = 0; i < values.Num(); i++)
            *values(i) = RangeAt(member, property, i < property->ArrayDim ? i : 0);
    } else {
        const TArray<FUIRangeData>& array = *reinterpret_cast<const TArray<FUIRangeData>*>(member);
        for (INT i = 0; i < std::min(values.Num(), array.Num()); i++)
            *values(i) = array(i);
    }
}

// 821fcc40
FString USeqVar_Object::GetValueStr() { return ObjValue ? ObjValue->GetName() : FString(TEXT("???")); }

// 821fcd10
UBOOL USeqVar_Object::SupportsProperty(UProperty* property)
{
    if (property->IsA(UObjectProperty::StaticClass()))
        return 1;
    const UArrayProperty* const array = Cast<UArrayProperty>(property);
    return array && array->Inner->IsA(UObjectProperty::StaticClass());
}

// 82349058
void USequenceOp::GetVectorVars(TArray<FVector*>& values, const TCHAR* description)
{
    for (INT i = 0; i < VariableLinks.Num(); i++) {
        const FSeqVarLink& link = VariableLinks(i);
        if (!SupportsVariableType(link, USeqVar_Vector::StaticClass(), 1) || appStricmp(*link.LinkDesc, description) != 0)
            continue;
        for (INT j = 0; j < link.LinkedVariables.Num(); j++)
            if (USequenceVariable* const variable = link.LinkedVariables(j))
                if (FVector* const value = variable->GetVectorRef())
                    values.AddItem(value);
    }
}

// 82345118 and 82359498
FString USeqVar_Vector::GetValueStr() { return Printf(TEXT("X=%3.3f Y=%3.3f Z=%3.3f"), VectValue.X, VectValue.Y, VectValue.Z); }
