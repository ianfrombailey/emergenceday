// the properties of structs: where a value is and how to copy, compare, store and print it. part of UnClass.h.
#pragma once

// a value of ArrayDim elements inside an object, a struct or the parameters of a function
class UProperty : public UField {
    DECLARE_CLASS(UProperty, UField, UField, 0x8001, "Core", "Engine")

    INT ArrayDim;                    // 0x44
    INT ElementSize;                 // 0x48
    QWORD PropertyFlags;             // 0x4c
    FName Category{NoInit};          // 0x54
    WORD RepOffset;                  // 0x5c
    WORD RepIndex;                   // 0x5e
    INT Offset;                      // 0x60
    UProperty* PropertyLinkNext;     // 0x64
    UProperty* ConfigLinkNext;       // 0x68
    UProperty* ConstructorLinkNext;  // 0x6c
    UProperty* RefLinkNext;          // 0x70
    UProperty* RepOwner;             // 0x74
    UProperty* ComponentLinkNext;    // 0x78

    // 8243a3b0
    UProperty()
    {
        SuperField = nullptr;
        ArrayDim = 1;
        RefLinkNext = nullptr;
    }

    void StaticConstructor();
    void Serialize(FArchive& ar) override;

    // the macro that declares the type in a header, and what goes in its brackets
    virtual FString GetCPPMacroType(FString& extended) const { return FString(TEXT("")); }            // 0xdc
    // the type, and its template arguments. extended may be null.
    virtual FString GetCPPType(FString* extended = nullptr, DWORD flags = 0) const { return FString(TEXT("")); } // 0xe0
    // sets the size and the offset, after the property before it
    virtual void Link(FArchive& ar, UProperty* previous) {}                                          // 0xe4
    // compares one element. b may be null for a zero.
    virtual UBOOL Identical(const void* a, const void* b, DWORD portFlags = 0) const { return 0; }    // 0xe8
    virtual void SerializeItem(FArchive& ar, void* value, INT maxReadBytes = 0, void* defaults = nullptr) const {} // 0xec
    virtual UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const;                 // 0xf0
    virtual void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent,
        DWORD portFlags) const {}                                                                    // 0xf4
    // reads one element and returns the text after it, or null when it is not valid
    virtual const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent,
        FOutputDevice* errors = nullptr) const { return nullptr; }                                   // 0xf8
    virtual UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const { return 0; }          // 0xfc
    virtual UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const { return 0; }    // 0x100
    // copies one element. with an owner, the objects it holds are instanced for it.
    virtual void CopySingleValue(void* dest, const void* src, UObject* subobjectRoot = nullptr,
        UObject* destOwner = nullptr, FObjectInstancingGraph* graph = nullptr) const;                 // 0x104
    // copies all elements
    virtual void CopyCompleteValue(void* dest, const void* src, UObject* subobjectRoot = nullptr,
        UObject* destOwner = nullptr, FObjectInstancingGraph* graph = nullptr) const;                 // 0x108
    // with PPF_LocalizedOnly a value counts, and is cleared, only when it is localized
    virtual UBOOL HasValue(const BYTE* data, DWORD portFlags = 0) const { return 0; }                 // 0x10c
    virtual void ClearValue(BYTE* data, DWORD portFlags = 0) const {}                                 // 0x110
    virtual void DestroyValue(void* dest) const {}                                                   // 0x114
    // whether the value is written out as text
    virtual UBOOL Port(DWORD portFlags = 0) const;                                                   // 0x118
    // the name of the type in tagged properties
    virtual FName GetID() const;                                                                     // 0x11c
    virtual UBOOL IsLocalized() const { return (PropertyFlags & CPF_Localized) != 0; }                // 0x120
    virtual UBOOL Slot124() const { return 0; }                                                      // 0x124, true for strings and arrays
    virtual void InstanceComponents(void* data, const void* defaults, UObject* owner,
        FObjectInstancingGraph* graph) const {}                                                      // 0x128
    virtual INT GetMinAlignment() const { return 1; }                                                // 0x12c
    virtual UBOOL ContainsObjectReference() const { return 0; }                                      // 0x130
    virtual UBOOL ContainsInstancedObjectProperty() const { return 0; }                              // 0x134
    virtual void InstanceSubobjects(void* data, const void* defaults, UObject* owner,
        FObjectInstancingGraph* graph) const {}                                                      // 0x138
    // adds where the references are to the tokens of the garbage collector
    virtual void EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const {}                    // 0x13c

    BYTE* ValuePtr(BYTE* object) const { return object + Offset; }
    INT GetSize() const { return ArrayDim * ElementSize; }
    // false for a value the archive leaves out
    UBOOL ShouldSerializeValue(const FArchive& ar) const;
    // false, with a warning, for a config or localized property
    UBOOL ValidateImportFlags(FOutputDevice* errors) const;
    // writes one element of the value in an object as text, unless it is as in defaults
    UBOOL ExportElement(INT index, FString& text, const BYTE* data, const BYTE* defaults, UObject* parent, DWORD portFlags) const;

    // reads a word or a quoted text into token and returns the text after it, or null
    static const TCHAR* ReadToken(const TCHAR* text, FString& token, UBOOL dottedNames = 0);

    // 824309c0: makes a property of a native class and adds it to the class
    template <class T>
    static T* NewNative(UField* outer, const TCHAR* name, INT offset, QWORD flags, const TCHAR* category = TEXT("Options"))
    {
        void* memory = StaticAllocateObject(T::StaticClass(), outer, FName(name), RF_Public, nullptr, GError, nullptr, nullptr, nullptr);
        T* property = new (memory) T;
        property->Offset = offset;
        property->PropertyFlags = flags;
        property->Category = FName(category);
        property->ObjectFlags |= RF_Transient | RF_Native;
        outer->AddCppProperty(property);
        return property;
    }
    // the property of the elements of an array. it belongs to the array and is in no list, the caller puts it in Inner.
    template <class T>
    static T* NewInner(UProperty* array, const TCHAR* name, QWORD flags = 0)
    {
        void* memory = StaticAllocateObject(T::StaticClass(), array, FName(name), RF_Public, nullptr, GError, nullptr, nullptr, nullptr);
        T* property = new (memory) T;
        property->PropertyFlags = flags;
        return property;
    }

