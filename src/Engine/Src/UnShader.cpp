#include "UnShader.h"
#include "EngineXdk.h"
#include "UnMaterial.h"
#include "UnLinker.h"
#include "UnRenderResource.h"
#include "UnNames.h"
#include "UnMisc.h"
#include <cstring>
#include <mutex>

IMPLEMENT_CLASS(UShaderCache)

FShaderType* FShaderType::List;
FVertexFactoryType* FVertexFactoryType::List;
TMap<FGuid, FMaterialShaderMap*> FMaterialShaderMap::GIdToMaterialShaderMap[NumShaderPlatforms];
static FShaderMap* GGlobalShaderMap[NumShaderPlatforms]; // 82bfa978

FShaderType::FShaderType(const TCHAR* name, INT minPackageVersion, FShader* (*construct)(), FShader* (*constructCompiled)(const FCompiledShaderInitializer&))
    : Name(name), MinPackageVersion(minPackageVersion), ConstructSerializedInstance(construct), ConstructCompiledInstance(constructCompiled), Next(List)
{
    List = this;
}
FVertexFactoryType::FVertexFactoryType(const TCHAR* name, const TCHAR* shaderFilename, UBOOL usedWithMaterials, UBOOL supportsStaticLighting,
                                       FConstruct construct, FShouldCache shouldCache, INT minPackageVersion)
    : Name(name), ShaderFilename(shaderFilename), bUsedWithMaterials(usedWithMaterials), bSupportsStaticLighting(supportsStaticLighting),
      ConstructShaderParameters(construct), ShouldCache(shouldCache), MinPackageVersion(minPackageVersion), Next(List)
{
    List = this;
}

FShaderType* FShaderType::Find(const FName& name)
{
    const FString text = name.ToString();
    FShaderType* type = List;
    while (type && appStricmp(type->Name, *text))
        type = type->Next;
    return type;
}
FVertexFactoryType* FVertexFactoryType::Find(const FName& name)
{
    const FString text = name.ToString();
    FVertexFactoryType* type = List;
    while (type && appStricmp(type->Name, *text))
        type = type->Next;
    return type;
}

// types are in the file by name
template <class T>
static FArchive& SerializeType(FArchive& ar, T*& type)
{
    if (ar.ArIsSaving) {
        FName name = type ? FName(type->Name) : NAME_None;
        ar << name;
    } else if (ar.ArIsLoading) {
        FName name = NAME_None;
        ar << name;
        type = name != NAME_None ? T::Find(name) : nullptr;
    }
    return ar;
}
FArchive& operator<<(FArchive& ar, FShaderType*& type) { return SerializeType(ar, type); }
FArchive& operator<<(FArchive& ar, FVertexFactoryType*& type) { return SerializeType(ar, type); }

// only the id and the type, the shader itself is in the cache
FArchive& operator<<(FArchive& ar, TRefCountPtr<FShader>& shader)
{
    if (ar.ArIsSaving) {
        FGuid id{};
        FShaderType* type = nullptr;
        if (shader.Reference) {
            id = shader.Reference->Id;
            type = shader.Reference->Type;
        }
        ar << id << type;
    } else if (ar.ArIsLoading) {
        FGuid id{};
        FShaderType* type = nullptr;
        ar << id << type;
        shader = type ? type->FindShaderById(id) : nullptr;
    }
    return ar;
}

void SerializeShaderMap(FArchive& ar, FShaderMap& map) { ar << map; }

void FMeshMaterialShaderMap::Serialize(FArchive& ar)
{
    ar << Shaders << VertexFactoryType;
    if (ar.ArIsLoading && VertexFactoryType && ar.ArVer < VertexFactoryType->MinPackageVersion)
        Shaders.Empty();
}

FMaterialShaderMap::~FMaterialShaderMap()
{
    if (GIdToMaterialShaderMap[Platform].FindRef(MaterialId) == this)
        GIdToMaterialShaderMap[Platform].Remove(MaterialId);
}
FMaterialShaderMap* FMaterialShaderMap::FindId(const FGuid& id, DWORD platform) { return GIdToMaterialShaderMap[platform].FindRef(id); }

