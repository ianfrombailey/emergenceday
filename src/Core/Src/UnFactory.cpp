// makes objects from files and text, and finds the classes that write them as text.
#include "UnFactory.h"

#include "UnArchive.h"
#include "UnFile.h"
#include "UnMisc.h"
#include "UnPaths.h"
#include "UnProp.h"

#include "Crt.h"

#include <cstddef>

IMPLEMENT_CLASS(UFactory)
IMPLEMENT_CLASS(UExporter)
IMPLEMENT_CLASS(UTextBuffer)
IMPLEMENT_CLASS(UTextBufferFactory)

FString UFactory::CurrentFilename;

// a list of texts that script can see
static void AddTextList(UObject* object, const TCHAR* name, const void* member)
{
    UArrayProperty* list = UProperty::NewNative<UArrayProperty>(object->Class, name, OffsetIn(object, member), 0, TEXT(""));
    void* memory = UObject::StaticAllocateObject(UStrProperty::StaticClass(), list, FName(TEXT("StrProperty0")), RF_Public, nullptr,
        GError, nullptr, nullptr, nullptr);
    list->Inner = new (memory) UStrProperty;
}

// ---- factories

UFactory::UFactory() : bEditAfterNew(0)
{
    ::new (&Description) FString;
    ::new (&Formats) TArray<FString>;
    ::new (&ValidGameNames) TArray<FString>;
}

void UFactory::StaticConstructor()
{
    UProperty::NewNative<UStrProperty>(Class, TEXT("Description"), OffsetIn(this, &Description), 0, TEXT(""));
    AddTextList(this, TEXT("Formats"), &Formats);
    Class->EmitObjectReference(OffsetIn(this, &SupportedClass));
    Class->EmitObjectReference(OffsetIn(this, &ContextClass));
}

void UFactory::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (!ar.ArIsLoading && !ar.ArIsSaving)
        SerializeObject(SerializeObject(ar, SupportedClass), ContextClass);
}

UObject* UFactory::StaticImportObject(UClass* c, UObject* outer, FName name, QWORD flags, const TCHAR* filename, UObject* context,
    FOutputDevice* warn)
{
    CurrentFilename = filename;
    TArray<UFactory*> factories;
    for (FObjectIterator it; it; ++it) {
        UClass* type = static_cast<UClass*>(*it);
        if (it->Class != UClass::StaticClass() || !type->IsChildOf(UFactory::StaticClass()))
            continue;
        const UFactory* defaults = static_cast<UFactory*>(type->GetDefaultObject());
        if (c && c->IsChildOf(defaults->SupportedClass) && defaults->AutoPriority >= 0)
            factories.AddUniqueItem(static_cast<UFactory*>(StaticConstructObject(type, GObjTransientPkg)));
    }
    Sort(factories.GetData(), factories.Num(), [](const UFactory* a, const UFactory* b) { return a->AutoPriority - b->AutoPriority; });

    const bool wantsNew = appStricmp(filename, TEXT("")) == 0;
    UBOOL wasRead = 0;
    UObject* made = nullptr;
    for (INT i = 0; i < factories.Num() && !made; i++) {
        UFactory* factory = factories(i);
        if (factory->bCreateNew != wantsNew)
            continue;
        if (factory->bCreateNew) {
            made = factory->FactoryCreateNew(c, outer, name, flags, context, warn);
        } else if (factory->bText) {
            FString data;
            FArchive* reader = GFileManager->CreateFileReader(filename);
            if (!reader || !appLoadFileToString(data, reader))
                continue;
            wasRead = 1;
            const TCHAR* text = *data;
            made = factory->FactoryCreateText(c, outer, name, flags, context, *ExtensionOf(filename), text, text + data.Len(), warn);
        } else {
            TArray<BYTE> data;
            FArchive* reader = GFileManager->CreateFileReader(filename);
            if (!reader || !appLoadFileToArray(data, reader))
                continue;
            wasRead = 1;
            data.AddItem(0);
            const BYTE* bytes = data.GetData();
            made = factory->FactoryCreateBinary(c, outer, name, flags, context, *ExtensionOf(filename), bytes,
                bytes + data.Num() - 1, warn);
        }
    }

    if (!made) {
        if (!wasRead)
            warn->Logf(*Localize(TEXT("Errors"), TEXT("NoFindImport")), filename);
        CurrentFilename = TEXT("");
        return nullptr;
    }
    if (UPackage* package = Cast<UPackage>(made->GetOutermost()))
        package->SetDirtyFlag(1);
    constexpr DWORD listChanged = 0x06, contentChanged = 0x0e, objectImported = 0x20;
    GCallbackEvent->Send(listChanged);
    GCallbackEvent->Send(contentChanged);
    GCallbackEvent->Send(objectImported, made);
    CurrentFilename = TEXT("");
    return made;
}

