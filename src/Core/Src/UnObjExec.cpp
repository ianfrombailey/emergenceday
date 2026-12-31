// the console commands that look at objects.
#include <cmath>

#include "UnClass.h"
#include "UnConfig.h"
#include "UnCountMem.h"
#include "UnFactory.h"
#include "UnFile.h"
#include "UnLinker.h"
#include "UnMalloc.h"
#include "UnMemStack.h"
#include "UnObjectCollector.h"
#include "UnOutputDevices.h"
#include "UnParse.h"
#include "UnScript.h"
#include "UnSystem.h"

// the render thread's fence is in Engine
void BeginFence(INT& fence);
void WaitForFence(INT& fence, DWORD pending);

static UBOOL SortByName;  // 82bed1d8
static UBOOL SortByCount; // 82bed1dc

static FString NameOf(const UObject* object) { return object ? object->GetName() : FString(TEXT("None")); }
static INT Kilobytes(INT bytes) { return bytes / 1024; }
static const BYTE* BytesOf(const UObject* object) { return reinterpret_cast<const BYTE*>(object); }

static UBOOL IsInside(const UObject* object, const UObject* outer)
{
    for (const UObject* o = object->Outer; o; o = o->Outer)
        if (o == outer)
            return 1;
    return 0;
}

static FString Spaces(INT count)
{
    FString text;
    while (count-- > 0)
        text.AppendChar(' ');
    return text;
}

// 820d3670: puts the lines into a text
class FStringOutputDevice : public FOutputDevice {
public:
    void Serialize(const TCHAR* text, DWORD) override { Text += text; }
    FString Text;
};

// 82104990: counts how often an object refers to another one, and through which properties
class FFindReferences : public FArchive {
public:
    FFindReferences(UObject* target, UObject* source, UBOOL findAlsoWeakReferences) : Target(target), Recursive(findAlsoWeakReferences) // 8242fdf0
    {
        ArIsObjectReferenceCollector = 1;
        ArIgnoreOuterRef = 1;
        if (Recursive) {
            ArIsSaving = 1;
            ArIsPersistent = 1;
        }
        source->Serialize(*this);
    }
    using FArchive::operator<<;
    FArchive& operator<<(UObject*& object) override // 8242fed8
    {
        if (object == Target) {
            if (GSerializedProperty)
                Properties.AddUniqueItem(GSerializedProperty);
            Count++;
        }
        // what a saved object takes with it
        if (Recursive && object && !object->IsPendingKill() && (!object->HasAnyFlags(RF_Transient) || object->HasAnyFlags(RF_Public))
            && !object->HasAnyFlags(RF_TagExp)) {
            if (object->HasAnyFlags(RF_Native | RF_Standalone | RF_RootSet))
                *this << object->Outer;
            *this << object->ObjectArchetype;
        }
        return *this;
    }

    UObject* Target;              // 0x6c
    INT Count = 0;                // 0x70
    UBOOL Recursive;              // 0x74
    TArray<UProperty*> Properties; // 0x78
};

// 822af270
static void ShowReferences(UObject* target, FOutputDevice& out)
{
    out.Logf(TEXT("\n"));
    out.Logf(TEXT("Referencers of %s:\n"), *UObject::GetFullName(target));
    for (FObjectIterator it; it; ++it) {
        UObject* const object = *it;
        if (object == target)
            continue;
        FFindReferences found(target, object, 0);
        if (found.Count <= 0)
            continue;
        out.Logf(TEXT("   %s (%i)\n"), *UObject::GetFullName(object), found.Count);
        for (INT i = 0; i < found.Properties.Num(); i++)
            out.Logf(TEXT("      %i) %s\n"), i, *UObject::GetFullName(found.Properties(i)));
    }
    out.Logf(TEXT("\r\n"));
}

// 821049f0: lists what an object refers to in other packages
class FShowPackageReferences : public FArchive {
public:
    FShowPackageReferences(FOutputDevice& out, UObject* outer, UObject* object, const TArray<UObject*>& exclude) // 8242fb10
        : Object(object), Outer(outer), Out(out), Exclude(exclude)
    {
        ArIsObjectReferenceCollector = 1;
        Object->Serialize(*this);
    }
    using FArchive::operator<<;
    FArchive& operator<<(UObject*& object) override // 8242fcb0
    {
        if (!object || object->Outer == Outer || Exclude.FindItem(object->Outer) != -1)
            return *this;
        if (!FoundAny)
            Out.Logf(TEXT("   %s references:"), *UObject::GetFullName(Object));
        Out.Logf(TEXT("      %s"), *UObject::GetFullName(object));
        FoundAny = 1;
        return *this;
    }

private:
    UObject* Object;                  // 0x6c
    UObject* Outer;                   // 0x70
    FOutputDevice& Out;               // 0x74
    const TArray<UObject*>& Exclude;  // 0x78
    UBOOL FoundAny = 0;               // 0x88
};

// 822aef10: the classes below one
static void ShowClasses(UClass* c, FOutputDevice& out, INT indent)
{
    out.Logf(TEXT("%s%s"), *Spaces(indent), *NameOf(c));
    for (FObjectIterator it(UClass::StaticClass()); it; ++it)
        if (!it->HasAnyFlags(RF_ClassDefaultObject) && static_cast<UClass*>(*it)->SuperField == c)
            ShowClasses(static_cast<UClass*>(*it), out, indent + 2);
}

// 822aff48: "class property value"
static void PerformSetCommand(const TCHAR* text, FOutputDevice& out, UBOOL notify)
{
    TCHAR className[256];
    if (ParseToken(&text, className, 256, 1))
        if (UClass* c = static_cast<UClass*>(UObject::StaticFindObject(UClass::StaticClass(), ANY_PACKAGE, className))) {
            TCHAR propertyName[256];
            UProperty* property = nullptr;
            if (ParseToken(&text, propertyName, 256, 1))
                property = c->FindField<UProperty, CLASS_IsAUProperty>(propertyName);
            if (!property) {
                out.Logf(NAME_ExecWarning, TEXT("Unrecognized property %s"), propertyName);
                return;
            }
            while (*text == ' ')
                text++;
            UObject::GlobalSetProperty(text, c, property, property->Offset, notify);
            return;
        }
    out.Logf(NAME_ExecWarning, TEXT("Unrecognized class %s"), className);
}

