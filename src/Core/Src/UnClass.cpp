// the objects that describe script, and how native classes are made.
#include "UnClass.h"
#include "UnMisc.h"

#include <initializer_list>

IMPLEMENT_CLASS(UField)
IMPLEMENT_CLASS(UStruct)
IMPLEMENT_CLASS(UState)
IMPLEMENT_CLASS(UClass)

UClass* NewNativeClass(DWORD size, DWORD flags, const TCHAR* name, const TCHAR* package, const TCHAR* config,
    void (*constructor)(void*), void (UObject::*staticConstructor)(), void (UObject::*initializeValues)())
{
    return ::new (appMalloc(sizeof(UClass)))
        UClass(EC_NativeConstructor, size, flags, name, package, config, constructor, staticConstructor, initializeValues);
}

void InitializeNativeClass(UClass* c, UClass* (*super)(), UClass* (*within)())
{
    c->SuperField = super() == c ? nullptr : super();
    c->ClassWithin = within();
    c->Class = UClass::StaticClass();
    // before the object system runs, the classes wait in the list for it
    if (UObject::GObjInitialized)
        c->Register();
}

// the static constructors tell the garbage collector where the object references of a class are
template <class T>
static void Emit(UObject* object, std::initializer_list<T**> members)
{
    for (T** member : members)
        object->Class->EmitObjectReference(OffsetIn(object, member));
}

// 822e8d48
void UField::StaticConstructor() { Emit<UField>(this, { &SuperField, &Next }); }

// 822e9100
void UStruct::StaticConstructor()
{
    Emit<UObject>(this, { &ScriptText, &CppText });
    Emit<UField>(this, { &Children });
    Emit<UProperty>(this, { &RefLink, &PropertyLink, &ConfigLink, &ConstructorLink, &ComponentLink });
    Class->EmitObjectArrayReference(OffsetIn(this, &ScriptObjectReferences));
}

// 822ec368
void UClass::StaticConstructor()
{
    Emit<UClass>(this, { &ClassWithin });
    Class->EmitObjectArrayReference(OffsetIn(this, &NetFields));
    Emit<UObject>(this, { &ClassDefaultObject });
}

// 822e9020
UStruct::UStruct(ENativeConstructor, INT size, const TCHAR* name, const TCHAR* package)
{
    Index = -1;
    ObjectFlags = RF_NativeClass;
    HashNext = nullptr;
    StateFrame = nullptr;
    Linker = nullptr;
    LinkerIndex = -1;
    Outer = nullptr;
    Name = NAME_None;
    Class = nullptr;
    ObjectArchetype = nullptr;
    NativeName = name;
    NativePackageName = package;
    NextAutoRegister = nullptr;

    Next = nullptr;
    ScriptText = nullptr;
    CppText = nullptr;
    Children = nullptr;
    PropertiesSize = size;
    ::new (&Script) TArray<BYTE>;
    TextPos = 0;
    Line = 0;
    MinAlignment = 1;
    RefLink = PropertyLink = ConfigLink = ConstructorLink = ComponentLink = nullptr;
    ::new (&ScriptObjectReferences) TArray<UObject*>;
}

UState::UState()
{
    ::new (&Script) TArray<BYTE>;
    ::new (&ScriptObjectReferences) TArray<UObject*>;
    ::new (&FuncMap) TMap<FName, UFunction*>;
    GFunctionEpoch++;
}

UState::UState(ENativeConstructor, INT size, const TCHAR* name, const TCHAR* package)
    : UStruct(EC_NativeConstructor, size, name, package), ProbeMask(0), IgnoreMask(0), StateFlags(0), LabelTableOffset(0),
      FuncMap()
{
    GFunctionEpoch++;
}

// 822ed768
UClass::UClass(ENativeConstructor, DWORD size, DWORD flags, const TCHAR* name, const TCHAR* package, const TCHAR* config,
    void (*constructor)(void*), void (UObject::*staticConstructor)(), void (UObject::*initializeValues)())
    : UState(EC_NativeConstructor, size, name, package), ClassFlags(flags | CLASS_Native), ClassUnique(0),
      ClassPlatformFlags(0), ClassWithin(nullptr), ClassConfigName(), ClassReps(), NetFields(), HideCategories(), AutoExpandCategories(), Field100(),
      Field10C(), ClassDefaultObject(nullptr), ClassConstructor(constructor), ClassStaticConstructor(staticConstructor),
      ClassInitializeValues(initializeValues), ComponentNameToDefaultObjectMap(), Interfaces(), ClassHeaderFilename(),
      NeedsDefaultProperties(1), AllReferenceTokens(), ReferenceTokenStream(), NativeConfigName(config)
{
    if (!GObjInitialized) {
        NextAutoRegister = GObjAutoRegister;
        GObjAutoRegister = this;
    }
}

// 822ed608: a class made by the loader. the rest of its memory is already set.
UClass::UClass()
    : ClassWithin(UObject::StaticClass()), ClassReps(), NetFields(), HideCategories(), AutoExpandCategories(), Field100(), Field10C(),
      ComponentNameToDefaultObjectMap(), Interfaces(), ClassHeaderFilename(), AllReferenceTokens(), ReferenceTokenStream()
{
    ::new (&Script) TArray<BYTE>;
    ::new (&ScriptObjectReferences) TArray<UObject*>;
    ::new (&FuncMap) TMap<FName, UFunction*>;
    GFunctionEpoch++;
}

// 822e8e40
void UField::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    SerializeObject(ar, SuperField);
    SerializeObject(ar, Next);
}

// 822e8e00
void UField::PostLoad()
{
    Super::PostLoad();
    Bind();
}

// 822e8da8
UClass* UField::GetOwnerClass()
{
    UObject* o = this;
    while (o->Class != UClass::StaticClass())
        o = o->Outer;
    return static_cast<UClass*>(o);
}

