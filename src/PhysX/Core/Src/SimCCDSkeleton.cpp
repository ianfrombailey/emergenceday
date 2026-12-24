#include "SimCCDSkeleton.h"

#include <cmath>
#include <cstring>
#include <vector>

#include "NxFoundation.h"
#include "OpcodeTopology.h"
#include "PxdConstraint.h"
#include "ShapeSim.h"
#include "VolumeIntegrals.h"

namespace
{
constexpr int SKELETON_MEMORY = 0xf7;
constexpr u32 NORMAL_UNSET = 0xffffffff;
// two faces that lie on each other have no useful sum of normals.
constexpr NxReal FOLDED_COSINE = -0.99f;

constexpr NxU32 VERTEX_COLOR = 0xffff00ff;
constexpr NxU32 EDGE_NORMAL_COLOR = 0xff00ff00;
constexpr NxU32 FACE_NORMAL_COLOR = 0xff00ffff;

struct Triangle
{
    bool IsDegenerate() const { return v[0] == v[1] || v[1] == v[2] || v[2] == v[0]; }

    u32 v[3];
};

template <class Index>
void ReadTriangles(const NxSimpleTriangleMesh& mesh, std::vector<Triangle>& triangles)
{
    const u32 flip = mesh.flags & NX_MF_FLIPNORMALS ? 1 : 0;
    const u8* source = static_cast<const u8*>(mesh.triangles);
    for (Triangle& triangle : triangles)
    {
        Index indices[3];
        memcpy(indices, source, sizeof(indices));
        triangle = {{indices[0], indices[1 + flip], indices[2 - flip]}};
        source += mesh.triangleStrideBytes;
    }
}

// a vector of no length stays as it is.
void NormalizeSafe(NxVec3& v)
{
    const NxReal length = std::sqrt(v.Dot(v));
    if (length != 0.0f)
        v *= 1.0f / length;
}

bool IsUnset(const NxVec3& normal)
{
    u32 bits;
    memcpy(&bits, &normal.x, sizeof(bits));
    return bits == NORMAL_UNSET;
}
}

// 829941f0
void SimCCDSkeleton::Clear()
{
    if (Memory)
        GNxAllocator->free(Memory);
    Memory = nullptr;
    MemorySize = 0;
    Faces = FacesEnd = nullptr;
    Edges = EdgesEnd = nullptr;
    Vertices = VerticesEnd = nullptr;
    if (VolumeNumbers)
        GNxAllocator->free(VolumeNumbers);
    VolumeNumbers = nullptr;
    VolumeNumbersSize = 0;
}

void SimCCDSkeleton::Allocate(u32 size, u32 edgeOffset, u32 vertexOffset)
{
    Memory = static_cast<u8*>(GNxAllocator->malloc(size, SKELETON_MEMORY));
    MemorySize = size;
    Faces = reinterpret_cast<SkeletonFace*>(Memory);
    FacesEnd = reinterpret_cast<SkeletonFace*>(Memory + edgeOffset);
    Edges = reinterpret_cast<SkeletonEdge*>(Memory + edgeOffset);
    EdgesEnd = reinterpret_cast<SkeletonEdge*>(Memory + vertexOffset);
    Vertices = reinterpret_cast<NxVec3*>(Memory + vertexOffset);
    VerticesEnd = reinterpret_cast<NxVec3*>(Memory + size);
}

// 82994278
u32 SimCCDSkeleton::Save(void* buffer, u32 size) const
{
    const u32 needed = GetSaveSize();
    if (size < needed)
        return 0;
    const u32 header[2] = {static_cast<u32>(reinterpret_cast<const u8*>(Edges) - Memory),
                           static_cast<u32>(reinterpret_cast<const u8*>(Vertices) - Memory)};
    memcpy(buffer, header, HEADER_SIZE);
    if (MemorySize)
        memcpy(static_cast<u8*>(buffer) + HEADER_SIZE, Memory, MemorySize);
    return needed;
}

// 82994300
u32 SimCCDSkeleton::Load(const void* buffer, u32 size)
{
    Clear();
    if (size < HEADER_SIZE)
        return 0;
    u32 header[2];
    memcpy(header, buffer, HEADER_SIZE);
    Allocate(size - HEADER_SIZE, header[0], header[1]);
    memcpy(Memory, static_cast<const u8*>(buffer) + HEADER_SIZE, MemorySize);
    return size;
}