struct FFlagName {
    QWORD Flag;
    const TCHAR* Name;
};
// 82c11b30, filled in 822af5f8
static const FFlagName ObjectFlagNames[] = {
    {0x2, TEXT("InSingularFunc")}, {0x4, TEXT("StateChanged")}, {0x8, TEXT("DebugPostLoad")}, {0x10, TEXT("DebugSerialize")},
    {0x20000, TEXT("DebugBeginDestroyed")}, {0x20, TEXT("DebugFinishDestroyed")}, {0x40, TEXT("EdSelected")},
    {0x80, TEXT("ZombieComponent")}, {0x100, TEXT("Protected")}, {0x200, TEXT("ClassDefaultObject")}, {0x400, TEXT("ArchetypeObject")},
    {0x800, TEXT("ForceTagExp")}, {0x1000, TEXT("TokenStreamAssembled")}, {0x2000, TEXT("MisalignedObject")},
    {1ull << 32, TEXT("Transactional")}, {1ull << 33, TEXT("Unreachable")}, {1ull << 34, TEXT("Public")}, {1ull << 35, TEXT("TagImp")},
    {1ull << 36, TEXT("TagExp")}, {1ull << 37, TEXT("Obsolete")}, {1ull << 38, TEXT("TagGarbage")}, {1ull << 39, TEXT("DisregardForGC")},
    {1ull << 40, TEXT("PerObjectLocalized")}, {1ull << 41, TEXT("NeedLoad")}, {1ull << 42, TEXT("AsyncLoading")},
    {1ull << 44, TEXT("Suppress")}, {1ull << 45, TEXT("InEndState")}, {1ull << 46, TEXT("Transient")}, {1ull << 47, TEXT("Cooked")},
    {1ull << 48, TEXT("LoadForClient")}, {1ull << 49, TEXT("LoadForServer")}, {1ull << 50, TEXT("LoadForEdit")},
    {1ull << 51, TEXT("Standalone")}, {1ull << 52, TEXT("NotForClient")}, {1ull << 53, TEXT("NotForServer")},
    {1ull << 54, TEXT("NotForEdit")}, {0x4000, TEXT("RootSet")}, {0x8000, TEXT("BeginDestroyed")}, {0x10000, TEXT("FinishDestroyed")},
    {1ull << 56, TEXT("NeedPostLoad")}, {1ull << 57, TEXT("HasStack")}, {1ull << 58, TEXT("Native")}, {1ull << 59, TEXT("Marked")},
    {1ull << 60, TEXT("ErrorShutdown")}, {1ull << 61, TEXT("PendingKill")},
};

// 822afc50
static void ShowObjectFlags(UObject* object, FOutputDevice& out)
{
    if (!object)
        return;
    FString text = Printf(TEXT("%s:\t"), *UObject::GetFullName(object));
    for (const FFlagName& flag : ObjectFlagNames)
        if (object->HasAnyFlags(flag.Flag))
            text += *Printf(TEXT("%s "), flag.Name);
    out.Logf(TEXT("%s"), *text);
}

// 822afe50: the flags of all objects that the values of a struct refer to
static void ShowPropertyFlags(UStruct* type, const BYTE* data, FOutputDevice& out)
{
    for (FPropertyIterator it(type); it; ++it)
        for (INT i = 0; i < it->ArrayDim; i++) {
            const BYTE* const value = data + it->Offset + i * it->ElementSize;
            if (Cast<UObjectProperty>(*it))
                ShowObjectFlags(*reinterpret_cast<UObject* const*>(value), out);
            else if (it->Class->HasAnyClassFlags(CLASS_IsAUStructProperty))
                ShowPropertyFlags(static_cast<UStructProperty*>(*it)->Struct, value, out);
        }
}

// writes an object that belongs to a property as text, once
static void ExportSubobject(UProperty* property, UObject* object, UObject* parent, FOutputDevice& out, DWORD portFlags)
{
    if (!object || object->HasAnyFlags(RF_TagImp))
        return;
    if (property->Class == UComponentProperty::StaticClass() && object->Outer != parent) {
        object->ObjectFlags |= RF_TagExp;
        return;
    }
    object->ObjectFlags |= RF_TagImp;
    UExporter::ExportToOutputDevice(object, nullptr, out, TEXT("T3D"), 0, portFlags);
}

static UBOOL HoldsExportedObject(const UProperty* property, const UProperty* element)
{
    return (property->PropertyFlags & CPF_ExportObject) && element && element->Class->HasAnyClassFlags(CLASS_IsAUObjectProperty);
}

