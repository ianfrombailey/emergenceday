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

// 824501d0. a file has only the pairs a vertex really has, in one block (82454998).
void FStaticMeshVertexBuffer::Serialize(FArchive& ar)
{
    ar << NumTexCoords << Stride << NumVertices;
    ar.CountBytes(Vertices.ArrayNum * Stride, Vertices.ArrayMax * Stride);
    INT count = Vertices.Num();
    ar << count;
    if (ar.ArIsLoading) {
        Vertices.Empty(count);
        Vertices.AddZeroed(count);
    }
    for (INT i = 0; i < count; i++) {
        FStaticMeshVertex& v = Vertices(i);
        ar << v.Position << v.ShadowExtrusion << v.Tangents[0] << v.Tangents[1] << v.Tangents[2];
        for (INT uv = 0; uv < NumTexCoords && uv < MAX_TEXCOORDS; uv++)
            ar << v.UVs[uv];
    }
}

// 824502a0: the array keeps room for every pair, the device gets only the pairs a vertex has
void FStaticMeshVertexBuffer::InitRHI()
{
    const DWORD size = Vertices.Num() * Stride;
    if (!size)
        return;
    FBufferRHIRef buffer = RHICreateVertexBuffer(size);
    BYTE* const data = static_cast<BYTE*>(RHILockVertexBuffer(buffer, 0, size));
    for (INT i = 0; i < Vertices.Num(); i++)
        std::memcpy(data + i * Stride, &Vertices(i), Stride);
    SetBufferRHI(VertexBufferRHI, buffer);
}

// 82456a38: the device reads the indices where they are
void FRawStaticIndexBuffer::InitRHI()
{
    if (Indices.Num())
        SetBufferRHI(IndexBufferRHI, RHICreateIndexBuffer(sizeof(WORD), Indices.Num() * sizeof(WORD), Indices.GetData()));
}

void FStaticMeshRenderData::Serialize(FArchive& ar, UObject* owner)
{
    if (ar.ArVer < 0x10a)
        RawTriangles.SerializeLazyArray(ar, owner);
    else
        RawTriangles.FUntypedBulkData::Serialize(ar, owner);
    ar << Elements;
    if (ar.ArVer < 0x16c && ar.ArIsLoading) {
        NOT_DECOMPILED(0x82450980); // builds the vertices from the separate streams of older files
    } else {
        VertexBuffer.Serialize(ar);
        ar << NumVertices;
    }
    INT unused = 0;
    ar << IndexBuffer.Indices;
    if (ar.ArVer < 0x129)
        ar << unused;
    ar << WireframeIndexBuffer.Indices;
    if (ar.ArVer < 0x129)
        ar << unused;
    ar << Edges << ShadowTriangleDoubleSided;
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
