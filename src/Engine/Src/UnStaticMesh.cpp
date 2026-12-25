#include "UnkDOPTree.h"
#include "UnStaticMesh.h"
#include <cstring>
#include "UnLinker.h"
#include "UnProp.h"

IMPLEMENT_CLASS(UStaticMesh)

static FArchive& operator<<(FArchive& ar, FMeshEdge& e) { return ar << e.Vertices[0] << e.Vertices[1] << e.Faces[0] << e.Faces[1]; }
static FArchive& operator<<(FArchive& ar, FStaticMeshElement& e) // 82457078
{
    SerializeObject(ar, e.Material);
    return ar << e.EnableCollision << e.OldEnableCollision << e.FirstIndex << e.NumTriangles << e.MinVertexIndex << e.MaxVertexIndex;
}

// the materials of a level are properties, here they are only visited
static FArchive& operator<<(FArchive& ar, FStaticMeshLODElement& e)
{
    return SerializeObject(ar, e.Material);
}
static FArchive& operator<<(FArchive& ar, FStaticMeshLODInfo& info) // 82456e80
{
    if (ar.ArVer < 0x129) {
        FLOAT unused = 0.f;
        ar << unused;
    }
    if (!ar.ArIsLoading && !ar.ArIsSaving)
        ar << info.Elements; // 82456f00
    return ar;
}

// 8244fc78
void FStaticMeshTriangleBulkData::SerializeElement(FArchive& ar, void* data, INT element)
{
    FStaticMeshTriangle& t = static_cast<FStaticMeshTriangle*>(data)[element];
    for (FVector& v : t.Vertices)
        ar << v;
    if (ar.ArVer < 0x10a) {
        ar << t.NumUVs;
        for (INT i = 0; i < t.NumUVs; i++)
            for (auto& corner : t.UVs)
                ar << corner[i];
        ar << t.Colors[0] << t.Colors[1] << t.Colors[2] << t.MaterialIndex << t.SmoothingMask;
        return;
    }
    if (ar.ArVer < 0x10f) {
        for (INT i = 0; i < 8; i++)
            for (auto& corner : t.UVs)
                ar << corner[i];
    } else {
        for (auto& corner : t.UVs)
            for (FVector2D& uv : corner)
                ar << uv;
    }
    ar << t.Colors[0] << t.Colors[1] << t.Colors[2] << t.MaterialIndex << t.SmoothingMask << t.NumUVs;
}

void FStaticMeshVertexArray::Empty()
{
    if (Data)
        GMalloc->PhysicalFree(Data);
    Data = nullptr;
    Count = 0;
}
void FStaticMeshVertexArray::Allocate(INT count, INT stride)
{
    Empty();
    Stride = stride;
    if (count > 0) {
        Data = static_cast<BYTE*>(GMalloc->PhysicalAlloc(count * stride, 1));
        std::memset(Data, 0, count * stride);
        Count = count;
    }
}

// 824501d0. a file has only the pairs a vertex really has, in one block (82454998).
void FStaticMeshVertexBuffer::Serialize(FArchive& ar)
{
    ar << NumTexCoords << Stride << NumVertices;
    ar.CountBytes(Vertices.Num() * Stride, Vertices.Num() * Stride);
    INT count = Vertices.Num();
    ar << count;
    if (!ar.ArIsLoading) {
        for (INT i = 0; i < count; i++) {
            FStaticMeshVertex& v = Vertices(i);
            ar << v.Position << v.ShadowExtrusion << v.Tangents[0] << v.Tangents[1] << v.Tangents[2];
            for (INT uv = 0; uv < NumTexCoords && uv < MAX_TEXCOORDS; uv++)
                ar << v.UVs[uv];
        }
        return;
    }
    // every member is a number of four bytes, so a vertex is Stride / 4 of them. the second half is there for shadow volumes alone
    const INT kept = NeedsShadowVolumes() || count != NumVertices ? count : count / 2;
    Vertices.Allocate(kept, Stride);
    if (kept)
        SerializeWords(ar, Vertices.GetData(), kept * (Stride / 4));
    if (kept != count) {
        ar.Seek(ar.Tell() + (count - kept) * Stride);
        NumVertices = kept;
    }
}