// 822a9a68: the values that are not as in diff, one on each line
static void ExportProperties(FOutputDevice& out, UClass* c, const BYTE* data, UClass* diffClass, const BYTE* diff, UObject* parent,
    DWORD portFlags)
{
    if (parent->Class == UClass::StaticClass())
        parent = static_cast<UClass*>(parent)->GetDefaultObject();
    const DWORD itemFlags = portFlags | PPF_Delimited;
    for (UProperty* property = c->PropertyLink; property; property = property->PropertyLinkNext) {
        if (!property->Port(portFlags))
            continue;
        const FString name = property->GetName();
        const UBOOL inDiff = diffClass && property->Offset < diffClass->GetPropertiesSize();
        UArrayProperty* const array = Cast<UArrayProperty>(property);
        for (INT i = 0; i < property->ArrayDim; i++) {
            const INT offset = property->Offset + i * property->ElementSize;
            if (array) {
                UProperty* const inner = array->Inner;
                const FArray& values = *reinterpret_cast<const FArray*>(data + offset);
                const FArray* const defaults = inDiff ? reinterpret_cast<const FArray*>(diff + offset) : nullptr;
                for (INT j = 0; j < values.ArrayNum; j++) {
                    const BYTE* const value = static_cast<const BYTE*>(values.Data) + j * inner->ElementSize;
                    const BYTE* const old = defaults && j < defaults->ArrayNum ? static_cast<const BYTE*>(defaults->Data) + j * inner->ElementSize : nullptr;
                    if (old && (old == value || inner->Identical(value, old, itemFlags)))
                        continue;
                    FString text;
                    inner->ExportTextItem(text, value, old, parent, itemFlags);
                    if (HoldsExportedObject(property, inner))
                        ExportSubobject(property, *reinterpret_cast<UObject* const*>(value), parent, out, portFlags);
                    out.Logf(TEXT("%s%s(%i)=%s\r\n"), TEXT(""), *name, j, *text);
                }
                continue;
            }
            FString text;
            if (!property->ExportElement(i, text, data, inDiff ? diff : nullptr, parent, itemFlags))
                continue;
            if (HoldsExportedObject(property, property))
                ExportSubobject(property, *reinterpret_cast<UObject* const*>(data + offset), parent, out, portFlags);
            if (property->ArrayDim == 1)
                out.Logf(TEXT("%s%s=%s\r\n"), TEXT(""), *name, *text);
            else
                out.Logf(TEXT("%s%s(%i)=%s\r\n"), TEXT(""), *name, i, *text);
        }
    }
}

// keeps the flags of all objects and gives them back at the end
class FScopedObjectFlags {
public:
    FScopedObjectFlags() // 822b9b00
    {
        for (FObjectIterator it; it; ++it)
            Saved.Set(*it, it->ObjectFlags);
    }
    ~FScopedObjectFlags() // 822b9a78
    {
        for (INT i = 0; i < Saved.Num(); i++)
            Saved.Pairs(i).Key->ObjectFlags = Saved.Pairs(i).Value;
    }

private:
    TMap<UObject*, QWORD> Saved;
};

// 822a99a0: writes an object with its components to the log
static void DumpComponents(UObject* object)
{
    FScopedObjectFlags flags;
    for (FObjectIterator it; it; ++it)
        it->ObjectFlags &= ~(RF_TagImp | RF_TagExp);
    ExportProperties(*GLog, object->Class, BytesOf(object), nullptr, nullptr, object, 0x80);
}

template <class T>
static void WriteForTool(FArchive& ar, T value)
{
    if (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
        std::reverse(reinterpret_cast<BYTE*>(&value), reinterpret_cast<BYTE*>(&value + 1));
    ar.Serialize(&value, sizeof(value));
}

// 82316ce0: the length of a cycle, the names of the functions, and the calls up to the first 0. little endian, for a tool on the pc.
static void WriteScriptProfile(FArchive& ar)
{
    TArray<uintptr_t>& calls = *GScriptCallTracker;
    if (!calls.Num())
        return;
    constexpr uintptr_t EndMarker = 3;
    INT last = calls.FindItem(0);
    if (calls.FindItem(EndMarker) == -1) {
        calls.InsertItem(EndMarker, last);
        last++;
    }

    TArray<UFunction*> functions;
    for (FObjectIterator it(UFunction::StaticClass()); it; ++it)
        if (!it->HasAnyFlags(RF_ClassDefaultObject))
            functions.AddItem(static_cast<UFunction*>(*it));
    WriteForTool<DOUBLE>(ar, GSecondsPerCycle * 1000000.0);
    WriteForTool<DWORD>(ar, functions.Num());
    for (INT i = 0; i < functions.Num(); i++) {
        const FString name = functions(i)->GetPathName();
        WriteForTool<DWORD>(ar, static_cast<DWORD>(reinterpret_cast<uintptr_t>(functions(i))));
        WriteForTool<DWORD>(ar, name.Len());
        for (INT c = 0; c < name.Len(); c++)
            WriteForTool<BYTE>(ar, name(c) > 0xff ? 0x7f : static_cast<BYTE>(name(c)));
    }
    for (INT i = 0; i <= last; i++)
        WriteForTool<DWORD>(ar, static_cast<DWORD>(calls(i)));
}

static UBOOL ExecProfileScript(const TCHAR* cmd)
{
    if (ParseCommand(&cmd, TEXT("START"))) {
        delete GScriptCallTracker;
        GScriptCallTracker = new FScriptCallTracker;
        GScriptCallTracker->Reset();
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("STOP"))) {
        if (!GScriptCallTracker)
            return 1;
        GScriptCallTracker->AddItem(0);
        const FSystemTime time = appSystemTime();
        const FString folder = Printf(TEXT("..\\%sGame\\"), GGameName);
        const FString name = Printf(TEXT("%sProfiling\\%sGame-Xenon-%i.%02i.%02i-%02i.%02i.%02i.uprof"), *folder, GGameName, time.Year, time.Month,
            time.Day, time.Hour, time.Minute, time.Second);
        GFileManager->MakeDirectory(*(folder + TEXT("Profiling\\")));
        if (FArchive* ar = GFileManager->CreateFileWriter(*name, 0, GNull)) {
            WriteScriptProfile(*ar);
            delete ar;
        }
        delete GScriptCallTracker;
        GScriptCallTracker = nullptr;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("RESET"))) {
        if (GScriptCallTracker)
            GScriptCallTracker->Reset();
        return 1;
    }
    return 0;
}

