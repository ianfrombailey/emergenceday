// says where the parts of a vertex lie in the vertex buffers, for the shaders of one kind of mesh.
#pragma once

#include "UnClass.h"
#include "UnRHI.h"
#include "UnRenderResource.h"
#include "UnShader.h"

extern UBOOL GAllowShadowVolumes; // 82bb90c4
inline UBOOL NeedsShadowVolumes() { return GAllowShadowVolumes && (GIsGame || GIsCooking); }

struct FSceneView;

enum EVertexElementType {
    VET_None, VET_Float1, VET_Float2, VET_Float3, VET_Float4, VET_PackedNormal, VET_UByte4, VET_UByte4N, VET_Color, VET_Short2,
    VET_Half2 // port: two half floats, for vertices packed after loading
};
enum EVertexElementUsage {
    VEU_Position, VEU_TextureCoordinate, VEU_BlendWeight, VEU_BlendIndices, VEU_Normal, VEU_Tangent, VEU_Binormal, VEU_Color
};
// one part of a vertex, 5 bytes
struct FVertexElement {
    BYTE StreamIndex;
    BYTE Offset;
    BYTE Type; // EVertexElementType
    BYTE Usage;
    BYTE UsageIndex;
};
constexpr INT MaxVertexElementCount = 16;
struct FVertexElementList {
    FVertexElement Elements[MaxVertexElementCount]; // 0x00
    INT Num = 0;                                    // 0x50

    void Add(const FVertexElement& element) { Elements[Num++] = element; }
};
// one part of a vertex as the device wants it, 12 bytes
struct FDeviceVertexElement {
    WORD Stream;
    WORD Offset;
    DWORD Type;
    BYTE Method;
    BYTE Usage;
    BYTE UsageIndex;
    BYTE Padding;
};
// the parts of a vertex in the order of the memory, with an end mark behind them
struct FVertexDeclarationKey {
    FDeviceVertexElement Elements[MaxVertexElementCount + 1]{}; // 0x00
    INT Num = 0;                                                // 0xcc, with the end mark
    DWORD Hash = 0;                                             // 0xd0

    explicit FVertexDeclarationKey(const FVertexElementList& elements); // 825a3828
    bool operator==(const FVertexDeclarationKey& other) const;          // 825a3ac0
};
inline DWORD GetTypeHash(const FVertexDeclarationKey& key) { return key.Hash; }
struct FRHIVertexDeclaration : FRHIResource {
    FVertexDeclarationKey Layout;

    explicit FRHIVertexDeclaration(const FVertexDeclarationKey& layout) : Layout(layout) {}
};
using FVertexDeclarationRHIRef = TRefCountPtr<FRHIVertexDeclaration>;
FVertexDeclarationRHIRef RHICreateVertexDeclaration(const FVertexElement* elements, INT count); // 825a3c10

// vertices, shaders and strides that belong together. the console patches a copy of the vertex shader for the layout of the vertices.
struct FRHIBoundShaderState {
    FVertexDeclarationRHIRef Declaration;
    DWORD Strides[MaxVertexElementCount];
    FVertexShaderRHIRef VertexShader; // 0x00
    FPixelShaderRHIRef PixelShader;
    INT NumRefs = 0;                  // 0x04

    // one without references stays in the cache until many of them are there
    void AddRef();
    void Release();
};
using FBoundShaderStateRHIRef = TRefCountPtr<FRHIBoundShaderState>; // 824942d0, 82494508
// a null pixel shader stands for the one that writes nothing
FBoundShaderStateRHIRef RHICreateBoundShaderState(FRHIVertexDeclaration* declaration, const DWORD (&strides)[MaxVertexElementCount],
                                                  FRHIVertexShader* vertexShader, FRHIPixelShader* pixelShader); // 825a4ca8
void PurgeBoundShaderStates(UBOOL force); // 825a4b78

