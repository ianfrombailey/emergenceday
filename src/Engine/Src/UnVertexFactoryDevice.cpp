// layouts of vertices and bound shaders for the device, each made once and then found again.
#include <cstdlib>
#include "UnVertexFactory.h"
#include "UnMap.h"

#include <algorithm>
#include <cstring>
#include <iterator>

// the formats of the console's vertex fetch, by EVertexElementType
static constexpr DWORD DeviceTypes[] = {0, 0x2c83a4, 0x2c23a5, 0x2a23b9, 0x1a23a6, 0x1a2286, 0x1a2286, 0x1a2086, 0x182886, 0x2c2359, 0x2c235f};
// and by EVertexElementUsage
static constexpr BYTE DeviceUsages[] = {0, 5, 1, 2, 3, 6, 7, 10};

// 825a3828
FVertexDeclarationKey::FVertexDeclarationKey(const FVertexElementList& elements)
{
    for (INT i = 0; i < elements.Num; i++) {
        const FVertexElement& element = elements.Elements[i];
        Elements[Num++] = {element.StreamIndex, element.Offset, DeviceTypes[element.Type], 0, DeviceUsages[element.Usage], element.UsageIndex, 0};
    }
    // 825a4008
    std::sort(Elements, Elements + elements.Num, [](const FDeviceVertexElement& a, const FDeviceVertexElement& b) {
        return a.Stream != b.Stream ? a.Stream < b.Stream : a.Offset < b.Offset;
    });
    Elements[Num++] = {0xff, 0, ~0u, 0, 0, 0, 0};
    Hash = MemCrc(Elements, Num * sizeof(FDeviceVertexElement));
}
// 825a3ac0
bool FVertexDeclarationKey::operator==(const FVertexDeclarationKey& other) const
{
    return Num == other.Num && !std::memcmp(Elements, other.Elements, Num * sizeof(FDeviceVertexElement));
}

static TMap<FVertexDeclarationKey, FVertexDeclarationRHIRef>& VertexDeclarationCache() // 82bc1c70
{
    static TMap<FVertexDeclarationKey, FVertexDeclarationRHIRef> cache;
    return cache;
}
// 825a3b28
static FRHIVertexDeclaration* FindOrCreateDeclaration(const FVertexDeclarationKey& key)
{
    if (const FVertexDeclarationRHIRef* found = VertexDeclarationCache().Find(key))
        return found->Reference;
    return VertexDeclarationCache().Set(key, new FRHIVertexDeclaration(key)).Reference;
}
// 825a3c10
FVertexDeclarationRHIRef RHICreateVertexDeclaration(const FVertexElement* elements, INT count)
{
    FVertexElementList list;
    for (INT i = 0; i < count; i++)
        list.Add(elements[i]);
    return FindOrCreateDeclaration(FVertexDeclarationKey(list));
}

struct FBoundShaderStateKey {
    FRHIVertexDeclaration* Declaration;   // 0x00
    FRHIVertexShader* VertexShader;       // 0x04
    FRHIPixelShader* PixelShader;         // 0x08
    BYTE Strides[MaxVertexElementCount];  // 0x0c

    // 825a46b8
    bool operator==(const FBoundShaderStateKey& other) const
    {
        return Declaration == other.Declaration && VertexShader == other.VertexShader && PixelShader == other.PixelShader
            && !std::memcmp(Strides, other.Strides, sizeof(Strides));
    }
};
// 82493f08
static DWORD HashPointer(const void* pointer) { return static_cast<DWORD>(reinterpret_cast<size_t>(pointer)); }
// 825a4728
static DWORD GetTypeHash(const FBoundShaderStateKey& key)
{
    DWORD hash = MemCrc(key.Strides, sizeof(key.Strides));
    hash = HashCombine(HashPointer(key.PixelShader), hash);
    hash = HashCombine(HashPointer(key.VertexShader), hash);
    return HashCombine(HashPointer(key.Declaration), hash);
}