// turns the lines of a log, or of all logs, on or off
static void SuppressLog(const FName& name, UBOOL suppress)
{
    const auto set = [&](FNameEntry* entry) {
        if (entry)
            entry->Flags = suppress ? entry->Flags | RF_Suppress : entry->Flags & ~RF_Suppress;
    };
    if (name == NAME_None)
        return;
    if (name == FName(NAME_All)) {
        for (INT i = 0; i < FName::Names.Num(); i++)
            set(FName::Names(i));
        if (!suppress)
            GSys->Suppress.Empty();
        return;
    }
    set(FName::Names(name.Index));
    if (suppress)
        GSys->Suppress.AddUniqueItem(name);
    else
        for (INT i = 0; i < GSys->Suppress.Num(); i++)
            if (GSys->Suppress(i) == name)
                GSys->Suppress.Remove(i--);
}

static UBOOL WaitForGarbageAndRendering()
{
    UObject::FlushAsyncLoading();
    UObject::CollectGarbage(RF_Native, 1);
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence, 0);
    return 1;
}

static void ExecMem(const TCHAR* cmd, FOutputDevice& out)
{
    const FString word = ParseToken(&cmd, 0);
    const UBOOL showStack = !appStricmp(*word, TEXT("STAT")) || !appStricmp(*word, TEXT("DETAILED"));
    WaitForGarbageAndRendering();
    if (showStack) {
        INT unused = 0, used = 0;
        for (FTaggedMemory* chunk = GUnusedChunks; chunk; chunk = chunk->Next)
            unused += chunk->DataSize;
        for (FTaggedMemory* chunk = GMem.TopChunk; chunk; chunk = chunk->Next)
            used += chunk == GMem.TopChunk ? static_cast<INT>(GMem.Top - chunk->GetData()) : chunk->DataSize;
        out.Logf(TEXT("GMem allocation size [used/ unused] = [%i / %i] KByte"), Kilobytes(used), Kilobytes(unused));
    }
    DWORD virtualBytes = 0, physicalBytes = 0;
    GMalloc->GetAllocationInfo(virtualBytes, physicalBytes);
    out.Logf(TEXT("Virtual  memory allocation size: %6.2f MByte (%i Bytes)"), virtualBytes / 1048576.f, virtualBytes);
    out.Logf(TEXT("Physical memory allocation size: %6.2f MByte (%i Bytes)"), physicalBytes / 1048576.f, physicalBytes);
}

static void ExecGet(const TCHAR* cmd, FOutputDevice& out)
{
    TCHAR className[256];
    UClass* c = nullptr;
    if (ParseToken(&cmd, className, 256, 1))
        c = static_cast<UClass*>(UObject::StaticFindObject(UClass::StaticClass(), ANY_PACKAGE, className));
    if (!c) {
        out.Logf(NAME_ExecWarning, TEXT("Unrecognized class %s"), className);
        return;
    }
    TCHAR propertyName[256];
    UProperty* property = nullptr;
    if (ParseToken(&cmd, propertyName, 256, 1))
        property = c->FindField<UProperty, CLASS_IsAUProperty>(propertyName);
    if (!property) {
        out.Logf(NAME_ExecWarning, TEXT("Unrecognized property %s"), propertyName);
        return;
    }
    FString text;
    if (c->ClassDefaultObject && c->GetPropertiesSize())
        property->ExportElement(0, text, BytesOf(c->GetDefaultObject()), BytesOf(c->GetDefaultObject()), c, PPF_Localized);
    out.Log(*text);
}

static void ExecGetAll(const TCHAR* cmd, FOutputDevice& out)
{
    TCHAR className[256];
    UClass* c = nullptr;
    if (ParseToken(&cmd, className, 256, 1))
        c = static_cast<UClass*>(UObject::StaticFindObject(UClass::StaticClass(), ANY_PACKAGE, className));
    if (!c) {
        out.Logf(NAME_ExecWarning, TEXT("Unrecognized class %s"), className);
        return;
    }
    TCHAR propertyName[256];
    UProperty* property = nullptr;
    if (ParseToken(&cmd, propertyName, 256, 1))
        property = c->FindField<UProperty, CLASS_IsAUProperty>(propertyName);
    if (!property) {
        out.Logf(NAME_ExecWarning, TEXT("Unrecognized property %s"), propertyName);
        return;
    }
    UObject* outer = nullptr;
    ParseObject(cmd, TEXT("OUTER="), outer, nullptr);
    const UBOOL showDefaults = ParseCommand(&cmd, TEXT("SHOWDEFAULTS"));
    const UBOOL showPendingKills = ParseCommand(&cmd, TEXT("SHOWPENDINGKILLS"));
    const FString name = property->GetName();
    INT count = 0;
    for (FObjectIterator it; it; ++it) {
        UObject* const object = *it;
        if ((outer && !IsInside(object, outer)) || (!showDefaults && IsTemplate(object, RF_ClassDefaultObject))
            || (!showPendingKills && object->IsPendingKill()) || !object->IsA(c))
            continue;
        UArrayProperty* const array = Cast<UArrayProperty>(property);
        if (property->ArrayDim > 1 || array) {
            out.Logf(TEXT("%i) %s.%s ="), count++, *UObject::GetFullName(object), *name);
            const BYTE* values = BytesOf(object) + property->Offset;
            INT num = property->ArrayDim;
            UProperty* element = property;
            if (num == 1) {
                const FArray& list = *reinterpret_cast<const FArray*>(values);
                values = static_cast<const BYTE*>(list.Data);
                num = list.ArrayNum;
                element = array->Inner;
            }
            for (INT i = 0; i < num; i++) {
                FString text;
                element->ExportTextItem(text, values + i * element->ElementSize, nullptr, object, PPF_Localized);
                out.Logf(TEXT("\t%i: %s"), i, *text);
            }
            continue;
        }
        FString text;
        for (INT i = 0; i < property->ArrayDim; i++)
            property->ExportElement(i, text, BytesOf(object), BytesOf(object), object, PPF_Localized);
        out.Logf(TEXT("%i) %s.%s = %s"), count++, *UObject::GetFullName(object), *name, *text);
    }
}