protected:
    // places the property at the end of the struct so far
    void PlaceValue(INT elementSize);
    // the test HasValue and ClearValue start with
    UBOOL IsCovered(DWORD portFlags) const { return !(portFlags & PPF_LocalizedOnly) || IsLocalized(); }
};

class UByteProperty : public UProperty {
    DECLARE_CLASS(UByteProperty, UProperty, UField, 0x10008000, "Core", "Engine")

    UEnum* Enum; // 0x7c, null for a plain number

    UByteProperty() = default;
    void StaticConstructor();
    void Serialize(FArchive& ar) override;
    FString GetCPPMacroType(FString& extended) const override { return FString(TEXT("BYTE")); }
    FString GetCPPType(FString* extended, DWORD flags) const override { return FString(TEXT("BYTE")); }
    void Link(FArchive& ar, UProperty* previous) override { PlaceValue(sizeof(BYTE)); }
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const override;
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const override;
    UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const override;
    void CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    void CopyCompleteValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
};

class UIntProperty : public UProperty {
    DECLARE_CLASS(UIntProperty, UProperty, UField, 0x10008000, "Core", "Engine")

    UIntProperty() = default;
    FString GetCPPMacroType(FString& extended) const override { return FString(TEXT("INT")); }
    FString GetCPPType(FString* extended, DWORD flags) const override { return FString(TEXT("INT")); }
    void Link(FArchive& ar, UProperty* previous) override { PlaceValue(sizeof(INT)); }
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const override;
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const override;
    UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const override;
    void CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    void CopyCompleteValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
    INT GetMinAlignment() const override { return alignof(INT); }
};

// one bit of a word
class UBoolProperty : public UProperty {
    DECLARE_CLASS(UBoolProperty, UProperty, UField, 0x10028000, "Core", "Engine")

    DWORD BitMask; // 0x7c

    UBoolProperty() = default;
    void Serialize(FArchive& ar) override;
    FString GetCPPMacroType(FString& extended) const override { return FString(TEXT("UBOOL")); }
    FString GetCPPType(FString* extended, DWORD flags) const override { return FString(TEXT("UBOOL")); }
    void Link(FArchive& ar, UProperty* previous) override;
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const override;
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const override;
    UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const override;
    void CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
    INT GetMinAlignment() const override { return alignof(DWORD); }

private:
    void SetBit(void* data, UBOOL set) const;
};

class UFloatProperty : public UProperty {
    DECLARE_CLASS(UFloatProperty, UProperty, UField, 0x10008000, "Core", "Engine")

    UFloatProperty() = default;
    FString GetCPPMacroType(FString& extended) const override { return FString(TEXT("FLOAT")); }
    FString GetCPPType(FString* extended, DWORD flags) const override { return FString(TEXT("FLOAT")); }
    void Link(FArchive& ar, UProperty* previous) override { PlaceValue(sizeof(FLOAT)); }
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const override;
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const override;
    UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const override;
    void CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    void CopyCompleteValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
    INT GetMinAlignment() const override { return alignof(FLOAT); }
};