// 824502a0
void FStaticMeshVertexBuffer::InitRHI()
{
    if (Vertices.Num())
        SetBufferRHI(VertexBufferRHI, RHICreateVertexBuffer(Vertices.Num() * Stride, Vertices.GetData()));
}

// 82456a38: the device reads the indices where they are
void FRawStaticIndexBuffer::InitRHI()
{
    if (Indices.Num())
        SetBufferRHI(IndexBufferRHI, RHICreateIndexBuffer(sizeof(WORD), Indices.Num() * sizeof(WORD), Indices.GetData()));
}

// 8244fff8: the vertices once as they are and once to be pushed away from the light
void FStaticMeshVertexBuffer::Init(const TArray<FStaticMeshVertex>& vertices, INT numTexCoords)
{
    const INT count = vertices.Num();
    NumTexCoords = numTexCoords;
    Stride = offsetof(FStaticMeshVertex, UVs) + numTexCoords * sizeof(FVector2D);
    const INT halves = NeedsShadowVolumes() ? 2 : 1;
    NumVertices = count * halves;
    Vertices.Allocate(NumVertices, Stride);
    for (INT i = 0; i < count; i++)
        for (INT half = 0; half < halves; half++) {
            FStaticMeshVertex& vertex = Vertices(i + half * count);
            vertex.Position = vertices(i).Position;
            vertex.ShadowExtrusion = half ? 1.f : 0.f;
            std::memcpy(vertex.Tangents, vertices(i).Tangents, sizeof(vertex.Tangents));
            for (INT uv = 0; uv < numTexCoords; uv++)
                vertex.UVs[uv] = vertices(i).UVs[uv];
        }
}

namespace {

struct FOldStaticMeshVertex {
    FVector Position;
    DWORD Tangents[3];
};
FArchive& operator<<(FArchive& ar, FOldStaticMeshVertex& v) { return ar << v.Position << v.Tangents[0] << v.Tangents[1] << v.Tangents[2]; } // 82456c40

struct FOldPositionVertex {
    FVector Position;
    FLOAT ShadowExtrusion;
};
FArchive& operator<<(FArchive& ar, FOldPositionVertex& v) { return ar << v.Position << v.ShadowExtrusion; }

// the pairs of one channel for all vertices
struct FOldTexCoordBuffer {
    TArray<FVector2D> UVs;
};
FArchive& operator<<(FArchive& ar, FOldTexCoordBuffer& buffer) // 82450920
{
    ar << buffer.UVs;
    if (ar.ArVer < 0x129) {
        INT unused = 0;
        ar << unused;
    }
    return ar;
}

} // namespace

// part of 82450980: older files keep positions, tangents and every texture channel apart
INT FStaticMeshVertexBuffer::SerializeOldStreams(FArchive& ar)
{
    TArray<FStaticMeshVertex> vertices;
    if (ar.ArVer < 0x14d) {
        TArray<FOldStaticMeshVertex> oldVertices;
        ar << oldVertices;
        vertices.AddZeroed(oldVertices.Num());
        for (INT i = 0; i < vertices.Num(); i++) {
            vertices(i).Position = oldVertices(i).Position;
            std::memcpy(vertices(i).Tangents, oldVertices(i).Tangents, sizeof(vertices(i).Tangents));
        }
    } else {
        TArray<FOldPositionVertex> positions;
        TArray<DWORD> tangents;
        ar << positions << tangents;
        vertices.AddZeroed(tangents.Num() / 3);
        for (INT i = 0; i < vertices.Num(); i++) {
            vertices(i).Position = positions(i).Position;
            std::memcpy(vertices(i).Tangents, &tangents(i * 3), sizeof(vertices(i).Tangents));
        }
    }
    TArray<FOldTexCoordBuffer> channels;
    ar << channels;
    const INT channelCount = channels.Num() < MAX_TEXCOORDS ? channels.Num() : MAX_TEXCOORDS;
    for (INT channel = 0; channel < channelCount; channel++)
        for (INT i = 0; i < vertices.Num(); i++)
            vertices(i).UVs[channel] = channels(channel).UVs(i);
    Init(vertices, channelCount);
    return vertices.Num();
}