static void ExecGetAllState(const TCHAR* cmd, FOutputDevice& out)
{
    TCHAR className[256];
    UClass* c = nullptr;
    if (ParseToken(&cmd, className, 256, 1))
        c = static_cast<UClass*>(UObject::StaticFindObject(UClass::StaticClass(), ANY_PACKAGE, className));
    if (!c) {
        out.Logf(NAME_ExecWarning, TEXT("Unrecognized class %s"), className);
        return;
    }
    const UBOOL showPendingKills = ParseCommand(&cmd, TEXT("SHOWPENDINGKILLS"));
    // objects that are still being loaded are only seen from the loading code
    const QWORD hidden = RF_ClassDefaultObject | RF_Unreachable | (GIsAsyncLoading ? 0 : RF_AsyncLoading);
    INT count = 0;
    for (FObjectIterator it; it; ++it) {
        UObject* const object = *it;
        if (object->HasAnyFlags(hidden) || (!showPendingKills && object->IsPendingKill()) || !object->IsA(c))
            continue;
        const UState* const state = object->StateFrame ? object->StateFrame->StateNode : nullptr;
        out.Logf(TEXT("%i) %s is in state %s"), count++, *UObject::GetFullName(object), *NameOf(state));
    }
}

// HASHOUTER and HASHOBJ: how full the slots of a hash are, and the first objects of the fullest one
static void ShowHash(FOutputDevice& out, UObject* const (&slots)[UObject::ObjectHashBins], UObject* UObject::*next)
{
    INT used = 0, collisions = 0, best = 0, worst = 0, worstSlot = 0;
    for (INT slot = 0; slot < UObject::ObjectHashBins; slot++) {
        const UObject* object = slots[slot];
        if (!object)
            continue;
        used++;
        INT count = 0;
        while ((object = object->*next))
            count++;
        collisions += count;
        if (count > worst)
            worstSlot = slot;
        worst = std::max(worst, count);
        best = std::min(best, count);
        out.Logf(TEXT("\tSlot %d has %d collisions\n"), slot, count);
    }
    out.Logf(TEXT("Slots in use %d"), used);
    out.Logf(TEXT("Collision Stats: Best Case (%d), Average Case (%d), Worst Case (%d)"), best,
        static_cast<INT>(std::floor(collisions / static_cast<FLOAT>(UObject::ObjectHashBins))), worst);
    INT shown = 0;
    for (const UObject* object = slots[worstSlot]; object && shown < 30; object = object->*next, shown++)
        out.Logf(TEXT("Object is %s (%s)"), *object->GetName(), *UObject::GetFullName(object));
}

static void ExecObjDependencies(const TCHAR* cmd, FOutputDevice& out)
{
    TCHAR name[1024];
    UObject* package = nullptr;
    if (!Parse(cmd, TEXT("PACKAGE="), name, 1024) || !FindNamedObject(UPackage::StaticClass(), package, nullptr, name))
        return;
    TArray<UObject*> exclude;
    for (INT i = 0; i < 16; i++) {
        TCHAR excluded[128];
        if (Parse(cmd, *Printf(TEXT("EXCLUDE%i="), i), excluded, 128))
            exclude.AddItem(UObject::CreatePackage(nullptr, *FName(excluded).ToString()));
    }
    out.Logf(TEXT("Dependencies of %s:"), *package->GetPathName());
    UBOOL recurse = 0;
    ParseUBOOL(cmd, TEXT("RECURSE"), recurse);
    for (FObjectIterator it; it; ++it) {
        if (!IsInside(*it, package))
            continue;
        if (it->Outer == package) {
            FShowPackageReferences(out, package, *it, exclude);
            continue;
        }
        if (!recurse)
            continue;
        // the object below the nearest package
        UObject* object = *it;
        UObject* outer = object->Outer;
        while (outer && object->Class != UPackage::StaticClass() && outer->Class != UPackage::StaticClass()) {
            object = outer;
            outer = outer->Outer;
        }
        if (outer && object->Class != UPackage::StaticClass() && outer != package)
            FShowPackageReferences(out, outer, object, exclude);
    }
}

static void ExecObjLinkers(FOutputDevice& out)
{
    out.Logf(TEXT("Linkers:"));
    for (INT i = 0; i < UObject::GObjLoaders.Num(); i++) {
        ULinkerLoad* const linker = UObject::GObjLoaders(i);
        INT nameSize = 0;
        for (INT j = 0; j < linker->NameMap.Num(); j++)
            if (linker->NameMap(j) != NAME_None)
                nameSize += (linker->NameMap(j).ToString().Len() + 9) * 2; // an entry of the name table
        // the sizes are those of the console's structs
        out.Logf(TEXT("%s (%s): Names=%i (%iK/%iK) Imports=%i (%iK) Exports=%i (%iK) Gen=%i Bulk=%i"), *linker->Filename,
            *UObject::GetFullName(linker->LinkerRoot), linker->NameMap.Num(), linker->NameMap.Num() * 8 / 1024, Kilobytes(nameSize),
            linker->ImportMap.Num(), linker->ImportMap.Num() * 40 / 1024, linker->ExportMap.Num(), linker->ExportMap.Num() * 100 / 1024,
            linker->Summary.Generations.Num(), linker->GetNumBulkDataLoaders());
    }
}

// whether a list of names has the category of a property or the class it is in
static UBOOL MatchesProperty(const TArray<FString>& names, const UProperty* property)
{
    for (INT i = 0; i < names.Num(); i++) {
        if (property->Category != NAME_None && names(i) == property->Category.ToString())
            return 1;
        if (!appStricmp(*names(i), *NameOf(const_cast<UProperty*>(property)->GetOwnerClass())))
            return 1;
    }
    return 0;
}