void FMaterialShaderMap::Serialize(FArchive& ar)
{
    ar << Shaders;
    ar.CountBytes(MeshShaderMaps.Items.ArrayNum * sizeof(void*), MeshShaderMaps.Items.ArrayMax * sizeof(void*)); // 825b3418
    INT count = MeshShaderMaps.Num();
    ar << count;
    if (ar.ArIsLoading) {
        MeshShaderMaps.Empty(count);
        for (INT i = 0; i < count; i++)
            MeshShaderMaps.Add();
    }
    for (INT i = 0; i < MeshShaderMaps.Num(); i++)
        MeshShaderMaps(i).Serialize(ar);
    ar << MaterialId << FriendlyName << Platform;
    if (ar.ArIsLoading) {
        InitOrderedMeshShaderMaps();
        GIdToMaterialShaderMap[Platform].Set(MaterialId, this);
    }
}

void FMaterialShaderMap::InitOrderedMeshShaderMaps()
{
    OrderedMeshShaderMaps.Empty();
    for (INT i = 0; i < MeshShaderMaps.Num(); i++)
        OrderedMeshShaderMaps.Set(MeshShaderMaps(i).VertexFactoryType, &MeshShaderMaps(i)); // 825b3628
}

static void AddShaders(TMap<FGuid, FShader*>& shaders, const FShaderMap& map)
{
    for (INT i = 0; i < map.Pairs.Num(); i++)
        if (FShader* shader = map.Pairs(i).Value.Reference)
            shaders.Set(shader->Id, shader);
}
void FMaterialShaderMap::GetShaderList(TMap<FGuid, FShader*>& shaders)
{
    AddShaders(shaders, Shaders);
    for (INT i = 0; i < MeshShaderMaps.Num(); i++)
        AddShaders(shaders, MeshShaderMaps(i).Shaders);
}

FShaderMap* GetGlobalShaderMap(DWORD platform)
{
    if (!GGlobalShaderMap[platform])
        GGlobalShaderMap[platform] = new FShaderMap;
    return GGlobalShaderMap[platform];
}

// writes something after the place where it ends, so that a reader can pass it
template <class F>
static void SaveWithEnd(FArchive& ar, F write)
{
    INT end = ar.Tell();
    const INT start = end;
    ar << end;
    write();
    end = ar.Tell();
    ar.Seek(start);
    ar << end;
    ar.Seek(end);
}

static void LoadShader(FArchive& ar)
{
    FShaderType* type = nullptr;
    FGuid id{};
    INT end = 0;
    ar << type << id << end;
    if (!type || type->FindShaderById(id) || ar.ArVer < type->MinPackageVersion)
        ar.Seek(end);
    else
        type->ConstructSerializedInstance()->Serialize(ar);
}

void UShaderCache::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x133)
        Platforms = ~0u;
    else
        ar << Platforms;
    const auto has = [this](INT platform) { return (Platforms & 1u << platform) != 0; };

    if (ar.ArIsSaving) {
        TMap<FGuid, FShader*> shaders;
        for (INT p = 0; p < NumShaderPlatforms; p++) {
            if (!has(p))
                continue;
            for (INT i = 0; i < MaterialShaderMaps[p].Pairs.Num(); i++)
                MaterialShaderMaps[p].Pairs(i).Value.Reference->GetShaderList(shaders);
            AddShaders(shaders, *GetGlobalShaderMap(p));
        }
        INT count = shaders.Num();
        ar << count;
        for (INT i = 0; i < count; i++) {
            FShader* shader = shaders.Pairs(i).Value;
            ar << shader->Type << shader->Id;
            SaveWithEnd(ar, [&] { shader->Serialize(ar); });
        }
        for (INT p = 0; p < NumShaderPlatforms; p++) {
            if (!has(p))
                continue;
            INT maps = MaterialShaderMaps[p].Num();
            ar << maps;
            for (INT i = 0; i < maps; i++) {
                ar << MaterialShaderMaps[p].Pairs(i).Key;
                SaveWithEnd(ar, [&] { MaterialShaderMaps[p].Pairs(i).Value.Reference->Serialize(ar); });
            }
        }
        for (INT p = 0; p < NumShaderPlatforms; p++)
            if (has(p))
                SerializeShaderMap(ar, *GetGlobalShaderMap(p));
        bDirty = 0;
    } else if (ar.ArIsLoading) {
        INT count = 0;
        ar << count;
        for (INT i = 0; i < count; i++)
            LoadShader(ar);
        for (INT p = 0; p < NumShaderPlatforms; p++) {
            if (!has(p))
                continue;
            INT maps = 0;
            ar << maps;
            for (INT i = 0; i < maps; i++) {
                FGuid id{};
                INT end = 0;
                ar << id << end;
                FMaterialShaderMap* map = FMaterialShaderMap::FindId(id, p);
                if (map) {
                    ar.Seek(end);
                } else {
                    map = new FMaterialShaderMap;
                    map->Serialize(ar);
                }
                MaterialShaderMaps[p].Set(id, map);
            }
        }
        for (INT p = 0; p < NumShaderPlatforms; p++) {
            if (!has(p))
                continue;
            FShaderMap* map = new FShaderMap;
            SerializeShaderMap(ar, *map);
            if (GGlobalShaderMap[p]) {
                delete map; // the first one stays
                continue;
            }
            GGlobalShaderMap[p] = map;
            for (INT i = 0; i < map->Pairs.Num(); i++)
                if (map->Pairs(i).Value.Reference)
                    BeginInitResource(map->Pairs(i).Value.Reference);
        }
    }

    if (ar.ArIsCountingMemory)
        for (auto& maps : MaterialShaderMaps) {
            ar.CountBytes(maps.Pairs.ArrayNum * sizeof(void*), maps.Pairs.ArrayMax * sizeof(void*));
            for (INT i = 0; i < maps.Pairs.Num(); i++)
                maps.Pairs(i).Value.Reference->Serialize(ar);
        }
}

