// compiled shaders, found by their type and by the material and the vertices they are made for.
#pragma once

#include <iterator>
#include <unordered_map>

#include "UnRHI.h"
#include "UnRenderResource.h"

enum EShaderPlatform { SP_PCD3D_SM3, SP_PS3, SP_XBOXD3D };
constexpr INT NumShaderPlatforms = 3;
enum EShaderFrequency { SF_Vertex, SF_Pixel };

// the checksum of a block of memory, with the most significant bit first
DWORD MemCrc(const void* data, INT size);

// the compiled code of a shader: a part that describes it to the device and the microcode
struct FRHIShader : FRHIResource {
    TArray<BYTE> Header;    // 0x08, after the header of the device on the console
    TArray<BYTE> Microcode; // 0x0c, in memory the device reads

    mutable void* DeviceShader = nullptr; // made at the first draw

    explicit FRHIShader(const TArray<BYTE>& code);
    ~FRHIShader() override;
};
struct FRHIVertexShader final : FRHIShader { using FRHIShader::FRHIShader; }; // 825a4360
struct FRHIPixelShader final : FRHIShader { using FRHIShader::FRHIShader; };  // 825a44c8
using FVertexShaderRHIRef = TRefCountPtr<FRHIVertexShader>;
using FPixelShaderRHIRef = TRefCountPtr<FRHIPixelShader>;

class FShader;
class FMaterial;
class FVertexFactoryType;
class FMaterialShaderType;
class FMeshMaterialShaderType;

// a kind of shader. the shaders of a kind that is not known are left in the file.
class FShaderType {
public:
    FShaderType(const TCHAR* name, INT minPackageVersion, FShader* (*construct)(),
                FShader* (*constructCompiled)(const struct FCompiledShaderInitializer&) = nullptr);
    static FShaderType* Find(const FName& name);
    static FShaderType* GetFirst() { return List; }
    FShaderType* GetNext() const { return Next; }
    virtual FMaterialShaderType* GetMaterialShaderType() { return nullptr; }         // 0x04
    virtual FMeshMaterialShaderType* GetMeshMaterialShaderType() { return nullptr; } // 0x08
    FShader* FindShaderById(const FGuid& id) { return ShaderIdMap.FindRef(id); } // 82535ff8
    void RegisterShader(FShader* shader);   // 82535f28
    void DeregisterShader(FShader* shader); // in 825365f0

    const TCHAR* Name;                       // 0x08
    INT MinPackageVersion;                   // 0x18
    FShader* (*ConstructSerializedInstance)(); // 0x1c
    FShader* (*ConstructCompiledInstance)(const FCompiledShaderInitializer&); // 0x50, null when it only comes from the cache
    TMap<FGuid, FShader*> ShaderIdMap;       // 0x24
    using FShaderCodeMap = std::unordered_multimap<DWORD, FShader*>;
    FShaderCodeMap ShaderCodeMap;            // 0x40, by the checksum of the code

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

    FMaterialShaderType(const TCHAR* name, INT minPackageVersion, FShader* (*construct)(), FShouldCache shouldCache,
        FShader* (*constructCompiled)(const struct FCompiledShaderInitializer&) = nullptr)
        : FShaderType(name, minPackageVersion, construct, constructCompiled), ShouldCache(shouldCache) {}
    FMaterialShaderType* GetMaterialShaderType() override { return this; }
};
// one for each material and layout of vertices
class FMeshMaterialShaderType : public FShaderType {
public:
    using FShouldCache = UBOOL (*)(DWORD platform, const FMaterial* material, const FVertexFactoryType* vertexFactoryType);
    FShouldCache ShouldCache; // 0x54

    FMeshMaterialShaderType(const TCHAR* name, INT minPackageVersion, FShader* (*construct)(), FShouldCache shouldCache,
        FShader* (*constructCompiled)(const struct FCompiledShaderInitializer&) = nullptr)
        : FShaderType(name, minPackageVersion, construct, constructCompiled), ShouldCache(shouldCache) {}
    FMeshMaterialShaderType* GetMeshMaterialShaderType() override { return this; }
};

// what the compiler gives for a shader
struct FCompiledShaderInitializer {
    FShaderType* Type;
    EShaderFrequency Frequency; // 0x04, one bit
    EShaderPlatform Platform;   // 0x04, two bits
    const TArray<BYTE>& Code;   // 0x08
    const struct FShaderParameterMap& ParameterMap; // 0x0c
    DWORD NumInstructions;      // 0x10
};

// what a shader adds to its source before it is compiled
struct FShaderCompilerEnvironment {
    TMap<FName, FString> Definitions; // 0x14
    TArray<DWORD> CompilerFlags;      // 0x28