static void ExecObjDump(const TCHAR* cmd, const TCHAR* whole, FOutputDevice& out)
{
    TCHAR name[1024];
    UClass* c = nullptr;
    UObject* object = nullptr;
    if (!ParseObject(cmd, TEXT("CLASS="), c, ANY_PACKAGE) || !Parse(cmd, TEXT("NAME="), name, 1024)
        || !FindNamedObject(c, object, ANY_PACKAGE, name) || !object)
        if (ParseToken(&cmd, name, 128, 1))
            object = UObject::StaticFindObject(UObject::StaticClass(), ANY_PACKAGE, name);
    if (!object) {
        out.Logf(NAME_ExecWarning, TEXT("No objects found using command '%s'"), whole);
        return;
    }
    if (UClass* asClass = Cast<UClass>(object))
        object = asClass->GetDefaultObject();

    out.Logf(TEXT(""));
    FString value;
    const UBOOL recurse = Parse(cmd, TEXT("RECURSE=TRUE"), value);
    out.Logf(TEXT("*** Property dump for object %s'%s' ***"), recurse ? TEXT("(Recursive) ") : TEXT(""), *UObject::GetFullName(object));
    if (recurse) {
        ExportProperties(out, object->Class, BytesOf(object), object->ObjectArchetype->Class, BytesOf(object->ObjectArchetype), object,
            PPF_Localized);
        return;
    }

    TArray<FString> hidden, shown;
    if (Parse(cmd, TEXT("HIDE="), value))
        ParseIntoArray(value, hidden, TEXT(","), 1);
    else if (Parse(cmd, TEXT("SHOW="), value))
        ParseIntoArray(value, shown, TEXT(","), 1);
    const BYTE* const data = BytesOf(object);
    for (FPropertyIterator it(object->Class); it; ++it) {
        if (hidden.Num() ? MatchesProperty(hidden, *it) : shown.Num() && !MatchesProperty(shown, *it))
            continue;
        const FString propertyName = it->GetName();
        if (it->ArrayDim > 1) {
            for (INT i = 0; i < it->ArrayDim; i++) {
                FString text;
                it->ExportElement(i, text, data, data, object, PPF_Localized);
                out.Logf(TEXT("  %s[%i]=%s"), *propertyName, i, *text);
            }
        } else if (UArrayProperty* array = Cast<UArrayProperty>(*it)) {
            const FArray& values = *reinterpret_cast<const FArray*>(data + array->Offset);
            for (INT i = 0; i < values.ArrayNum; i++) {
                const BYTE* const element = static_cast<const BYTE*>(values.Data) + i * array->Inner->ElementSize;
                FString text;
                array->Inner->ExportTextItem(text, element, element, object, PPF_Localized);
                out.Logf(TEXT("  %s(%i)=%s"), *propertyName, i, *text);
            }
        } else {
            FString text;
            it->ExportElement(0, text, data, data, object, PPF_Localized);
            out.Logf(TEXT("  %s=%s"), *propertyName, *text);
        }
    }
}

static void ExecObjNet(const TCHAR* cmd, FOutputDevice& out)
{
    TCHAR name[1024];
    if (!ParseToken(&cmd, name, 1024, 1)) {
        out.Logf(NAME_ExecWarning, TEXT("OBJ NET: missing package name"));
        return;
    }
    UPackage* const package = static_cast<UPackage*>(UObject::StaticFindObject(UPackage::StaticClass(), nullptr, name, 1));
    if (!package) {
        out.Logf(NAME_ExecWarning, TEXT("OBJ NET: failed to find package '%s'"), name);
        return;
    }
    const INT total = package->GenerationNetObjectCount(package->GenerationNetObjectCount.Num() - 1);
    out.Logf(TEXT("Package '%s' has %i total net objects (%i loaded)"), name, total, package->CurrentNumNetObjects);
    for (INT i = 0; i < total && i < package->NetObjects.Num(); i++) {
        const UObject* const object = package->NetObjects(i);
        if (object && !object->HasAnyFlags(RF_AsyncLoading))
            out.Logf(TEXT(" - %i: %s"), i, *UObject::GetFullName(object));
    }
}

struct FListedObject {
    UObject* Object;
    DWORD NumBytes, MaxBytes, ResourceBytes;
};
struct FListedClass {
    UClass* Class;
    INT Count;
    DWORD NumBytes, MaxBytes, ResourceBytes;
};

// 822af030
static INT CompareListedObjects(const FListedObject& a, const FListedObject& b)
{
    if (SortByName)
        return appStricmp(*a.Object->GetPathName(), *b.Object->GetPathName());
    return static_cast<INT>(b.MaxBytes - a.MaxBytes);
}

// 822af118
static INT CompareListedClasses(const FListedClass& a, const FListedClass& b)
{
    if (SortByName)
        return appStricmp(*NameOf(a.Class), *NameOf(b.Class));
    if (SortByCount)
        return b.Count - a.Count;
    return static_cast<INT>(b.MaxBytes - a.MaxBytes);
}

// the class that is depth levels below Object on the way to c, or c itself
static UClass* ClassAtDepth(UClass* c, INT depth)
{
    if (depth == -1)
        return c;
    UClass* ahead = c;
    for (INT i = 0; i < depth && ahead != UObject::StaticClass(); i++)
        ahead = static_cast<UClass*>(ahead->SuperField);
    while (ahead != UObject::StaticClass()) {
        ahead = static_cast<UClass*>(ahead->SuperField);
        c = static_cast<UClass*>(c->SuperField);
    }
    return c;
}