static INT GNumUnusedBoundShaderStates; // 82bc1ca4
constexpr INT MaxUnusedBoundShaderStates = 200;
static TMap<FBoundShaderStateKey, FRHIBoundShaderState*>& BoundShaderStateCache() // 82bc1c84
{
    static TMap<FBoundShaderStateKey, FRHIBoundShaderState*> cache;
    return cache;
}
// port: the states found last, by their shaders and declaration. each draw of a moving thing asks for one, and the map's hash goes over
// all strides byte by byte
struct FRecentBoundState {
    FBoundShaderStateKey Key;
    FRHIBoundShaderState* State;
};
static FRecentBoundState GRecentBoundStates[256];
static FRecentBoundState& GetRecentBoundState(const FBoundShaderStateKey& key)
{
    const size_t mixed = reinterpret_cast<size_t>(key.VertexShader) / 8 * 31 + reinterpret_cast<size_t>(key.PixelShader) / 8 * 17 + reinterpret_cast<size_t>(key.Declaration) / 8;
    return GRecentBoundStates[(mixed ^ mixed >> 8) % std::size(GRecentBoundStates)];
}

void FRHIBoundShaderState::AddRef()
{
    if (NumRefs++ == 0)
        GNumUnusedBoundShaderStates--;
}
void FRHIBoundShaderState::Release()
{
    if (--NumRefs == 0)
        GNumUnusedBoundShaderStates++;
}
// 825a4b78
void PurgeBoundShaderStates(UBOOL force)
{
    // dev aid, EDAY_PURGE_STATES=n: every nth call purges as a load does, to show that nothing drawn with lives by a state alone
    static const INT every = std::getenv("EDAY_PURGE_STATES") ? std::atoi(std::getenv("EDAY_PURGE_STATES")) : 0;
    static INT calls;
    if (every > 0 && ++calls % every == 0)
        force = 1;
    if (GNumUnusedBoundShaderStates <= MaxUnusedBoundShaderStates && !force)
        return;
    for (FRecentBoundState& recent : GRecentBoundStates)
        recent.State = nullptr;
    BoundShaderStateCache().RemoveIf([](const auto& pair) {
        if (pair.Value->NumRefs)
            return false;
        delete pair.Value;
        return true;
    });
    GNumUnusedBoundShaderStates = 0;
}

class FNULLPixelShader final : public FShader {};
static FShader* ConstructNULLPixelShader() { return new FNULLPixelShader; }              // 8252ff70
static FShaderType GNULLPixelShaderType(TEXT("FNULLPixelShader"), 0, ConstructNULLPixelShader); // 82c0d750, 82abd0d8

// 825a4810, 825a4ca8
FBoundShaderStateRHIRef RHICreateBoundShaderState(FRHIVertexDeclaration* declaration, const DWORD (&strides)[MaxVertexElementCount],
                                                  FRHIVertexShader* vertexShader, FRHIPixelShader* pixelShader)
{
    PurgeBoundShaderStates(0);
    FBoundShaderStateKey key{declaration, vertexShader, pixelShader, {}};
    for (INT i = 0; i < MaxVertexElementCount; i++)
        key.Strides[i] = static_cast<BYTE>(strides[i]);
    FRecentBoundState& recent = GetRecentBoundState(key);
    if (recent.State && recent.Key == key)
        return recent.State;
    if (FRHIBoundShaderState* const* found = BoundShaderStateCache().Find(key)) {
        recent = {key, *found};
        return *found;
    }

    auto* state = new FRHIBoundShaderState;
    state->Declaration = declaration;
    std::copy(std::begin(strides), std::end(strides), state->Strides);
    state->VertexShader = vertexShader;
    state->PixelShader = pixelShader ? pixelShader : GetGlobalShaderMap(SP_XBOXD3D)->FindRef(&GNULLPixelShaderType)->GetPixelShader();
    GNumUnusedBoundShaderStates++; // until the caller holds it
    BoundShaderStateCache().Set(key, state);
    recent = {key, state};
    return state;
}

// 8222ae20
void RHISetStreamSource(FCommandContextRHI* context, INT stream, const FVertexBuffer* buffer, DWORD stride)
{
    auto& target = context->Streams[stream];
    target.Buffer = buffer ? static_cast<const FRHIBuffer*>(buffer->VertexBufferRHI) : nullptr;
    target.Stride = stride / 4;
    context->DirtyStreams |= 1u << stream;
}