void FStaticMeshRenderData::Serialize(FArchive& ar, UObject* owner)
{
    if (ar.ArVer < 0x10a)
        RawTriangles.SerializeLazyArray(ar, owner);
    else
        RawTriangles.FUntypedBulkData::Serialize(ar, owner);
    ar << Elements;
    if (ar.ArVer < 0x16c && ar.ArIsLoading) {
        NumVertices = VertexBuffer.SerializeOldStreams(ar);
    } else {
        VertexBuffer.Serialize(ar);
        ar << NumVertices;
    }
    INT unused = 0;
    ar << IndexBuffer.Indices;
    if (ar.ArVer < 0x129)
        ar << unused;
#if defined(__vita__)
    // the lines are for a view of the editor
    if (ar.ArIsLoading)
        SkipArray(ar, sizeof(WORD));
    else
#endif
        ar << WireframeIndexBuffer.Indices;
    if (ar.ArVer < 0x129)
        ar << unused;
    if (ar.ArIsLoading && !NeedsShadowVolumes()) {
        SkipArray(ar, sizeof(FMeshEdge));
        SkipArray(ar, sizeof(BYTE));
    } else {
        ar << Edges << ShadowTriangleDoubleSided;
    }
}

void UStaticMesh::StaticConstructor()
{
    constexpr QWORD CPF_EditFixedSize = 0x40, CPF_EditInline = 0x4000000;
    const auto addBool = [&](UField* outer, const TCHAR* name, INT offset, QWORD flags) {
        UProperty::NewNative<UBoolProperty>(outer, name, offset, flags, TEXT(""))->BitMask = 1;
    };
    const auto addStruct = [&](const TCHAR* name) {
        void* memory = StaticAllocateObject(UScriptStruct::StaticClass(), Class, FName(name), RF_Public | RF_Transient | RF_Native, nullptr,
            GError, nullptr, nullptr, nullptr);
        UScriptStruct* object = new (memory) UScriptStruct;
        object->MinAlignment = 1;
        return object;
    };
    const auto finishStruct = [&](UScriptStruct* object, INT size) {
        object->PropertiesSize = size;
        object->AllocateStructDefaults();
        FArchive ar;
        object->Link(ar, 0);
    };

    Class->HideCategories.AddItem(NAME_Object);
    addBool(Class, TEXT("UseSimpleLineCollision"), OffsetIn(this, &UseSimpleLineCollision), CPF_Edit);
    addBool(Class, TEXT("UseSimpleBoxCollision"), OffsetIn(this, &UseSimpleBoxCollision), CPF_Edit);
    addBool(Class, TEXT("UseSimpleRigidBodyCollision"), OffsetIn(this, &UseSimpleRigidBodyCollision), CPF_Edit);
    addBool(Class, TEXT("UseVertexColor"), OffsetIn(this, &UseVertexColor), CPF_Edit);
    addBool(Class, TEXT("ForceDoubleSidedShadowVolumes"), OffsetIn(this, &ForceDoubleSidedShadowVolumes), CPF_Edit);
    UProperty::NewNative<UIntProperty>(Class, TEXT("LightMapResolution"), OffsetIn(this, &LightMapResolution), CPF_Edit, TEXT(""));
    UProperty::NewNative<UIntProperty>(Class, TEXT("LightMapCoordinateIndex"), OffsetIn(this, &LightMapCoordinateIndex), CPF_Edit, TEXT(""));
    UProperty::NewNative<UFloatProperty>(Class, TEXT("LODDistanceRatio"), OffsetIn(this, &LODDistanceRatio), CPF_Edit, TEXT(""));

    UScriptStruct* element = addStruct(TEXT("StaticMeshLODElement"));
    UProperty::NewNative<UObjectProperty>(element, TEXT("Material"), offsetof(FStaticMeshLODElement, Material), CPF_Edit, TEXT(""))
        ->PropertyClass = UMaterialInstance::StaticClass();
    addBool(element, TEXT("bEnableCollision"), offsetof(FStaticMeshLODElement, bEnableCollision), CPF_Edit | CPF_Native);
    finishStruct(element, sizeof(FStaticMeshLODElement));

    UScriptStruct* info = addStruct(TEXT("StaticMeshLODInfo"));
    UArrayProperty* elements = UProperty::NewNative<UArrayProperty>(info, TEXT("Elements"), 0, CPF_Edit | CPF_Native | CPF_EditFixedSize, TEXT(""));
    UStructProperty* inner = UProperty::NewInner<UStructProperty>(elements, TEXT("StructProperty1"), CPF_Edit);
    inner->Struct = element;
    elements->Inner = inner;
    finishStruct(info, sizeof(FStaticMeshLODInfo));

    UArrayProperty* infos = UProperty::NewNative<UArrayProperty>(Class, TEXT("LODInfo"), OffsetIn(this, &LODInfo),
        CPF_Edit | CPF_Native | CPF_EditFixedSize, TEXT(""));
    inner = UProperty::NewInner<UStructProperty>(infos, TEXT("StructProperty0"), CPF_Edit);
    inner->Struct = info;
    infos->Inner = inner;

    UProperty::NewNative<UObjectProperty>(Class, TEXT("BodySetup"), OffsetIn(this, &BodySetup), CPF_Edit | CPF_EditInline, TEXT(""))
        ->PropertyClass = URB_BodySetup::StaticClass();
    // properties made here are not linked again, so the collector has to be told
    Class->EmitObjectReference(OffsetIn(this, &BodySetup));
}