    void SetDefine(const TCHAR* name, const TCHAR* value) { Definitions.Set(FName(name), FString(value)); } // 825154e0
};
constexpr DWORD CFLAG_PreferFlowControl = 0;

class FShader : public FRenderResource, public FDeferredCleanupInterface {
public:
    TArray<BYTE> Code;                         // 0x18, empty once the device has it
    EShaderFrequency Frequency = SF_Vertex;    // 0x24, the top bit
    EShaderPlatform Platform = SP_PCD3D_SM3;   // 0x24, the next two
    FVertexShaderRHIRef VertexShaderRHI;       // 0x28
    FPixelShaderRHIRef PixelShaderRHI;         // 0x2c
    FShaderType* Type = nullptr;               // 0x30
    FGuid Id{};                                // 0x34
    INT NumRefs = 0;                           // 0x44
    FShaderType::FShaderCodeMap::iterator CodeMapEntry{}; // 0x48
    DWORD NumInstructions = 0;                 // 0x4c

    FShader() = default;
    explicit FShader(const FCompiledShaderInitializer& initializer); // 825360a8

    void InitRHI() override;                  // 825363c0
    void ReleaseRHI() override;               // 82536530
    virtual void Serialize(FArchive& ar);     // 0x20, 825362d8
    void FinishCleanup() override;            // 82536670

    // these give the shader to the device when it is used for the first time
    void InitOnce();
    FRHIVertexShader* GetVertexShader(); // 82536238
    FRHIPixelShader* GetPixelShader();   // 82536288
    const TCHAR* GetTypeName() const { return Type ? Type->Name : nullptr; } // port

    void AddRef() { NumRefs++; }
    // the parameter keeps this apart from the virtual FRenderResource::Release, which only gives the device's part back
    void Release(INT count = 1); // 825365f0
};
FArchive& operator<<(FArchive& ar, TRefCountPtr<FShader>& shader); // 82536698

// where the compiler put the values of a shader, by name
struct FShaderParameterMap {
    struct FAllocation {
        WORD BaseIndex;
        WORD NumRegisters;
    };
    TMap<FString, FAllocation> Allocations;
};
// the registers of one value, none when the shader does not use it
struct FShaderParameter {
    WORD BaseIndex = 0;
    WORD NumRegisters = 0;

    void Bind(const FShaderParameterMap& map, const TCHAR* name, UBOOL bIsOptional = 0); // 82535c20
    UBOOL IsBound() const { return NumRegisters != 0; }
};
FArchive& operator<<(FArchive& ar, FShaderParameter& parameter); // 82535cb8

struct FRHIBuffer;
struct FRHIVertexDeclaration;
// the state of the device that is set for the next draw. a set bit in a dirty mask is a value the device has not seen yet.
struct FCommandContextRHI {
    // what the state objects wrote to the registers at 0x2884 to 0x2d3c and 0x400 of each sampler
    FRHIBlendState BlendState;
    FRHIDepthState DepthState;
    FRHIRasterizerState RasterizerState;
    FRHIStencilState StencilState;
    DWORD ColorWriteMask = 0xf; // 0x2d44, one bit for each channel
    // 0x28c0, the coarse stencil of the console: it is filled by one draw and rejects blocks of pixels in the next
    enum EHiStencil : BYTE { HS_Off, HS_Record, HS_Playback };
    EHiStencil HiStencil = HS_Off;
    struct FSampler {
        const FRHITexture* Texture = nullptr;
        FRHISamplerState State;
    };
    FSampler Samplers[16];
    // port: another number for every change of the states above, and a bit for each sampler whose state changed since the device layer
    // made it, so that a draw like the one before costs no look at them
    DWORD StateStamp = 1;
    mutable DWORD ChangedSamplers = ~0u;
    // port (vita): who draws with it: 0 the rendering thread, 1 the second recording thread, 2 the rendering thread when it takes
    // a chunk of the shared draws (TwoRecorders)
    INT Recorder = 0;
    static constexpr DWORD UntouchedRegister = 0x7fa5c3e1; // in a register that was not given a value: no number a shader is given
    const FRHIVertexDeclaration* Declaration = nullptr;
    const FRHIVertexShader* VertexShader = nullptr;
    const FRHIPixelShader* PixelShader = nullptr;

    struct FStream {
        const FRHIBuffer* Buffer = nullptr; // 0x2f9c, 4 bytes each
        DWORD Stride = 0;                   // 0x2fe0, in words
    };
#if defined(__vita__)
    // (the console's 256, then as many for a second pair of shaders joined into the same draw)
    static constexpr INT NumShaderConstants = 512;
#else
    static constexpr INT NumShaderConstants = 256;
#endif
    static constexpr INT NumStreams = 16;

