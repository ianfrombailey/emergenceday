#include "FxObject.h"

#include "FxArchive.h"

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_CLASS_BASE(FxObject, 0, nullptr, FxObject::ConstructObject)
FxObject* FxObject::ConstructObject() { return FxNew<FxObject>(); }
FX_IMPLEMENT_CLASS(FxRefObject, 0, FxObject)
FX_IMPLEMENT_CLASS(FxRefString, 0, FxRefObject)

// 82bd255c: the class descriptions made so far
static FxArray<FxClass*>* GFxClassList;

// 82bca550: every name's string, in a node a name points at
static FxList<FxRefString*>* GFxNameList;
// 82bca558: those nodes, in buckets by the string's hash
static FxList<FxRefString**> GFxNameTable[0x1000];
// 82bca350 and 82bca554: the last name set and its length
static char GFxNameBuffer[0x200 + 1];
static u32 GFxNameLength;

FxName FxName::NullName(nullptr);
FxName FxName::Default(nullptr);
FxName FxName::NewActor(nullptr);

// inlined: the djb2 hash of a string, as a bucket
static u32 HashName(const char* str, u32 length)
{
    u32 hash = 5381;
    for (u32 i = 0; i < length; i++)
        hash = hash * 33 + static_cast<s32>(static_cast<signed char>(str[i]));
    return hash & 0xfff;
}

// 828e6e08: a counted string destroyed and freed, the pointer cleared
static void DeleteRefString(FxRefString*& string)
{
    if (string)
        string->~FxRefString();
    FxFree(string, sizeof(FxRefString));
    string = nullptr;
}

FxName::FxName() : Name(NullName.Name)
{
    if (Name)
        (*Name)->References++;
}

FxName::FxName(const FxName& other) : Name(other.Name)
{
    if (Name)
        (*Name)->References++;
}

FxName::FxName(const char* name) : Name(nullptr) { SetName(name); }

void FxName::Release()
{
    if (!Name)
        return;
    FxRefString* string = *Name;
    if (string && string->References == 1) {
        u32 length = string->Value.GetLength();
        const char* str = string->Value.GetData();
        GFxNameTable[HashName(str, length)].Remove(Name);
        GFxNameList->Remove(string);
        Name = nullptr;
    }
    if (--string->References == 0) {
        delete string;
    }
}

FxName::~FxName()
{
    if (GFxNameList)
        Release();
}

FxName& FxName::operator=(const char* name)
{
    Release();
    SetName(name);
    return *this;
}

FxName& FxName::operator=(const FxName& other)
{
    if (this != &other) {
        Release();
        Name = other.Name;
        if (Name)
            (*Name)->References++;
    }
    return *this;
}

const FxString& FxName::GetAsString() const
{
    if (!Name)
        Name = NullName.Name;
    return (*Name)->Value;
}

const char* FxName::GetAsCstr() const { return GetAsString().GetData(); }

FxRefString* FxName::GetRef() const
{
    if (!Name)
        Name = NullName.Name;
    return *Name;
}

bool FxName::operator==(const FxName& other) const { return GetRef() == other.GetRef(); }

void FxName::SetName(const char* name)
{
    u32 length = 0;
    for (; name[length]; length++) {
        char c = name[length];
        if (c == '|' || c == ' ')
            c = '_';
        else if (c == '"')
            c = '\'';
        GFxNameBuffer[length] = c;
        if (length + 1 >= 0x200) {
            length = GFxNameLength; // a name that fills the buffer is cut at the last one's length, as the binary does
            break;
        }
    }
    GFxNameLength = length;
    GFxNameBuffer[length] = 0;
    FxList<FxRefString**>& bucket = GFxNameTable[HashName(GFxNameBuffer, length)];
    FxRefString** found = nullptr;
    for (FxList<FxRefString**>::Node* node = bucket.Begin(); node != bucket.End(); node = node->Next) {
        if (node->Value && *node->Value && (*node->Value)->Value == GFxNameBuffer) {
            found = node->Value;
            break;
        }
    }
    if (!found) {
        FxList<FxRefString*>::Node* end = GFxNameList->End();
        found = &GFxNameList->Insert(FxNew<FxRefString>(GFxNameBuffer), end)->Value;
        Name = found;
        bucket.PushBack(found);
    } else {
        Name = found;
    }
    (*Name)->References++;
}

void FxName::Startup()
{
    if (GFxNameList)
        return;
    GFxNameList = FxNew<FxList<FxRefString*>>();
    GFxNameBuffer[0] = 0;
    NullName = "";
    Default = "Default";
    NewActor = "NewActor";
}

void FxName::Shutdown()
{
    for (FxList<FxRefString**>& bucket : GFxNameTable)
        bucket.Clear();
    FxList<FxRefString*>::Node* end = GFxNameList->End();
    for (FxList<FxRefString*>::Node* node = GFxNameList->Begin(); node != end; node = node->Next) {
        if (!node->Value)
            continue;
        FxRefString* string = node->Value;
        DeleteRefString(node->Value);
        // the other nodes sharing the string are cleared
        for (;;) {
            FxList<FxRefString*>::Node* same = GFxNameList->Find(string);
            if (same == end)
                break;
            same->Value = nullptr;
        }
    }
    FxDeleteContainer(GFxNameList);
    NullName.Name = nullptr;
    Default.Name = nullptr;
    NewActor.Name = nullptr;
}

FxClass::FxClass(const char* name, u16 version, const FxClass* base, u32 size, CreateFn create)
    : Name(name), Version(version), Base(base), NumChildren(0), Size(size), Create(create)
{
    FindClassDesc(FxName(name)); // the result is not used
    if (Base)
        const_cast<FxClass*>(Base)->NumChildren++;
    GFxClassList->PushBack(this);
}

bool FxClass::IsKindOf(const FxClass* other) const
{
    for (const FxClass* desc = this; desc; desc = desc->Base) {
        if (desc == other)
            return true;
    }
    return false;
}

const FxClass* FxClass::FindClassDesc(const FxName& name)
{
    if (!GFxClassList)
        return nullptr;
    for (u32 i = 0; i < GFxClassList->Size; i++) {
        if ((*GFxClassList)[i]->Name == name)
            return (*GFxClassList)[i];
    }
    return nullptr;
}

void FxClass::Startup()
{
    if (GFxClassList)
        return;
    GFxClassList = FxNew<FxArray<FxClass*>>();
    GFxClassList->Reserve(0x40);
}

// 828e8138: a class description destroyed and freed
static void DeleteClassDesc(FxClass*& desc)
{
    if (desc)
        desc->~FxClass();
    FxFree(desc, sizeof(FxClass));
    desc = nullptr;
}

void FxClass::Shutdown()
{
    if (!GFxClassList)
        return;
    for (u32 i = 0; i < GFxClassList->Size; i++)
        DeleteClassDesc((*GFxClassList)[i]);
    GFxClassList->Clear();
    FxDeleteContainer(GFxClassList);
}

void FxObject::Serialize(FxArchive& archive)
{
    u16 version = StaticClass()->GetCurrentVersion();
    archive << version;
}

} // namespace Face
} // namespace OC3Ent