// 822e8ea8
void UStruct::Register()
{
    Super::Register();
    if (SuperField && SuperField->Index == -1)
        SuperField->Register();
}

// 822ea6b8
void UStruct::FinishDestroy()
{
    Script.Empty();
    Super::FinishDestroy();
}

void UStruct::PostLoad() { Super::PostLoad(); }

// 822ea990
void UStruct::ClearText()
{
    ScriptText = nullptr;
    CppText = nullptr;
}

UBOOL UStruct::IsChildOf(const UStruct* base) const
{
    for (const UField* s = this; s; s = s->SuperField)
        if (s == base)
            return 1;
    return 0;
}

// 822ec588
void UClass::Register()
{
    UObject::Register();
    if (SuperField && SuperField->Index == -1)
        SuperField->Register();
    ClassConfigName = FName(NativeConfigName);
    if (const UClass* super = GetSuperClass()) {
        ClassFlags |= super->ClassFlags & CLASS_Inherit;
        ClassPlatformFlags |= super->ClassPlatformFlags & CLASSPLATFORM_Inherit;
    }
    GetDefaultObject();
}

// 822ec498
UObject* UClass::GetDefaultObject()
{
    if (ClassDefaultObject)
        return ClassDefaultObject;
    UObject* superDefault = SuperField ? GetSuperClass()->GetDefaultObject() : nullptr;
    if (!superDefault && this != UObject::StaticClass())
        return ClassDefaultObject;
    ClassDefaultObject = StaticConstructObject(this, Outer, NAME_None, RF_ClassDefaultObject | RF_Public | RF_NeedLoad,
        superDefault, GError);
    if (ObjectFlags & RF_Native && ClassDefaultObject) {
        if (ClassStaticConstructor && (!SuperField || GetSuperClass()->ClassStaticConstructor != ClassStaticConstructor))
            (ClassDefaultObject->*ClassStaticConstructor)();
        PropagateDefaults();
    }
    return ClassDefaultObject;
}

// 822ec650
void UClass::PropagateDefaults()
{
    const UBOOL forced = (GUglyHackFlags & 2) != 0;
    if (!GSys || !NeedsDefaultProperties || (!HasAnyClassFlags(CLASS_Intrinsic) && !forced))
        return;
    UClass* super = GetSuperClass();
    if (super) {
        super->PropagateDefaults();
        if (!super->PropertyLink && !forced)
            return;
        if (HasAnyClassFlags(CLASS_Intrinsic)) {
            ClassFlags |= super->ClassFlags & CLASS_Inherit;
            ClassPlatformFlags |= super->ClassPlatformFlags & CLASSPLATFORM_Inherit;
        }
    }
    FArchive ar;
    Link(ar, 0);
    ClassDefaultObject->InitClassDefaultObject(this);
    if (ClassInitializeValues && (!super || super->ClassInitializeValues != ClassInitializeValues))
        (ClassDefaultObject->*ClassInitializeValues)();
    ClassDefaultObject->LoadConfig();
    ClassDefaultObject->LoadLocalized();
}


// 822c8700: only what the class itself lists, not its supers
UBOOL UClass::ImplementsInterface(const UClass* interface) const
{
    if (interface == UInterface::StaticClass())
        return 0;
    for (INT i = 0; i < Interfaces.Num(); i++)
        for (const UClass* c = Interfaces.Pairs(i).Key; c; c = c->GetSuperClass())
            if (c == interface)
                return 1;
    return 0;
}

void UField::AddCppProperty(UProperty* property) { appErrorf(TEXT("UField::AddCppProperty")); }

void UStruct::AddCppProperty(UProperty* property)
{
    property->Next = Children;
    Children = property;
}

// 822ed4d0
void UClass::SerializeDefaultObject(UObject* object, FArchive& ar)
{
    object->SerializeNetIndex(ar);
    ar.ArSerializingDefaults++;
    UClass* super = GetSuperClass();
    SerializeTaggedProperties(ar, reinterpret_cast<BYTE*>(object), super, reinterpret_cast<BYTE*>(object->ObjectArchetype));
    ar.ArSerializingDefaults--;
}

INT UClass::EmitStructArrayBegin(INT offset, INT stride)
{
    ReferenceTokenStream.AddItem(ReferenceStructArray | offset);
    ReferenceTokenStream.AddItem(stride);
    return ReferenceTokenStream.AddItem(0xdeadbabe);
}

// the last reference says how many arrays end with it. the skip index gets the way to the end for an empty array.
void UClass::EmitStructArrayEnd(INT skipIndex)
{
    DWORD& last = ReferenceTokenStream(ReferenceTokenStream.Num() - 1);
    last += 1u << 24;
    ReferenceTokenStream(skipIndex) = ((last >> 24) - 1) << 24 | (ReferenceTokenStream.Num() - skipIndex);
}

void UClass::AssembleReferenceTokens()
{
    if (ObjectFlags & RF_TokenStreamAssembled)
        return;
    for (const UClass* c = this; c; c = c->GetSuperClass())
        for (INT i = 0; i < c->ReferenceTokenStream.Num(); i++)
            AllReferenceTokens.AddItem(c->ReferenceTokenStream(i));
    AllReferenceTokens.AddItem(ReferenceEnd);
    ObjectFlags |= RF_TokenStreamAssembled;
}

void UClass::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (INT i = 0; i < ComponentNameToDefaultObjectMap.Num(); i++)
        AddReferencedObject(objects, ComponentNameToDefaultObjectMap.Pairs(i).Value);
    for (INT i = 0; i < Interfaces.Num(); i++)
        AddReferencedObject(objects, Interfaces.Pairs(i).Key);
}