// ---- exporters

void UExporter::StaticConstructor()
{
    AddTextList(this, TEXT("FormatExtension"), &FormatExtension);
    AddTextList(this, TEXT("FormatDescription"), &FormatDescription);
    Class->EmitObjectReference(OffsetIn(this, &SupportedClass));
}

void UExporter::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    SerializeObject(ar, SupportedClass) << FormatExtension << FormatDescription;
}

UExporter* UExporter::FindExporter(UObject* object, const TCHAR* fileType)
{
    TMap<UClass*, UClass*> exporters;
    for (FObjectIterator it; it; ++it) {
        UClass* type = static_cast<UClass*>(*it);
        if (it->Class != UClass::StaticClass() || !type->IsChildOf(UExporter::StaticClass()))
            continue;
        const UExporter* defaults = static_cast<UExporter*>(type->GetDefaultObject());
        if (!defaults->SupportedClass || !object->IsA(defaults->SupportedClass))
            continue;
        for (INT i = 0; i < defaults->FormatExtension.Num(); i++)
            if (!appStricmp(*defaults->FormatExtension(i), fileType) || !appStricmp(*defaults->FormatExtension(i), TEXT("*")))
                exporters.Set(defaults->SupportedClass, type);
    }
    for (UClass* c = object->Class; c; c = c->GetSuperClass())
        if (UClass** type = exporters.Find(c))
            return static_cast<UExporter*>(StaticConstructObject(*type, GObjTransientPkg));
    return nullptr;
}

void UExporter::ExportToOutputDevice(UObject* object, UExporter* exporter, FOutputDevice& out, const TCHAR* fileType, INT indent,
    DWORD portFlags)
{
    if (!exporter)
        exporter = FindExporter(object, fileType);
    if (!exporter)
        return;
    constexpr DWORD PPF_ExportsNotFullyQualified = 0x100, PPF_Copy = 0x400;
    const INT before = exporter->TextIndent;
    exporter->TextIndent = indent;
    exporter->bSelectedOnly = 0;
    portFlags |= PPF_ExportsNotFullyQualified;
    if (!appStricmp(fileType, TEXT("COPY")))
        portFlags |= PPF_Copy;
    exporter->ExportText(object, fileType, out, GWarn, portFlags);
    exporter->TextIndent = before;
}

// ---- text

void UTextBuffer::Serialize(FArchive& ar)
{
    UObject::Serialize(ar);
    ar.Serialize(&Pos, sizeof(Pos));
    ar.Serialize(&Top, sizeof(Top));
    ar << Text;
}

void UTextBufferFactory::InitializeIntrinsicPropertyValues()
{
    Formats.AddItem(FString(TEXT("txt;Text files")));
    SupportedClass = UTextBuffer::StaticClass();
    bCreateNew = 0;
    bText = 1;
}

UObject* UTextBufferFactory::FactoryCreateText(UClass*, UObject* outer, FName name, QWORD flags, UObject*, const TCHAR*,
    const TCHAR*& buffer, const TCHAR*, FOutputDevice*)
{
    void* memory = StaticAllocateObject(UTextBuffer::StaticClass(), outer, name, flags, nullptr, GError, nullptr, nullptr, nullptr);
    UTextBuffer* result = memory ? new (memory) UTextBuffer : nullptr;
    result->Text = buffer;
    return result;
}