// 82994578
bool SimCCDSkeleton::Create(const NxSimpleTriangleMesh& mesh)
{
    Clear();
    std::vector<Triangle> triangles(mesh.numTriangles);
    if (mesh.flags & NX_MF_16_BIT_INDICES)
        ReadTriangles<u16>(mesh, triangles);
    else
        ReadTriangles<u32>(mesh, triangles);
    u32 degenerateCount = 0;
    for (const Triangle& triangle : triangles)
        degenerateCount += triangle.IsDegenerate();

    Opcode::EdgeListCreate create;
    create.NbFaces = mesh.numTriangles;
    create.DFaces = triangles.empty() ? nullptr : triangles[0].v;
    create.FacesToEdges = true;
    create.EdgesToFaces = true;
    Opcode::EdgeList list;
    if (mesh.numTriangles && !list.Init(create))
        return false;

    // edges of no length get no number.
    std::vector<u32> numbers(list.GetNbEdges());
    u32 edgeCount = 0;
    for (u32 i = 0; i < list.GetNbEdges(); ++i)
        if (list.GetEdges()[i].Ref0 != list.GetEdges()[i].Ref1)
            numbers[i] = edgeCount++;

    const u32 edgeOffset = (mesh.numTriangles - degenerateCount) * sizeof(SkeletonFace);
    const u32 vertexOffset = edgeOffset + edgeCount * sizeof(SkeletonEdge);
    Allocate(vertexOffset + mesh.numVertices * sizeof(NxVec3), edgeOffset, vertexOffset);

    for (u32 i = 0; i < mesh.numVertices; ++i)
        memcpy(&Vertices[i], static_cast<const u8*>(mesh.points) + i * mesh.pointStrideBytes, sizeof(NxVec3));
    SkeletonEdge* edge = Edges;
    for (u32 i = 0; i < list.GetNbEdges(); ++i)
    {
        const Opcode::Edge& source = list.GetEdges()[i];
        if (source.Ref0 == source.Ref1)
            continue;
        memset(&edge->Normal, 0xff, sizeof(edge->Normal));
        edge->Vertices[0] = source.Ref0;
        edge->Vertices[1] = source.Ref1;
        ++edge;
    }

    // fused as on the console: a triangle without area keeps the rounding error of its product as the normal.
    const auto getNormal = [&](const Triangle& triangle) {
        const NxVec3& p = Vertices[triangle.v[0]];
        const NxVec3 a = Vertices[triangle.v[1]] - p, b = Vertices[triangle.v[2]] - p;
        return NxVec3{std::fma(b.z, a.y, -(b.y * a.z)), std::fma(b.x, a.z, -(b.z * a.x)), std::fma(b.y, a.x, -(b.x * a.y))};
    };
    SkeletonFace* face = Faces;
    for (u32 i = 0; i < mesh.numTriangles; ++i)
    {
        const Triangle& triangle = triangles[i];
        if (triangle.IsDegenerate())
            continue;
        const u32* links = list.GetEdgeTriangles()[i].Link;
        NxVec3 normal = getNormal(triangle);
        NormalizeSafe(normal);
        face->Normal = normal;
        face->D = -normal.Dot(Vertices[triangle.v[0]]);

        for (int k = 0; k < 3; ++k)
        {
            const u32 link = links[k] & Opcode::EdgeTriangle::EDGE_MASK;
            SkeletonEdge& own = Edges[numbers[link]];
            face->Edges[k] = numbers[link];
            if (!IsUnset(own.Normal))
                continue;
            const Opcode::EdgeDesc& shared = list.GetEdgeToTriangles()[link];
            if (shared.Count < 2)
            {
                own.Normal = normal;
                continue;
            }
            const u32* faces = list.GetFacesByEdges() + shared.Offset;
            const Triangle& other = triangles[faces[0] == i ? faces[1] : faces[0]];
            NxVec3 otherNormal = getNormal(other);
            NormalizeSafe(otherNormal);
            if (otherNormal.Dot(normal) > FOLDED_COSINE)
            {
                own.Normal = otherNormal + normal;
                NormalizeSafe(own.Normal);
                continue;
            }
            // along the other face and away from it.
            const NxVec3& start = Vertices[own.Vertices[0] & SkeletonEdge::VERTEX_MASK];
            own.Normal = (Vertices[own.Vertices[1]] - start).Cross(otherNormal);
            NormalizeSafe(own.Normal);
            const NxVec3& p = Vertices[other.v[0]];
            const NxVec3 inside = p + ((Vertices[other.v[2]] - p) + (Vertices[other.v[1]] - p)) * 0.25f;
            if ((inside - start).Dot(own.Normal) > 0.0f)
                own.Normal = own.Normal * -1.0f;
        }
        for (int k = 0; k < 3; ++k)
            if (triangle.v[k] != (Edges[face->Edges[k]].Vertices[0] & SkeletonEdge::VERTEX_MASK))
                face->Edges[k] |= SkeletonFace::REVERSED;
        ++face;
    }
    return true;
}

// 829958c8
void SimCCDSkeleton::Visualize(NxDebugRenderable& renderable, const NxMat34& pose) const
{
    const NxReal scale = GNxSdkParameters[VISUALIZE_COLLISION_SKELETONS] * GNxSdkParameters[SDK_VISUALIZATION_SCALE];
    for (const NxVec3* vertex = Vertices; vertex != VerticesEnd; ++vertex)
        renderable.AddArrow(pose.Multiply(*vertex), {0.0f, 0.01f, 0.0f}, 0.1f, scale, VERTEX_COLOR);

    for (const SkeletonEdge* edge = Edges; edge != EdgesEnd; ++edge)
    {
        const NxVec3& start = Vertices[edge->Vertices[0] & SkeletonEdge::VERTEX_MASK];
        const NxVec3 middle = pose.Multiply((Vertices[edge->Vertices[1]] + start) * 0.5f);
        renderable.AddLine(middle, middle + pose.M.Multiply(edge->Normal * scale), EDGE_NORMAL_COLOR);
    }

    for (const SkeletonFace* face = Faces; face != FacesEnd; ++face)
    {
        const NxVec3& a = Vertices[GetStart(face->Edges[0])];
        const NxVec3& b = Vertices[GetStart(face->Edges[1])];
        const NxVec3& c = Vertices[GetStart(face->Edges[2])];
        const NxVec3 middle = pose.Multiply((a + b + c) * 0.333f);
        renderable.AddLine(middle, middle + pose.M.Multiply(face->Normal * scale), FACE_NORMAL_COLOR);
        renderable.AddTriangle(pose.Multiply(a), pose.Multiply(b), pose.Multiply(c), VERTEX_COLOR);
    }
}

void VisualizeCCDSkeleton(const CCDSkeleton& skeleton, NxDebugRenderable& renderable, const NxMat34& pose)
{
    static_cast<const SimCCDSkeleton&>(skeleton).Visualize(renderable, pose);
}
