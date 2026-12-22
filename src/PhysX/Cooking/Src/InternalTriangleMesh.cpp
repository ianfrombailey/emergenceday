#include "IceCore.h"
#include "TriangleMesh.h"

#include <cstring>
#include <new>

namespace
{
template<class T>
T* Allocate(u32 count, int type)
{
    return static_cast<T*>(GNxAllocator->malloc(count * sizeof(T), type));
}

template<class T>
void FreeMember(T*& member)
{
    if (member)
    {
        GNxAllocator->free(member);
        member = nullptr;
    }
}

template<class T>
T* New(u32 type)
{
    void* memory = GetIceAllocator()->malloc(sizeof(T), type);
    return memory ? new (memory) T : nullptr;
}

template<class T>
void Delete(T*& object)
{
    if (!object)
        return;
    object->~T();
    GetIceAllocator()->free(object);
    object = nullptr;
}

struct Corners
{
    u32 v[3];
};

Corners GetCorners(u32 triangle, const u32* triangles, const u16* triangles16)
{
    if (triangles)
        return {{triangles[triangle * 3], triangles[triangle * 3 + 1], triangles[triangle * 3 + 2]}};
    if (triangles16)
        return {{triangles16[triangle * 3], triangles16[triangle * 3 + 1], triangles16[triangle * 3 + 2]}};
    return {{0, 1, 2}};
}

// 82912290
NxReal GetAngle(const NxVec3* vertices, const Corners& corners, u32 vertex)
{
    u32 first = 0;
    u32 second = 0;
    if (vertex == corners.v[0])
    {
        first = 1;
        second = 2;
    }
    else if (vertex == corners.v[1])
    {
        second = 2;
    }
    else if (vertex == corners.v[2])
    {
        first = 1;
    }
    const NxVec3 a = vertices[corners.v[first]] - vertices[vertex];
    const NxVec3 b = vertices[corners.v[second]] - vertices[vertex];
    const NxVec3 cross = a.Cross(b);
    return static_cast<NxReal>(std::atan2(static_cast<f64>(std::sqrt(cross.Dot(cross))), static_cast<f64>(a.Dot(b))));
}

// the console compares the bits, so a negative zero counts as set.
bool IsUnset(const NxVec3& value)
{
    static const u8 zero[sizeof(NxVec3)] = {};
    return memcmp(&value, zero, sizeof(value)) == 0;
}
}

// 82914428
bool ComputeVertexNormals(u32 triangleCount, u32 vertexCount, const NxVec3* vertices, const u32* triangles, const u16* triangles16,
                          NxVec3* normals, bool flip)
{
    if (!vertices || !normals || !triangleCount || !vertexCount)
        return false;
    NxVec3* faceNormals = Allocate<NxVec3>(triangleCount, 0xf5);
    if (!faceNormals)
        return false;

    for (u32 i = 0; i < triangleCount; ++i)
    {
        const Corners corners = GetCorners(i, triangles, triangles16);
        const NxVec3& origin = vertices[corners.v[0]];
        faceNormals[i] = (vertices[corners.v[flip ? 2 : 1]] - origin).Cross(vertices[corners.v[flip ? 1 : 2]] - origin);
        faceNormals[i].Normalize();
    }

    memset(static_cast<void*>(normals), 0, vertexCount * sizeof(NxVec3));
    // the first face of each vertex, for vertices whose angles are all zero.
    NxVec3* fallback = Allocate<NxVec3>(vertexCount, 0xf5);
    memset(static_cast<void*>(fallback), 0, vertexCount * sizeof(NxVec3));
    for (u32 i = 0; i < triangleCount; ++i)
        for (u32 vertex : GetCorners(i, triangles, triangles16).v)
            if (IsUnset(fallback[vertex]))
                fallback[vertex] = faceNormals[i];

    for (u32 i = 0; i < triangleCount; ++i)
    {
        const Corners corners = GetCorners(i, triangles, triangles16);
        for (u32 vertex : corners.v)
            normals[vertex] += faceNormals[i] * GetAngle(vertices, corners, vertex);
    }
    for (u32 i = 0; i < vertexCount; ++i)
    {
        if (IsUnset(normals[i]))
            normals[i] = fallback[i];
        normals[i].Normalize();
    }

    GNxAllocator->free(fallback);
    GNxAllocator->free(faceNormals);
    return true;
}

// 829399c8
NxVec3* InternalTriangleMesh::AllocateVertices(u32 count)
{
    NbVertices = count;
    return Vertices = Allocate<NxVec3>(count, 0xf9);
}

// 82939a20
Opcode::IndexedTriangle* InternalTriangleMesh::AllocateTriangles(u32 count)
{
    NbTriangles = count;
    return Triangles = Allocate<Opcode::IndexedTriangle>(count, 0xfa);
}

// 82939a78
u16* InternalTriangleMesh::AllocateMaterials()
{
    return NbTriangles ? Materials = Allocate<u16>(NbTriangles, 0xfb) : nullptr;
}

// 82939ae8
u32* InternalTriangleMesh::AllocateFaceRemap()
{
    return NbTriangles ? FaceRemap = Allocate<u32>(NbTriangles, 0xfc) : nullptr;
}

// 82939b58
bool InternalTriangleMesh::ComputeNormals()
{
    Normals = Allocate<NxVec3>(NbVertices, 0xfe);
    return ComputeVertexNormals(NbTriangles, NbVertices, Vertices, Triangles ? Triangles->Vertex : nullptr, nullptr, Normals, true);
}

// 829398d8
void InternalTriangleMesh::ComputeAdjacency()
{
    Opcode::AdjacenciesCreate create;
    create.NbFaces = NbTriangles;
    create.DFaces = Triangles->Vertex;
    create.Vertices = Vertices;
    Adjacency = New<Opcode::Adjacencies>(0x10);
    if (Adjacency && !Adjacency->Init(create))
        Delete(Adjacency);
}

// 82939d00
void InternalTriangleMesh::ComputeEdges()
{
    Opcode::EdgeListCreate create;
    create.NbFaces = NbTriangles;
    create.DFaces = Triangles->Vertex;
    create.FacesToEdges = true;
    create.EdgesToFaces = true;
    create.Vertices = Vertices;
    Edges = New<Opcode::EdgeList>(0x11);
    if (Edges && !Edges->Init(create))
        Delete(Edges);
}

// 82939e00
void InternalTriangleMesh::Release()
{
    Delete(Adjacency);
    Delete(CollisionModel);
    Delete(Edges);
    FreeMember(ExtraTrigData);
    FreeMember(FlatParts);
    FreeMember(ConvexParts);
    FreeMember(Normals);
    FreeMember(FaceRemap);
    FreeMember(Materials);
    FreeMember(Triangles);
    FreeMember(Vertices);
}

// 82939bd8
bool InternalTriangleMesh::LoadModel(CustomArray& in)
{
    Delete(CollisionModel);
    MeshInterface.NbVertices = NbVertices;
    MeshInterface.NbTriangles = NbTriangles;
    MeshInterface.SetPointers(Triangles, Vertices);
    CollisionModel = New<Opcode::HybridModel>(0xc);
    if (CollisionModel && CollisionModel->Load(MeshInterface, in))
        return true;
    NxReportError(NXE_INTERNAL_ERROR, NX_SOURCE_FILE("Core\\Common\\src\\InternalTriangleMesh.cpp"), 0x11d, nullptr,
                  "Opcode is not OK.");
    return false;
}