    QWORD DirtyVertexConstants = 0; // 0x00, one bit for four registers, the first at the top
    QWORD DirtyPixelConstants = 0;  // 0x08
    DWORD DirtyStreams = 0;         // 0x10, one bit for each stream
    // a bit for each register written since the device layer took them, for a port that sends only those
    using FChangedRegisters = QWORD[NumShaderConstants / 64];
#if defined(__vita__)
    mutable FChangedRegisters ChangedVertexConstants = {~0ull, ~0ull, ~0ull, ~0ull, ~0ull, ~0ull, ~0ull, ~0ull};
    mutable FChangedRegisters ChangedPixelConstants = {~0ull, ~0ull, ~0ull, ~0ull, ~0ull, ~0ull, ~0ull, ~0ull};
#else
    mutable FChangedRegisters ChangedVertexConstants = {~0ull, ~0ull, ~0ull, ~0ull};
    mutable FChangedRegisters ChangedPixelConstants = {~0ull, ~0ull, ~0ull, ~0ull};
#endif
    static void MarkChanged(FChangedRegisters& changed, INT first, INT count)
    {
        for (INT i = first; i < first + count; i++)
            changed[i / 64] |= 1ull << i % 64;
    }
    // values put into registers of a stage. a port that sends only the changed ones is told of those that got another value
    static void WriteRegisters(FLOAT (*registers)[4], FChangedRegisters& changed, INT first, const FLOAT* values, INT count)
    {
#if defined(__vita__)
        for (INT i = first; i < first + count; i++, values += 4) {
            DWORD now[4], then[4];
            std::memcpy(now, values, sizeof(now));
            std::memcpy(then, registers[i], sizeof(then));
            if (!((now[0] ^ then[0]) | (now[1] ^ then[1]) | (now[2] ^ then[2]) | (now[3] ^ then[3])))
                continue;
            std::memcpy(registers[i], now, sizeof(now));
            changed[i / 64] |= 1ull << i % 64;
        }
#else
        std::memcpy(registers[first], values, count * sizeof(registers[0]));
        MarkChanged(changed, first, count);
#endif
    }
    FLOAT VertexShaderConstants[NumShaderConstants][4]{}; // 0x700
    // port: from this register on stand the bones that move nothing, -1 when something was written over them
    INT StillBonesAt = -1;
    static constexpr INT NumStillBones = 225;
    void TouchVertexRegisters(INT first, INT count)
    {
        if (StillBonesAt >= 0 && first < StillBonesAt + NumStillBones && first + count > StillBonesAt)
            StillBonesAt = -1;
    }
    FLOAT PixelShaderConstants[NumShaderConstants][4]{};  // 0x1700
    FStream Streams[NumStreams];
};
// count registers of four floats from the first one of the parameter, 8251ab50 for one and 82222350 for more
void RHISetVertexShaderConstants(FCommandContextRHI* context, WORD baseIndex, const FLOAT* values, INT count);
// the same for a shader that may not be on the device yet
void SetVertexShaderValue(FCommandContextRHI* context, FShader* shader, const FShaderParameter& parameter, const FLOAT* values, INT count = 1);

using FShaderMap = TMap<FShaderType*, TRefCountPtr<FShader>>;
void SerializeShaderMap(FArchive& ar, FShaderMap& map); // 82537a98

struct FVertexFactoryShaderParameters;

// the layouts of vertices
class FVertexFactoryType {
public:
    using FConstruct = FVertexFactoryShaderParameters* (*)();
    using FShouldCache = UBOOL (*)(DWORD platform, const FMaterial* material, const FShaderType* shaderType);
    // 82591720
    FVertexFactoryType(const TCHAR* name, const TCHAR* shaderFilename, UBOOL usedWithMaterials, UBOOL supportsStaticLighting,
                       FConstruct construct, FShouldCache shouldCache, INT minPackageVersion);
    static FVertexFactoryType* Find(const FName& name); // 825918d8

    const TCHAR* Name;                    // 0x04
    const TCHAR* ShaderFilename;          // 0x08, the file with the code for these vertices
    UBOOL bUsedWithMaterials;             // 0x0c
    UBOOL bSupportsStaticLighting;        // 0x0c, second bit
    FConstruct ConstructShaderParameters; // 0x10
    FShouldCache ShouldCache;             // 0x14
    INT MinPackageVersion;                // 0x18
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
    void FinishDestroy() override;         // 82536858
    // 82536798: forgets the shaders of a material on a platform, or on all of them
    void Flush(const FGuid& id, DWORD platform);
};
