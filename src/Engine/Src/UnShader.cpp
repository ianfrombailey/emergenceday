#include "UnShader.h"
#include "UnMaterial.h"
#include "UnLinker.h"
#include "UnRenderResource.h"

IMPLEMENT_CLASS(UShaderCache)

FShaderType* FShaderType::List;
FVertexFactoryType* FVertexFactoryType::List;
TMap<FGuid, FMaterialShaderMap*> FMaterialShaderMap::GIdToMaterialShaderMap[NumShaderPlatforms];
static FShaderMap* GGlobalShaderMap[NumShaderPlatforms]; // 82bfa978

FShaderType::FShaderType(const TCHAR* name, INT minPackageVersion, FShader* (*construct)())
    : Name(name), MinPackageVersion(minPackageVersion), ConstructSerializedInstance(construct), Next(List)
{
    List = this;
}
FVertexFactoryType::FVertexFactoryType(const TCHAR* name, INT minPackageVersion, UBOOL usedWithMaterials, FShouldCache shouldCache)
    : Name(name), bUsedWithMaterials(usedWithMaterials), ShouldCache(shouldCache), MinPackageVersion(minPackageVersion), Next(List)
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