UShaderCache* GShaderCache;
void UShaderCache::Flush(const FGuid& id, DWORD platform)
{
    for (DWORD i = 0; i < NumShaderPlatforms; i++)
        if (platform == NumShaderPlatforms || platform == i) {
            MaterialShaderMaps[i].Remove(id); // 82537820
            bDirty = 1;
        }
}

UBOOL FMeshMaterialShaderMap::IsComplete(DWORD platform, const FMaterial* material, const FVertexFactoryType* type) const
{
    UBOOL complete = 1;
    for (FShaderType* shader = FShaderType::GetFirst(); shader; shader = shader->GetNext()) {
        const FMeshMaterialShaderType* mesh = shader->GetMeshMaterialShaderType();
        if (mesh && mesh->ShouldCache(platform, material, type) && material->ShouldCache(platform, shader, type)
            && type->ShouldCache(platform, material, shader) && !Shaders.FindRef(shader))
            complete = 0;
    }
    return complete;
}
UBOOL FMaterialShaderMap::IsComplete(const FMaterial* material) const
{
    UBOOL complete = 1;
    for (FVertexFactoryType* type = FVertexFactoryType::GetFirst(); type; type = type->GetNext()) {
        if (!type->bUsedWithMaterials)
            continue;
        const FMeshMaterialShaderMap* map = GetMeshShaderMap(type);
        if (!map || !map->IsComplete(Platform, material, type)) {
            complete = 0;
            break;
        }
    }
    for (FShaderType* shader = FShaderType::GetFirst(); shader; shader = shader->GetNext()) {
        const FMaterialShaderType* own = shader->GetMaterialShaderType();
        if (own && own->ShouldCache(Platform, material) && material->ShouldCache(Platform, shader, nullptr) && !Shaders.FindRef(shader))
            return 0;
    }
    return complete;
}
static void BeginInitShaders(const FShaderMap& map)
{
    for (INT i = 0; i < map.Pairs.Num(); i++)
        if (map.Pairs(i).Value)
            BeginInitResource(map.Pairs(i).Value);
}
void FMaterialShaderMap::BeginInit()
{
    BeginInitShaders(Shaders);
    for (INT i = 0; i < MeshShaderMaps.Num(); i++)
        BeginInitShaders(MeshShaderMaps(i).Shaders);
}

// 82535c20: an optional value may be missing, for the others the original does not complain either
void FShaderParameter::Bind(const FShaderParameterMap& map, const TCHAR* name, UBOOL)
{
    if (const auto* allocation = map.Allocations.Find(FString(name))) {
        BaseIndex = allocation->BaseIndex;
        NumRegisters = allocation->NumRegisters;
    }
}
// 82535cb8
FArchive& operator<<(FArchive& ar, FShaderParameter& parameter) { return ar << parameter.BaseIndex << parameter.NumRegisters; }

// a shader is given to the device when it is used for the first time
void SetVertexShaderValue(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FLOAT* values, INT count)
{
    shader->InitOnce();
    if (parameter.IsBound())
        RHISetVertexShaderConstants(context, parameter.BaseIndex, values, count);
}

DWORD MemCrc(const void* data, INT size)
{
    const BYTE* bytes = static_cast<const BYTE*>(data);
    DWORD crc = ~0u;
    for (INT i = 0; i < size; i++)
        crc = GCRCTable[bytes[i] ^ crc >> 24] ^ crc << 8;
    return ~crc;
}