void UStaticMesh::InitializeIntrinsicPropertyValues()
{
    LODDistanceRatio = 1.f;
    LODMaxRange = 2000.f;
    UseSimpleLineCollision = 1;
    UseSimpleBoxCollision = 1;
    UseSimpleRigidBodyCollision = 1;
    UseVertexColor = 0;
}

void UStaticMesh::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    ar << Bounds;
    SerializeObject(ar, BodySetup);
    if (ar.ArVer < 0x13b) {
        UObject* unused = nullptr;
        ar << unused;
    }
    ar << CollisionNodes << CollisionTriangles;
    if (ar.ArIsSaving && !ar.ArIsLoading)
        InternalVersion = STATICMESH_VERSION;
    if (ar.ArIsSaving || ar.ArIsLoading)
        ar << InternalVersion;

    ar.CountBytes(LODModels.Items.ArrayNum * sizeof(void*), LODModels.Items.ArrayMax * sizeof(void*)); // 824533d8
    INT count = LODModels.Num();
    ar << count;
    if (ar.ArIsLoading) {
        LODModels.Empty(count);
        for (INT i = 0; i < count; i++)
            LODModels.Add();
    }
    for (INT i = 0; i < count; i++)
        LODModels(i).Serialize(ar, this);

    ar << LODInfo << ThumbnailAngle;
    if (ar.ArVer > 0xe1)
        ar << ThumbnailDistance;
    if (ar.ArVer < 0xf1 && ar.ArIsLoading) {
        TArray<FkDOPBuildCollisionTriangle> triangles;
        GetCollisionTriangles(LODModels(0), triangles);
        BuildkDOPTree(triangles, CollisionNodes, CollisionTriangles);
    }
    if (ar.ArIsLoading && ar.ArVer < 0x10c) {
        LODDistanceRatio = 1.f;
        UseSimpleBoxCollision = 1;
        UseSimpleRigidBodyCollision = 1;
    }
}

FString UStaticMesh::GetDesc()
{
    return Printf(TEXT("%d Tris, %d Verts"), LODModels(0).RawTriangles.ElementCount, LODModels(0).NumVertices);
}
