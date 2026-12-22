// compiled shaders, found by their type and by the material and the vertices they are made for.
#pragma once

#include "EngineClasses.h"

constexpr INT NumShaderPlatforms = 3;

class FShader;

// a kind of shader. the shaders of a kind that is not known are left in the file.
class FShaderType {
public:
    FShaderType(const TCHAR* name, INT minPackageVersion, FShader* (*construct)());
    static FShaderType* Find(const FName& name);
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

class FShader {
public:
    FShaderType* Type = nullptr; // 0x30
    FGuid Id{};                  // 0x34
    INT NumRefs = 0;             // 0x44

    virtual ~FShader() = default;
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
    FVertexFactoryType(const TCHAR* name, INT minPackageVersion);
    static FVertexFactoryType* Find(const FName& name); // 825918d8

    const TCHAR* Name;     // 0x04
    INT MinPackageVersion; // 0x18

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

class UShaderCache : public UObject {
    DECLARE_CLASS(UShaderCache, UObject, UObject, 0x10000000, "Engine", "Engine")

    TMap<FGuid, TRefCountPtr<FMaterialShaderMap>> MaterialShaderMaps[NumShaderPlatforms]; // 0x3c
    UBOOL bDirty;    // 0x90
    DWORD Platforms; // 0x94, a bit for each platform that is in it

    void Serialize(FArchive& ar) override; // 825368c8
};