class UObjectProperty : public UProperty {
    DECLARE_CLASS(UObjectProperty, UProperty, UField, 0x10018000, "Core", "Engine")

    UClass* PropertyClass; // 0x7c

    UObjectProperty() = default;
    void StaticConstructor();
    void Serialize(FArchive& ar) override;
    FString GetCPPMacroType(FString& extended) const override;
    FString GetCPPType(FString* extended, DWORD flags) const override;
    void Link(FArchive& ar, UProperty* previous) override;
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const override;
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const override;
    UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const override;
    void CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    void CopyCompleteValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner, FObjectInstancingGraph* graph) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
    INT GetMinAlignment() const override { return alignof(UObject*); }
    UBOOL ContainsObjectReference() const override { return 1; }
    UBOOL ContainsInstancedObjectProperty() const override { return (PropertyFlags & CPF_NeedCtorLink) != 0; }
    void InstanceSubobjects(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const override;
    void EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const override;

    // an object of the class by a name, first in parent and the objects around it, then anywhere
    static UObject* FindImportedObject(UObject* parent, UClass* c, const TCHAR* text, UBOOL tryLastName);
};

class UComponentProperty : public UObjectProperty {
    DECLARE_CLASS(UComponentProperty, UObjectProperty, UField, 0x10000000, "Core", "Engine")

    UComponentProperty() = default;
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    FName GetID() const override { return FName(NAME_ObjectProperty); }
    void InstanceComponents(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const override;
};

class UClassProperty : public UObjectProperty {
    DECLARE_CLASS(UClassProperty, UObjectProperty, UField, 0x10000000, "Core", "Engine")

    UClass* MetaClass; // 0x80

    UClassProperty() = default;
    void StaticConstructor();
    void Serialize(FArchive& ar) override;
    FString GetCPPMacroType(FString& extended) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    FName GetID() const override { return FName(NAME_ObjectProperty); }
};

class UInterfaceProperty : public UProperty {
    DECLARE_CLASS(UInterfaceProperty, UProperty, UField, 0x0, "Core", "Engine")

    UClass* InterfaceClass; // 0x7c

    UInterfaceProperty() = default;
    void StaticConstructor();
    void Serialize(FArchive& ar) override;
    FString GetCPPMacroType(FString& extended) const override;
    FString GetCPPType(FString* extended, DWORD flags) const override;
    void Link(FArchive& ar, UProperty* previous) override;
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const override { return 0; }
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const override;
    UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const override;
    void CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
    INT GetMinAlignment() const override { return alignof(FScriptInterface); }
    UBOOL ContainsObjectReference() const override { return 1; }
    void EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const override;

private:
    // the name of the native interface the class is or comes from
    FString NativeInterfaceName() const;
};

class UNameProperty : public UProperty {
    DECLARE_CLASS(UNameProperty, UProperty, UField, 0x10008000, "Core", "Engine")

    UNameProperty() = default;
    FString GetCPPMacroType(FString& extended) const override { return FString(TEXT("NAME")); }
    FString GetCPPType(FString* extended, DWORD flags) const override { return FString(TEXT("FName")); }
    void Link(FArchive& ar, UProperty* previous) override { PlaceValue(sizeof(FName)); }
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const override;
    UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const override;
    void CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    void CopyCompleteValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
    INT GetMinAlignment() const override { return alignof(FName); }
};

class UStrProperty : public UProperty {
    DECLARE_CLASS(UStrProperty, UProperty, UField, 0x10008000, "Core", "Engine")

    UStrProperty() = default;
    void Serialize(FArchive& ar) override { UProperty::Serialize(ar); }
    FString GetCPPMacroType(FString& extended) const override { return FString(TEXT("STR")); }
    FString GetCPPType(FString* extended, DWORD flags) const override { return FString(TEXT("FString")); }
    void Link(FArchive& ar, UProperty* previous) override;
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const override;
    UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const override;
    void CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
    void DestroyValue(void* dest) const override;
    UBOOL Slot124() const override { return 1; }
    INT GetMinAlignment() const override { return alignof(FString); }
};

class UArrayProperty : public UProperty {
    DECLARE_CLASS(UArrayProperty, UProperty, UField, 0x10008000, "Core", "Engine")

    UProperty* Inner; // 0x7c, describes one element