// the numbers in the code are big endian as the compiler for the console wrote them
static DWORD ReadCodeWord(const TArray<BYTE>& code, INT index)
{
    const BYTE* bytes = &code(index * 4);
    return static_cast<DWORD>(bytes[0]) << 24 | bytes[1] << 16 | bytes[2] << 8 | bytes[3];
}
FRHIShader::FRHIShader(const TArray<BYTE>& code)
{
    const DWORD headerSize = ReadCodeWord(code, 1);
    const DWORD microcodeSize = ReadCodeWord(code, 2);
    Header.AddZeroed(headerSize);
    std::memcpy(Header.GetData(), code.GetData(), headerSize);
    Microcode.AddZeroed(microcodeSize);
    std::memcpy(Microcode.GetData(), code.GetData() + headerSize, microcodeSize);
}
FRHIShader::~FRHIShader() { Xdk::ReleaseShader(*this); }

void FShaderType::RegisterShader(FShader* shader)
{
    ShaderIdMap.Set(shader->Id, shader);
    shader->CodeMapEntry = ShaderCodeMap.emplace(MemCrc(shader->Code.GetData(), shader->Code.Num()), shader); // 82537520
}
void FShaderType::DeregisterShader(FShader* shader)
{
    ShaderIdMap.Remove(shader->Id);            // 82537440
    ShaderCodeMap.erase(shader->CodeMapEntry); // 82537688
}

// 825360a8
FShader::FShader(const FCompiledShaderInitializer& initializer)
    : Code(initializer.Code), Frequency(initializer.Frequency), Platform(initializer.Platform), Type(initializer.Type), Id(appCreateGuid()),
      NumInstructions(initializer.NumInstructions)
{
    Type->RegisterShader(this);
}
// 825362d8
void FShader::Serialize(FArchive& ar)
{
    BYTE platform = static_cast<BYTE>(Platform);
    BYTE frequency = static_cast<BYTE>(Frequency);
    ar << platform << frequency;
    Platform = static_cast<EShaderPlatform>(platform & 3);
    Frequency = static_cast<EShaderFrequency>(frequency & 1);
    ar << Code << Id << Type;
    if (ar.ArIsLoading) {
        Type->RegisterShader(this);
        if (Platform == SP_XBOXD3D)
            Xdk::PrepareShader(Code, Frequency == SF_Pixel);
    }
    if (ar.ArVer > 0x136)
        ar << NumInstructions;
}
// 825363c0: only shaders for this console go to the device
void FShader::InitRHI()
{
    if (Platform != SP_XBOXD3D)
        return;
    if (Frequency == SF_Vertex)
        VertexShaderRHI = new FRHIVertexShader(Code);
    else
        PixelShaderRHI = new FRHIPixelShader(Code);
    Code.Empty();
}
// 82536530
void FShader::ReleaseRHI()
{
    VertexShaderRHI = nullptr;
    PixelShaderRHI = nullptr;
}
// port: two threads record draws, and both can be the first to use a shader
void FShader::InitOnce()
{
    if (__atomic_load_n(&bInitialized, __ATOMIC_ACQUIRE))
        return;
    static std::mutex lock;
    const std::lock_guard<std::mutex> guard(lock);
    Init();
}
// 82536238
FRHIVertexShader* FShader::GetVertexShader()
{
    InitOnce();
    return VertexShaderRHI.Reference;
}
// 82536288
FRHIPixelShader* FShader::GetPixelShader()
{
    InitOnce();
    return PixelShaderRHI.Reference;
}
// 825365f0: the render thread may still use the shader, it is deleted when that is past it
void FShader::Release(INT count)
{
    if (NumRefs -= count)
        return;
    Type->DeregisterShader(this);
    if (Platform == SP_XBOXD3D)
        BeginReleaseResource(this);
    BeginCleanup(this);
}
// 82536670
void FShader::FinishCleanup() { delete this; }

// 8251ab50, 82222350
void RHISetVertexShaderConstants(FCommandContextRHI* context, WORD baseIndex, const FLOAT* values, INT count)
{
    context->TouchVertexRegisters(baseIndex, count);
    FCommandContextRHI::WriteRegisters(context->VertexShaderConstants, context->ChangedVertexConstants, baseIndex, values, count);
    for (INT i = baseIndex >> 2; i <= (baseIndex + count - 1) >> 2; i++)
        context->DirtyVertexConstants |= 0x8000000000000000ull >> i;
}

// 82536858
void UShaderCache::FinishDestroy()
{
    Super::FinishDestroy();
    if (GShaderCache == this)
        GShaderCache = nullptr;
}