// memory with vertices or indices that the device reads. the console's object has a header for the device in front of these.
struct FRHIBuffer : FRHIResource {
    BYTE* Data = nullptr;     // 0x0c
    DWORD Size = 0;
    DWORD Stride = 0;         // of an index, 0 for vertices
    UBOOL bExternalData = 0;  // 0x10, the memory belongs to the resource
    // tells the buffers apart for the device, and a new generation starts when the memory is written
    QWORD Id;
    DWORD Generation = 1;
    // port: vertices the cpu has skinned; the device draws them with the short form of a skinned vertex shader
    bool bPreSkinned = false;
    // port: in memory the cpu caches, written right before its draws: the device takes a copy with each draw, as the gpu may read
    // that memory before the cache has reached it
    bool bCopiedToDraw = false;

    FRHIBuffer(DWORD size, DWORD stride, void* externalData);
    ~FRHIBuffer() override;
    FRHIBuffer(const FRHIBuffer&) = delete;
};
using FBufferRHIRef = TRefCountPtr<FRHIBuffer>;
// the memory of the caller is used in place when there is some, otherwise the buffer has its own
FBufferRHIRef RHICreateVertexBuffer(DWORD size, void* externalData = nullptr);              // 825910d0
FBufferRHIRef RHICreateIndexBuffer(DWORD stride, DWORD size, void* externalData = nullptr); // 8259ca20
void* RHILockVertexBuffer(FRHIBuffer* buffer, DWORD offset, DWORD size); // 825912b8
void* RHILockIndexBuffer(FRHIBuffer* buffer, DWORD offset, DWORD size);  // 8259cbd8
void RHIUnlockBuffer(FRHIBuffer* buffer); // the console writes its cache back here
// puts a buffer in the untyped member of a resource, which holds a reference. null gives the old one back.
void SetBufferRHI(void*& member, FRHIBuffer* buffer); // 823ebc40
void RHISetStreamSource(FCommandContextRHI* context, INT stream, const FVertexBuffer* buffer, DWORD stride); // 8222ae20

// 16 bit indices that are copied for the device
class FRawIndexBuffer : public FIndexBuffer {
public:
    TArray<WORD> Indices; // 0x18

    void InitRHI() override; // 825920a8
};

struct FVertexStreamComponent {
    const FVertexBuffer* VertexBuffer = nullptr; // 0x00
    BYTE Offset = 0;                             // 0x04
    BYTE Stride = 0;                             // 0x05
    BYTE Type = VET_None;                        // 0x06
};

class FVertexFactory : public FRenderResource {
public:
    struct FVertexStream {
        const FVertexBuffer* VertexBuffer;
        DWORD Stride;
    };
    FVertexStream Streams[MaxVertexElementCount]{}; // 0x14
    INT NumStreams = 0;                             // 0x94
    FVertexDeclarationRHIRef Declaration;           // 0x98
    FVertexDeclarationRHIRef VertexShadowDeclaration;           // 0x9c, with a stream of one float for each vertex
    FVertexDeclarationRHIRef DirectionalVertexLightDeclaration; // 0xa0, with a stream of three colours for each vertex

    void ReleaseRHI() override;                    // 82591cd0
    virtual FVertexFactoryType* GetType() const = 0; // 0x1c

    void Set(FCommandContextRHI* context) const;                                                 // 82591a48
    void SetVertexShadow(FCommandContextRHI* context, const FVertexBuffer* shadowBuffer) const;  // 82591af0
    void SetVertexLight(FCommandContextRHI* context, const FVertexBuffer* lightBuffer) const;    // 82591be0
    void GetStreamStrides(DWORD (&strides)[MaxVertexElementCount]) const;                        // 82591d48

protected:
    // 82591db0: components of the same buffer share a stream
    FVertexElement AccessStreamComponent(const FVertexStreamComponent& component, BYTE usage, BYTE usageIndex = 0);
    void InitDeclarations(const FVertexElementList& elements, UBOOL vertexShadow, UBOOL vertexLight); // 82591e50
};

