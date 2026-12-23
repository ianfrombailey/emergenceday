// compiled shaders, found by their type and by the material and the vertices they are made for.
#pragma once

#include "UnRenderResource.h"

constexpr INT NumShaderPlatforms = 3;

class FShader;
class FMaterial;
class FVertexFactoryType;
class FMaterialShaderType;
class FMeshMaterialShaderType;

// a kind of shader. the shaders of a kind that is not known are left in the file.
class FShaderType {
public:
    FShaderType(const TCHAR* name, INT minPackageVersion, FShader* (*construct)());
    static FShaderType* Find(const FName& name);
    static FShaderType* GetFirst() { return List; }
    FShaderType* GetNext() const { return Next; }
    virtual FMaterialShaderType* GetMaterialShaderType() { return nullptr; }         // 0x04
    virtual FMeshMaterialShaderType* GetMeshMaterialShaderType() { return nullptr; } // 0x08
    FShader* FindShaderById(const FGuid& id) { return ShaderIdMap.FindRef(id); } // 82535ff8

    const TCHAR* Name;                       // 0x08
    INT MinPackageVersion;                   // 0x18
    FShader* (*ConstructSerializedInstance)(); // 0x1c
    TMap<FGuid, FShader*> ShaderIdMap;       // 0x24

private:
    FShaderType* Next;
    static FShaderType* List;
};
inline DWORD GetTypeHash(FShaderType* const& type) { return static_cast<DWORD>(reinterpret_cast<size_t>(type) >> 4); }
FArchive& operator<<(FArchive& ar, FShaderType*& type); // 82535db0
inline FArchive& SerializeObject(FArchive& ar, FShaderType*& type) { return ar << type; } // for keys of a map

// one for each material
class FMaterialShaderType : public FShaderType {
public:
    using FShouldCache = UBOOL (*)(DWORD platform, const FMaterial* material);
    FShouldCache ShouldCache; // 0x54

    FMaterialShaderType(const TCHAR* name, INT minPackageVersion, FShader* (*construct)(), FShouldCache shouldCache)
        : FShaderType(name, minPackageVersion, construct), ShouldCache(shouldCache) {}
    FMaterialShaderType* GetMaterialShaderType() override { return this; }
};
// one for each material and layout of vertices
class FMeshMaterialShaderType : public FShaderType {
public:
    using FShouldCache = UBOOL (*)(DWORD platform, const FMaterial* material, const FVertexFactoryType* vertexFactoryType);
    FShouldCache ShouldCache; // 0x54

    FMeshMaterialShaderType(const TCHAR* name, INT minPackageVersion, FShader* (*construct)(), FShouldCache shouldCache)
        : FShaderType(name, minPackageVersion, construct), ShouldCache(shouldCache) {}
    FMeshMaterialShaderType* GetMeshMaterialShaderType() override { return this; }
};

class FShader : public FRenderResource {
public:
    FShaderType* Type = nullptr; // 0x30
    FGuid Id{};                  // 0x34
    INT NumRefs = 0;             // 0x44

    virtual void Serialize(FArchive& ar) = 0; // 0x20

    void AddRef() { NumRefs++; }
    void Release()
    {
        if (--NumRefs == 0)
            delete this;
    }
};
FArchive& operator<<(FArchive& ar, TRefCountPtr<FShader>& shader); // 82536698

using FShaderMap = TMap<FShaderType*, TRefCountPtr<FShader>>;
void SerializeShaderMap(FArchive& ar, FShaderMap& map); // 82537a98

// the layouts of vertices
class FVertexFactoryType {
public:
    using FShouldCache = UBOOL (*)(DWORD platform, const FMaterial* material, const FShaderType* shaderType);
    FVertexFactoryType(const TCHAR* name, INT minPackageVersion, UBOOL usedWithMaterials, FShouldCache shouldCache);
    static FVertexFactoryType* Find(const FName& name); // 825918d8

    const TCHAR* Name;     // 0x04
    UBOOL bUsedWithMaterials; // 0x0c
    FShouldCache ShouldCache; // 0x14
    INT MinPackageVersion; // 0x18
    static FVertexFactoryType* GetFirst() { return List; }
    FVertexFactoryType* GetNext() const { return Next; }

private:
    FVertexFactoryType* Next;
    static FVertexFactoryType* List; // 82c0ecf0
};
FArchive& operator<<(FArchive& ar, FVertexFactoryType*& type); // 825917f0

// the shaders of a material for one layout of vertices
struct FMeshMaterialShaderMap {
    FShaderMap Shaders;                          // 0x00
    FVertexFactoryType* VertexFactoryType = nullptr; // 0x14

    void Serialize(FArchive& ar); // 825e1808
    UBOOL IsComplete(DWORD platform, const FMaterial* material, const FVertexFactoryType* type) const; // 825e16f0
};

// all the shaders of a material on a platform
class FMaterialShaderMap {
public:
    INT NumRefs = 0;                                      // 0x04
    FShaderMap Shaders;                                   // 0x08
    TIndirectArray<FMeshMaterialShaderMap> MeshShaderMaps; // 0x1c
    FGuid MaterialId{};                                   // 0x28
    FString FriendlyName;                                 // 0x38
    DWORD Platform = 0;                                   // 0x44
    TMap<FVertexFactoryType*, FMeshMaterialShaderMap*> OrderedMeshShaderMaps; // 0x48

    virtual ~FMaterialShaderMap(); // 82509d98
    static FMaterialShaderMap* FindId(const FGuid& id, DWORD platform); // 825b2b78
    void Serialize(FArchive& ar);       // 825b3048
    void InitOrderedMeshShaderMaps();   // 825b3228
    const FMeshMaterialShaderMap* GetMeshShaderMap(FVertexFactoryType* type) const { return OrderedMeshShaderMaps.FindRef(type); } // 825b3188
    // 825b2d08: 1 when it has every shader the material needs
    UBOOL IsComplete(const FMaterial* material) const;
    void BeginInit(); // 825b2f70
    void GetShaderList(TMap<FGuid, FShader*>& shaders); // 825b2e78

    void AddRef() { NumRefs++; }
    void Release()
    {
        if (--NumRefs == 0)
            delete this;
    }

private:
    static TMap<FGuid, FMaterialShaderMap*> GIdToMaterialShaderMap[NumShaderPlatforms]; // 82c0ddb0
};
inline DWORD GetTypeHash(FVertexFactoryType* const& type) { return static_cast<DWORD>(reinterpret_cast<size_t>(type) >> 4); }

FShaderMap* GetGlobalShaderMap(DWORD platform); // 825372e8

extern class UShaderCache* GShaderCache; // 82bfa970
class UShaderCache : public UObject {
    DECLARE_CLASS(UShaderCache, UObject, UObject, 0x10000000, "Engine", "Engine")

    TMap<FGuid, TRefCountPtr<FMaterialShaderMap>> MaterialShaderMaps[NumShaderPlatforms]; // 0x3c
    UBOOL bDirty;    // 0x90
    DWORD Platforms; // 0x94, a bit for each platform that is in it

    void Serialize(FArchive& ar) override; // 825368c8
    // 82536798: forgets the shaders of a material on a platform, or on all of them
    void Flush(const FGuid& id, DWORD platform);
};