static void ExecObjList(const TCHAR* cmd, FOutputDevice& out)
{
    out.Log(TEXT("Objects:"));
    out.Log(TEXT(""));
    UClass* type = nullptr;
    UClass* metaClass = nullptr;
    UObject* outer = nullptr;
    UObject* inside = nullptr;
    ParseObject(cmd, TEXT("CLASS="), type, ANY_PACKAGE);
    ParseObject(cmd, TEXT("PACKAGE="), outer, nullptr);
    if (!outer)
        ParseObject(cmd, TEXT("OUTER="), outer, ANY_PACKAGE);
    TCHAR name[1024];
    if (Parse(cmd, TEXT("INSIDE="), name, 1024))
        FindNamedObject(UPackage::StaticClass(), inside, nullptr, name);
    INT depth = -1;
    Parse(cmd, TEXT("DEPTH="), depth);

    // nothing is listed when one of the names was not found
    UBOOL valid = type || !appStrfind(cmd, TEXT("CLASS="));
    if (valid) {
        if (type == UClass::StaticClass())
            ParseObject(cmd, TEXT("TYPE="), metaClass, ANY_PACKAGE);
        valid = metaClass || !appStrfind(cmd, TEXT("TYPE="));
    }
    valid = valid && (outer || (!appStrfind(cmd, TEXT("PACKAGE=")) && !appStrfind(cmd, TEXT("OUTER="))));
    valid = valid && (inside || !appStrfind(cmd, TEXT("INSIDE=")));

    TArray<FListedObject> objects;
    TArray<FListedClass> classes;
    INT totalCount = 0;
    DWORD totalNum = 0, totalMax = 0, totalResource = 0;
    if (valid) {
        const UBOOL onlyCollected = ParseParam(cmd, TEXT("GCONLY"));
        for (FObjectIterator it; it; ++it) {
            UObject* const object = *it;
            if ((type && !object->IsA(type)) || (outer && object->Outer != outer) || (inside && !IsInside(object, inside))
                || object->HasAnyFlags(RF_ClassDefaultObject) || (onlyCollected && object->HasAnyFlags(RF_DisregardForGC)))
                continue;
            if (metaClass)
                if (UClass* asClass = Cast<UClass>(object); asClass && !asClass->IsChildOf(metaClass))
                    continue;
            const FArchiveCountMem size(object);
            const DWORD resource = object->GetResourceSize();
            UClass* const c = ClassAtDepth(object->Class, depth);
            INT i = 0;
            while (i < classes.Num() && classes(i).Class != c)
                i++;
            if (i == classes.Num())
                classes.AddItem(FListedClass{c, 0, 0, 0, 0});
            if (type || outer || inside)
                objects.AddItem(FListedObject{object, size.GetNum(), size.GetMax(), resource});
            FListedClass& listed = classes(i);
            listed.Count++;
            listed.NumBytes += size.GetNum();
            listed.MaxBytes += size.GetMax();
            listed.ResourceBytes += resource;
            totalCount++;
            totalNum += size.GetNum();
            totalMax += size.GetMax();
            totalResource += resource;
        }
    }

    SortByName = ParseParam(cmd, TEXT("ALPHASORT"));
    SortByCount = ParseParam(cmd, TEXT("COUNTSORT"));
    if (objects.Num()) {
        Sort(objects.GetData(), objects.Num(), CompareListedObjects);
        out.Logf(TEXT("%60s % 10s % 10s % 10s"), TEXT("Object"), TEXT("NumBytes"), TEXT("MaxBytes"), TEXT("ResKBytes"));
        for (INT i = 0; i < objects.Num(); i++)
            out.Logf(TEXT("%60s % 10i % 10i % 10i"), *UObject::GetFullName(objects(i).Object), objects(i).NumBytes, objects(i).MaxBytes,
                Kilobytes(objects(i).Object->GetResourceSize()));
        out.Log(TEXT(""));
    }
    if (classes.Num()) {
        Sort(classes.GetData(), classes.Num(), CompareListedClasses);
        out.Logf(TEXT(" %60s % 6s % 10s % 10s % 10s"), TEXT("Class"), TEXT("Count"), TEXT("NumBytes"), TEXT("MaxBytes"), TEXT("ResBytes"));
        for (INT i = 0; i < classes.Num(); i++)
            out.Logf(TEXT(" %60s % 6i % 10iK % 10iK % 10iK"), *NameOf(classes(i).Class), classes(i).Count, classes(i).NumBytes / 1024,
                classes(i).MaxBytes / 1024, classes(i).ResourceBytes / 1024);
        out.Log(TEXT(""));
    }
    constexpr DOUBLE megabyte = 1024.0 * 1024.0;
    out.Logf(TEXT("%i Objects (%.3fM / %.3fM / %.3fM)"), totalCount, totalNum / megabyte, totalMax / megabyte, totalResource / megabyte);
}

static UBOOL ExecObj(const TCHAR* cmd, const TCHAR* whole, FOutputDevice& out)
{
    if (ParseCommand(&cmd, TEXT("GARBAGE")) || ParseCommand(&cmd, TEXT("GC"))) {
        UObject::CollectGarbage(RF_Native, 1);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("MARK"))) {
        for (FObjectIterator it; it; ++it)
            it->ObjectFlags |= RF_Marked;
        return 1;
    }
    // the final build has nothing behind this one and BULK
    if (ParseCommand(&cmd, TEXT("MARKCHECK")))
        return 1;
    if (ParseCommand(&cmd, TEXT("REFS"))) {
        UClass* c = nullptr;
        UObject* object = nullptr;
        TCHAR name[1024];
        if (ParseObject(cmd, TEXT("CLASS="), c, ANY_PACKAGE) && Parse(cmd, TEXT("NAME="), name, 1024)
            && FindNamedObject(c, object, ANY_PACKAGE, name)) {
            FStringOutputDevice text;
            ShowReferences(object, text);
            TArray<FString> lines;
            ParseIntoArray(text.Text, lines, TEXT("\r\n"), 0);
            for (INT i = 0; i < lines.Num(); i++)
                out.Log(*lines(i));
        }
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("HASH"))) {
        FName::DisplayHash(out);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("HASHOUTER"))) {
        ShowHash(out, UObject::GObjHashOuter, &UObject::HashOuterNext);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("HASHOBJ"))) {
        ShowHash(out, UObject::GObjHash, &UObject::HashNext);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("CLASSES"))) {
        ShowClasses(UObject::StaticClass(), out, 0);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("DEPENDENCIES"))) {
        ExecObjDependencies(cmd, out);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("BULK")))
        return 1;
    if (ParseCommand(&cmd, TEXT("LIST"))) {
        ExecObjList(cmd, out);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("LINKERS"))) {
        ExecObjLinkers(out);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("FLAGS"))) {
        TCHAR name[128];
        if (ParseToken(&cmd, name, 128, 1))
            if (UObject* object = UObject::StaticFindObject(UObject::StaticClass(), ANY_PACKAGE, name)) {
                ShowObjectFlags(object, out);
                ShowPropertyFlags(object->Class, BytesOf(object), out);
            }
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("COMPONENTS"))) {
        FString name;
        if (!ParseToken(&cmd, name, 1))
            out.Logf(TEXT("Syntax: OBJ COMPONENTS <Name Of Object>"));
        else if (UObject* object = UObject::StaticFindObject(UObject::StaticClass(), ANY_PACKAGE, *name)) {
            out.Log(TEXT(""));
            DumpComponents(object);
            out.Log(TEXT(""));
        } else
            out.Logf(TEXT("No objects found named '%s'"), *name);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("DUMP"))) {
        ExecObjDump(cmd, whole, out);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("NET"))) {
        ExecObjNet(cmd, out);
        return 1;
    }
    return 0;
}