// the values the vertex shaders of a layout need besides those of the material, vtable 82130578
struct FVertexFactoryShaderParameters {
    virtual ~FVertexFactoryShaderParameters() = default;         // 0x00, 825e1358
    virtual void Bind(const FShaderParameterMap& map) = 0;       // 0x04
    virtual void Serialize(FArchive& ar) = 0;                    // 0x08
    virtual void Set(FCommandContextRHI* context, FShader* vertexShader, const FVertexFactory* factory,
                     const FSceneView* view) const = 0;          // 0x0c
    virtual void SetLocalToWorld(FCommandContextRHI* context, FShader* vertexShader, const FMatrix& localToWorld,
                                 const FMatrix& worldToLocal) const = 0; // 0x10
};
// vtable 82130514
struct FLocalVertexFactoryShaderParameters final : FVertexFactoryShaderParameters {
    void Bind(const FShaderParameterMap& map) override; // 825915d8
    void Serialize(FArchive& ar) override;              // 82591638
    void Set(FCommandContextRHI*, FShader*, const FVertexFactory*, const FSceneView*) const override {}
    void SetLocalToWorld(FCommandContextRHI* context, FShader* vertexShader, const FMatrix& localToWorld,
                         const FMatrix& worldToLocal) const override; // 825df3f8

    FShaderParameter LocalToWorld; // 0x04
    FShaderParameter WorldToLocal; // 0x08
};

// a mesh without bones. the data is at 0xa4, vtable 8212f668.
class FLocalVertexFactory : public FVertexFactory {
public:
    static FVertexFactoryType StaticType;                                // 82c0dad0
    FVertexFactoryType* GetType() const override { return &StaticType; } // 82457cf0
    void InitRHI() override;                                             // 82591328

    struct FDataType {
        FVertexStreamComponent Position;              // 0x00
        FVertexStreamComponent TangentBasis[3];       // 0x08
        FVertexStreamComponent TextureCoordinates[4]; // 0x20
        INT NumTextureCoordinates = 0;                // 0x40
        FVertexStreamComponent LightMapCoordinate;    // 0x44
    } Data;
};

// the same mesh for shadow volumes
class FLocalShadowVertexFactory : public FVertexFactory {
public:
    static FVertexFactoryType StaticType; // 82c0daec
    FVertexFactoryType* GetType() const override { return &StaticType; }
    void InitRHI() override; // 82457bb8

    struct FDataType {
        FVertexStreamComponent Position;
        FVertexStreamComponent ShadowExtrusion; // 1 for vertices that are pushed away from the light
    } Data;
    FLOAT BaseExtrusion = 0.f; // 0xb4, how far every vertex is pushed
};

// every vertex twice, the second one is pushed away from the light. vtable 8212f82c
class FSkinShadowVertexBuffer : public FVertexBuffer {
public:
    struct FVertex {
        FVector Position;
        FLOAT Extrusion;
    };

    FSkinShadowVertexBuffer(FLOAT baseExtrusion, INT numVertices) : NumVertices(numVertices * 2) { VertexFactory.BaseExtrusion = baseExtrusion; } // 8257f268
    void InitRHI() override; // 8257f310
    void Init() override;    // 8257f3a0
    void Release() override; // 8257f470
    FString GetFriendlyName() const override { return TEXT("Shadow volume vertices"); } // 8257f4b8
    // positions of the skinned vertices, one each stride bytes
    void Update(const void* positions, INT count, INT stride); // 8257f120

    INT NumVertices;                         // 0x18
    FLocalShadowVertexFactory VertexFactory; // 0x24
};

// the render thread takes the data over and makes the device's object again
void SetVertexFactoryData(FLocalVertexFactory* factory, const FLocalVertexFactory::FDataType& data);             // 82453f98, 82455848, 82456580
void SetVertexFactoryData(FLocalShadowVertexFactory* factory, const FLocalShadowVertexFactory::FDataType& data); // 824540a8, 825b0620