    UArrayProperty() = default;
    void StaticConstructor();
    void Serialize(FArchive& ar) override;
    FString GetCPPMacroType(FString& extended) const override;
    FString GetCPPType(FString* extended, DWORD flags) const override;
    void Link(FArchive& ar, UProperty* previous) override;
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const override { return 1; }
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const override;
    UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const override;
    void CopyCompleteValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner, FObjectInstancingGraph* graph) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
    void DestroyValue(void* dest) const override;
    UBOOL IsLocalized() const override { return Inner->IsLocalized() || UProperty::IsLocalized(); }
    UBOOL Slot124() const override { return 1; }
    void InstanceComponents(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const override;
    INT GetMinAlignment() const override { return alignof(FArray); }
    UBOOL ContainsObjectReference() const override { return Inner->ContainsObjectReference(); }
    UBOOL ContainsInstancedObjectProperty() const override { return Inner->ContainsInstancedObjectProperty(); }
    void InstanceSubobjects(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const override;
    void EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const override;

    // makes room for new elements and gives them their defaults
    void InsertElements(FArray& array, INT index, INT count) const;
};

// maps of script were never finished: only their size is known
class UMapProperty : public UProperty {
    DECLARE_CLASS(UMapProperty, UProperty, UField, 0x10008000, "Core", "Engine")

    UProperty* Key;   // 0x7c
    UProperty* Value; // 0x80

    UMapProperty() = default;
    void StaticConstructor();
    void Serialize(FArchive& ar) override;
    FString GetCPPType(FString* extended, DWORD flags) const override;
    void Link(FArchive& ar, UProperty* previous) override;
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override { return 1; }
    UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const override { return 1; }
    const TCHAR* ImportText(const TCHAR* text, BYTE*, DWORD, UObject*, FOutputDevice*) const override { return text; }
    void CopySingleValue(void*, const void*, UObject*, UObject*, FObjectInstancingGraph*) const override {}
    void CopyCompleteValue(void*, const void*, UObject*, UObject*, FObjectInstancingGraph*) const override {}
    UBOOL IsLocalized() const override { return 0; }
    INT GetMinAlignment() const override { return alignof(FScriptMap); }
};

class UStructProperty : public UProperty {
    DECLARE_CLASS(UStructProperty, UProperty, UField, 0x10108000, "Core", "Engine")

    UScriptStruct* Struct; // 0x7c

    // gives a new, zeroed value the defaults of the struct
    void InitializeValue(BYTE* data) const;

    UStructProperty() = default;
    void StaticConstructor();
    void Serialize(FArchive& ar) override;
    FString GetCPPMacroType(FString& extended) const override;
    FString GetCPPType(FString* extended, DWORD flags) const override;
    void Link(FArchive& ar, UProperty* previous) override;
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const override;
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    void CopySingleValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner, FObjectInstancingGraph* graph) const override;
    void CopyCompleteValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner, FObjectInstancingGraph* graph) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
    void DestroyValue(void* dest) const override;
    UBOOL IsLocalized() const override;
    void InstanceComponents(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const override;
    INT GetMinAlignment() const override;
    UBOOL ContainsObjectReference() const override;
    UBOOL ContainsInstancedObjectProperty() const override;
    void InstanceSubobjects(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const override;
    void EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const override;
};

class UDelegateProperty : public UProperty {
    DECLARE_CLASS(UDelegateProperty, UProperty, UField, 0x10008000, "Core", "Engine")

    UFunction* Function;        // 0x7c, has the parameters a delegate must take
    FName DelegateName{NoInit}; // 0x80

    UDelegateProperty() = default;
    void StaticConstructor();
    void Serialize(FArchive& ar) override;
    FString GetCPPMacroType(FString& extended) const override { return FString(TEXT("DELEGATE")); }
    FString GetCPPType(FString* extended, DWORD flags) const override { return FString(TEXT("FScriptDelegate")); }
    void Link(FArchive& ar, UProperty* previous) override;
    UBOOL Identical(const void* a, const void* b, DWORD portFlags) const override;
    void SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const override;
    UBOOL NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const override;
    void ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent, DWORD portFlags) const override;
    const TCHAR* ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent, FOutputDevice* errors) const override;
    UBOOL GetPropertyValue(BYTE* address, UPropertyValue& value) const override;
    UBOOL SetPropertyValue(BYTE* address, const UPropertyValue& value) const override;
    void CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const override;
    void CopyCompleteValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner, FObjectInstancingGraph* graph) const override;
    UBOOL HasValue(const BYTE* data, DWORD portFlags) const override;
    void ClearValue(BYTE* data, DWORD portFlags) const override;
    INT GetMinAlignment() const override { return alignof(FScriptDelegate); }
    UBOOL ContainsObjectReference() const override { return 1; }
    void EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const override;
};