// 822b0050
UBOOL UObject::StaticExec(const TCHAR* cmd, FOutputDevice& out)
{
    const TCHAR* const whole = cmd;
    if (ParseCommand(&cmd, TEXT("MEM"))) {
        ExecMem(cmd, out);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("SetTrackingBaseline")))
        return WaitForGarbageAndRendering();
    // the final build has nothing behind these. the search for wrong components runs there, but tells nobody.
    if (ParseCommand(&cmd, TEXT("DUMPBACKTRACES")) || ParseCommand(&cmd, TEXT("DUMPNATIVES")))
        return 1;
    if (ParseCommand(&cmd, TEXT("GET"))) {
        ExecGet(cmd, out);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("GETALL"))) {
        ExecGetAll(cmd, out);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("GETALLSTATE"))) {
        ExecGetAllState(cmd, out);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("SET"))) {
        PerformSetCommand(cmd, out, 1);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("SETNOPEC"))) {
        PerformSetCommand(cmd, out, 0);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("VERIFYCOMPONENTS")))
        return 1;
    if (ParseCommand(&cmd, TEXT("OBJ")))
        return ExecObj(cmd, whole, out);
    if (ParseCommand(&cmd, TEXT("PROFILESCRIPT")))
        return ExecProfileScript(cmd);
    if (ParseCommand(&cmd, TEXT("SUPPRESS"))) {
        SuppressLog(FName(*ParseToken(&cmd, 0)), 1);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("UNSUPPRESS"))) {
        SuppressLog(FName(*ParseToken(&cmd, 0)), 0);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("STRUCTPERFDATA"))) {
        out.Logf(NAME_PerfEvent, TEXT("Serialization performance tracking not enabled - #define TRACK_SERIALIZATION_PERFORMANCE or LOOKING_FOR_PERF_ISSUES to 1 to enable"));
        return 1;
    }
    return 0;
}

// passes over blanks, and over a comment that starts with a semicolon
static void SkipToNextWord(const TCHAR*& text)
{
    const auto isLineEnd = [](TCHAR c) { return c == TEXT('\r') || c == TEXT('\n'); };
    for (;;) {
        while (*text == TEXT(' ') || *text == TEXT('\t') || isLineEnd(*text))
            text++;
        if (*text != TEXT(';'))
            return;
        while (*text && !isLineEnd(*text))
            text++;
    }
}

// 822aa4e0
UBOOL UObject::ScriptConsoleExec(const TCHAR* cmd, FOutputDevice& ar, UObject* executor)
{
    constexpr INT MaxName = 128;
    constexpr DWORD FUNC_Exec = 0x200;
    TCHAR word[MaxName];
    if (!ParseToken(&cmd, word, MaxName, 1))
        return 0;
    const FName name(word, FNAME_Find);
    UFunction* const function = name == NAME_None ? nullptr : FindFunctionChecked(name);
    if (!function || !(function->FunctionFlags & FUNC_Exec))
        return 0;

    TArray<BYTE> parms;
    parms.AddZeroed(function->PropertiesSize);
    const auto isInput = [](const UProperty* p) { return (p->PropertyFlags & (CPF_Parm | CPF_ReturnParm)) == CPF_Parm; };
    UBOOL isComplete = 1;
    INT index = 0;
    for (FPropertyIterator it(function); it && isInput(*it); ++it, index++) {
        BYTE* const value = parms.GetData() + it->Offset;
        // a first parameter that takes the caller does not come from the text
        const UObjectProperty* const object = !index && executor ? Cast<UObjectProperty>(*it) : nullptr;
        if (object && executor->IsA(object->PropertyClass)) {
            *reinterpret_cast<UObject**>(value) = executor;
            continue;
        }
        SkipToNextWord(cmd);
        FString text;
        // what is left out keeps its zero
        if (!ParseToken(&cmd, text, 0))
            continue;
        const TCHAR* const rest = it->ImportText(*text, value, PPF_Localized, nullptr);
        if (rest && rest != *text)
            continue;
        if (!(it->PropertyFlags & CPF_OptionalParm)) {
            ar.Logf(*LocalizeError(TEXT("BadProperty"), TEXT("Core")), *name.ToString(), *it->GetName());
            isComplete = 0;
        }
        break;
    }
    if (isComplete)
        ProcessEvent(function, parms.GetData());
    for (FPropertyIterator it(function); it && isInput(*it); ++it)
        it->DestroyValue(parms.GetData() + it->Offset);
    return 1;
}
