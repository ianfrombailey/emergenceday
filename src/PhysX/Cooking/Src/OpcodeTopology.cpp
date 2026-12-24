#include "OpcodeTopology.h"

#include "FusedMath.h"
#include "HullTriangles.h"
#include "NxFoundation.h"

#include <cstring>

namespace Opcode
{
namespace
{
constexpr const char* EDGE_LIST_FILE = NX_SOURCE_FILE("Core\\Common\\src\\EdgeList.cpp");
constexpr const char* ADJACENCIES_FILE = NX_SOURCE_FILE("Core\\Common\\src\\IceAdjacencies.cpp");

template<class T>
T* Allocate(u32 count, u32 type)
{
    return static_cast<T*>(GetIceAllocator()->malloc(count * sizeof(T), type));
}

template<class T>
void FreeMember(T*& member)
{
    if (member)
    {
        GetIceAllocator()->free(member);
        member = nullptr;
    }
}

struct Refs
{
    u32 v[3];
};

Refs GetRefs(u32 face, const u32* dFaces, const u16* wFaces)
{
    if (dFaces)
        return {{dFaces[face * 3], dFaces[face * 3 + 1], dFaces[face * 3 + 2]}};
    if (wFaces)
        return {{wFaces[face * 3], wFaces[face * 3 + 1], wFaces[face * 3 + 2]}};
    return {{0, 1, 2}};
}

bool IsEdge(u32 a, u32 b, const Edge& edge)
{
    return (a == edge.Ref0 && b == edge.Ref1) || (a == edge.Ref1 && b == edge.Ref0);
}

u32 OppositeVertex(const Refs& face, const Edge& edge)
{
    if (IsEdge(face.v[0], face.v[1], edge))
        return face.v[2];
    if (IsEdge(face.v[0], face.v[2], edge))
        return face.v[1];
    if (IsEdge(face.v[1], face.v[2], edge))
        return face.v[0];
    return 0xffffffff;
}

NxVec3 FaceNormal(const NxVec3& p0, const NxVec3& p1, const NxVec3& p2)
{
    return TrianglePlane(p0, p1, p2).Normal;
}
}

// 8292e4e8
EdgeList::~EdgeList()
{
    FreeMember(FacesByEdges);
    FreeMember(EdgeToTriangles);
    FreeMember(Edges);
    FreeMember(EdgeFaces);
}

// 8292f6a0
bool EdgeList::Init(const EdgeListCreate& create)
{
    const bool facesToEdges = create.Vertices || create.FacesToEdges;
    const bool edgesToFaces = create.Vertices || create.EdgesToFaces;
    if (facesToEdges && !CreateFacesToEdges(create.NbFaces, create.DFaces, create.WFaces))
        return false;
    if (edgesToFaces && !CreateEdgesToFaces(create.NbFaces, create.DFaces, create.WFaces))
        return false;
    if (create.Vertices && !ComputeActiveEdges(create.NbFaces, create.DFaces, create.WFaces, create.Vertices, create.Epsilon))
        return false;

    if (!create.FacesToEdges)
        FreeMember(EdgeFaces);
    if (!create.EdgesToFaces)
    {
        FreeMember(EdgeToTriangles);
        FreeMember(FacesByEdges);
    }
    return true;
}

// 8292e5c8
bool EdgeList::CreateFacesToEdges(u32 faceCount, const u32* dFaces, const u16* wFaces)
{
    if (!faceCount || (!dFaces && !wFaces))
        return IceError("EdgeList::CreateFacesToEdges: null parameter!", EDGE_LIST_FILE, 0x95);
    if (EdgeFaces)
        return true;

    const u32 refCount = faceCount * 3;
    EdgeFaces = Allocate<EdgeTriangle>(faceCount, 0xe);
    if (!EdgeFaces)
        return false;
    // the console leaks these three when a later allocation fails.
    u32* low = Allocate<u32>(refCount, 1);
    u32* high = Allocate<u32>(refCount, 1);
    Edge* edges = Allocate<Edge>(refCount, 1);
    if (low && high && edges)
    {
        for (u32 face = 0; face < faceCount; ++face)
        {
            const Refs refs = GetRefs(face, dFaces, wFaces);
            for (u32 i = 0; i < 3; ++i)
            {
                const u32 a = refs.v[i];
                const u32 b = refs.v[(i + 1) % 3];
                low[face * 3 + i] = a < b ? a : b;
                high[face * 3 + i] = a < b ? b : a;
            }
        }

        RadixSort sorter;
        const u32* sorted = sorter.Sort(high, refCount).Sort(low, refCount).GetRanks();
        NbFaces = faceCount;
        NbEdges = 0;
        u32 previousLow = 0xffffffff;
        u32 previousHigh = 0xffffffff;
        for (u32 i = 0; i < refCount; ++i)
        {
            const u32 index = sorted[i];
            if (low[index] != previousLow || high[index] != previousHigh)
                edges[NbEdges++] = {low[index], high[index]};
            previousLow = low[index];
            previousHigh = high[index];
            EdgeFaces[index / 3].Link[index % 3] = NbEdges - 1;
        }
        Edges = Allocate<Edge>(NbEdges, 7);
        if (Edges)
            memcpy(Edges, edges, NbEdges * sizeof(Edge));
    }
    FreeMember(edges);
    FreeMember(high);
    FreeMember(low);
    return Edges != nullptr;
}

// 8292e970
bool EdgeList::CreateEdgesToFaces(u32 faceCount, const u32* dFaces, const u16* wFaces)
{
    if (!CreateFacesToEdges(faceCount, dFaces, wFaces))
        return false;
    EdgeToTriangles = Allocate<EdgeDesc>(NbEdges, 8);
    if (!EdgeToTriangles)
        return false;
    memset(EdgeToTriangles, 0, NbEdges * sizeof(EdgeDesc));

    for (u32 face = 0; face < faceCount; ++face)
        for (u32 link : EdgeFaces[face].Link)
            ++EdgeToTriangles[link].Count;
    const auto setOffsets = [this] {
        EdgeToTriangles[0].Offset = 0;
        for (u32 i = 1; i < NbEdges; ++i)
            EdgeToTriangles[i].Offset = EdgeToTriangles[i - 1].Offset + EdgeToTriangles[i - 1].Count;
    };
    setOffsets();

    const EdgeDesc& last = EdgeToTriangles[NbEdges - 1];
    FacesByEdges = Allocate<u32>(last.Offset + last.Count, 0x35);
    if (!FacesByEdges)
        return false;
    for (u32 face = 0; face < faceCount; ++face)
        for (u32 link : EdgeFaces[face].Link)
            FacesByEdges[EdgeToTriangles[link].Offset++] = face;
    setOffsets();
    return true;
}

// 8292ec58
bool EdgeList::ComputeActiveEdges(u32 faceCount, const u32* dFaces, const u16* wFaces, const NxVec3* vertices, NxReal epsilon)
{
    if (!dFaces && !wFaces)
        return IceError("EdgeList::ComputeActiveEdges: null parameter!", EDGE_LIST_FILE, 0x12f);
    if (!vertices)
        return IceError("EdgeList::ComputeActiveEdges: null parameter!", EDGE_LIST_FILE, 0x130);
    if (!NbEdges)
        return IceError("EdgeList::ComputeConvexEdges: no edges in edge list!", EDGE_LIST_FILE, 0x133);
    if (!Edges)
        return IceError("EdgeList::ComputeConvexEdges: no edge data in edge list!", EDGE_LIST_FILE, 0x136);
    if (!EdgeToTriangles)
        return IceError("EdgeList::ComputeConvexEdges: no edge-to-triangle in edge list!", EDGE_LIST_FILE, 0x139);
    if (!FacesByEdges)
        return IceError("EdgeList::ComputeConvexEdges: no faces-by-edges in edge list!", EDGE_LIST_FILE, 0x13c);

    bool* activeEdges = Allocate<bool>(NbEdges, 1);
    if (!activeEdges)
        return false;
    for (u32 i = 0; i < NbEdges; ++i)
    {
        const EdgeDesc& desc = EdgeToTriangles[i];
        bool active = desc.Count == 1;
        if (desc.Count == 2)
        {
            const u32* faces = FacesByEdges + desc.Offset;
            const Refs refs0 = GetRefs(faces[0], dFaces, wFaces);
            const Refs refs1 = GetRefs(faces[1], dFaces, wFaces);
            const NxVec3& opposite = vertices[OppositeVertex(refs0, Edges[i])];
            const HullPlane plane = TrianglePlane(vertices[refs1.v[0]], vertices[refs1.v[1]], vertices[refs1.v[2]]);
            const NxVec3& normal1 = plane.Normal;
            if (FusedDot(opposite.x, normal1.x, opposite.y, normal1.y, opposite.z, normal1.z) + plane.Distance < 0.0f)
            {
                const NxVec3 normal0 = FaceNormal(vertices[refs0.v[0]], vertices[refs0.v[1]], vertices[refs0.v[2]]);
                const NxVec3 cross = normal0.Cross(normal1);
                const f64 angle = std::atan2(static_cast<f64>(std::sqrt(cross.Dot(cross))), static_cast<f64>(normal0.Dot(normal1)));
                active = std::fabs(static_cast<NxReal>(angle)) > epsilon;
            }
        }
        activeEdges[i] = active;
    }

    for (u32 face = 0; face < NbFaces; ++face)
        for (u32& link : EdgeFaces[face].Link)
            if (activeEdges[link & EdgeTriangle::EDGE_MASK])
                link |= EdgeTriangle::ACTIVE_EDGE;
    for (u32 i = 0; i < NbEdges; ++i)
        if (activeEdges[i])
            EdgeToTriangles[i].Flags |= EdgeDesc::ACTIVE;
    FreeMember(activeEdges);

    u32 maxIndex = 0;
    for (u32 face = 0; face < faceCount; ++face)
        for (u32 ref : GetRefs(face, dFaces, wFaces).v)
            maxIndex = ref > maxIndex ? ref : maxIndex;
    bool* activeVertices = Allocate<bool>(maxIndex + 1, 1);
    if (!activeVertices)
        return false;
    memset(activeVertices, 0, maxIndex + 1);
    for (u32 face = 0; face < NbFaces; ++face)
    {
        const Refs refs = GetRefs(face, dFaces, wFaces);
        for (u32 i = 0; i < 3; ++i)
            if (EdgeFaces[face].Link[i] & EdgeTriangle::ACTIVE_EDGE)
                activeVertices[refs.v[i]] = activeVertices[refs.v[(i + 1) % 3]] = true;
    }
    for (u32 face = 0; face < NbFaces; ++face)
    {
        const Refs refs = GetRefs(face, dFaces, wFaces);
        for (u32 i = 0; i < 3; ++i)
            if (activeVertices[refs.v[i]])
                EdgeFaces[face].Link[i] |= EdgeTriangle::ACTIVE_VERTEX;
    }
    FreeMember(activeVertices);
    return true;
}

namespace
{
struct AdjEdge
{
    u32 Ref0;
    u32 Ref1;
    u32 Face;
};

// 82936940
void AddTriangle(const Refs& refs, u32 face, AdjTriangle* faces, u32& edgeCount, AdjEdge* edges)
{
    faces[face] = {{AdjTriangle::NO_NEIGHBOUR, AdjTriangle::NO_NEIGHBOUR, AdjTriangle::NO_NEIGHBOUR}};
    const auto add = [&](u32 a, u32 b) { edges[edgeCount++] = a < b ? AdjEdge{a, b, face} : AdjEdge{b, a, face}; };
    add(refs.v[0], refs.v[1]);
    add(refs.v[0], refs.v[2]);
    add(refs.v[1], refs.v[2]);
}

// 8292fa88: 0xff when the edge is not one of the face.
u8 FindEdge(const Refs& refs, u32 ref0, u32 ref1)
{
    const Edge edge = {ref0, ref1};
    if (IsEdge(refs.v[0], refs.v[1], edge))
        return 0;
    if (IsEdge(refs.v[0], refs.v[2], edge))
        return 1;
    if (IsEdge(refs.v[1], refs.v[2], edge))
        return 2;
    return 0xff;
}

// 82936ae0
bool UpdateLink(u32 face0, u32 face1, u32 ref0, u32 ref1, AdjTriangle* faces, const AdjacenciesCreate& create)
{
    const u8 edge0 = FindEdge(GetRefs(face0, create.DFaces, create.WFaces), ref0, ref1);
    if (edge0 == 0xff)
        return IceError("Adjacencies::UpdateLink: invalid edge reference in first triangle", ADJACENCIES_FILE, 0x2e1);
    const u8 edge1 = FindEdge(GetRefs(face1, create.DFaces, create.WFaces), ref0, ref1);
    if (edge1 == 0xff)
        return IceError("Adjacencies::UpdateLink: invalid edge reference in second triangle", ADJACENCIES_FILE, 0x2e2);
    faces[face0].Link[edge0] = face1 | static_cast<u32>(edge1) << 30;
    faces[face1].Link[edge1] = face0 | static_cast<u32>(edge0) << 30;
    return true;
}

// 82936c88
bool CreateDatabase(AdjTriangle* faces, u32 edgeCount, const AdjEdge* edges, const AdjacenciesCreate& create)
{
    RadixSort sorter;
    u32* keys = Allocate<u32>(edgeCount, 1);
    if (!keys)
        return false;
    for (u32 i = 0; i < edgeCount; ++i)
        keys[i] = edges[i].Ref0;
    sorter.Sort(keys, edgeCount);
    for (u32 i = 0; i < edgeCount; ++i)
        keys[i] = edges[i].Ref1;
    const u32* sorted = sorter.Sort(keys, edgeCount).GetRanks();
    FreeMember(keys);

    u32 ref0 = edges[sorted[0]].Ref0;
    u32 ref1 = edges[sorted[0]].Ref1;
    u32 shared[2] = {};
    u32 count = 0;
    for (u32 i = 0; i < edgeCount; ++i)
    {
        const AdjEdge& edge = edges[sorted[i]];
        if (edge.Ref0 == ref0 && edge.Ref1 == ref1)
        {
            if (count == 2)
                return IceError("Adjacencies::CreateDatabase: can't work on non-manifold meshes.", ADJACENCIES_FILE, 0x320);
            shared[count++] = edge.Face;
            continue;
        }
        if (count == 2 && !UpdateLink(shared[0], shared[1], ref0, ref1, faces, create))
            return false;
        shared[0] = edge.Face;
        count = 1;
        ref0 = edge.Ref0;
        ref1 = edge.Ref1;
    }
    return count != 2 || UpdateLink(shared[0], shared[1], ref0, ref1, faces, create);
}
}

// 82936ed8
Adjacencies::~Adjacencies()
{
    FreeMember(Faces);
}

// 82936f70
bool Adjacencies::Init(const AdjacenciesCreate& create)
{
    if (!create.NbFaces)
        return false;
    NbFaces = create.NbFaces;
    Faces = Allocate<AdjTriangle>(NbFaces, 0xf);
    AdjEdge* edges = Faces ? Allocate<AdjEdge>(NbFaces * 3, 1) : nullptr;
    if (!edges)
        return false;

    u32 edgeCount = 0;
    for (u32 face = 0; face < NbFaces; ++face)
        AddTriangle(GetRefs(face, create.DFaces, create.WFaces), face, Faces, edgeCount, edges);
    const bool linked = CreateDatabase(Faces, edgeCount, edges, create);
    FreeMember(edges);
    if (!linked || !create.Vertices)
        return linked;

    EdgeListCreate listCreate;
    listCreate.NbFaces = create.NbFaces;
    listCreate.DFaces = create.DFaces;
    listCreate.WFaces = create.WFaces;
    listCreate.FacesToEdges = true;
    listCreate.Vertices = create.Vertices;
    listCreate.Epsilon = create.Epsilon;
    EdgeList list;
    if (!list.Init(listCreate))
        return false;
    // the edge list counts the edges as 01, 12, 20 and the links here as 01, 02, 12. a border link has every bit set and keeps its mark, its edge is active.
    static constexpr u32 EDGE_OF_LINK[3] = {0, 2, 1};
    for (u32 face = 0; face < NbFaces; ++face)
        for (u32 i = 0; i < 3; ++i)
        {
            u32& link = Faces[face].Link[i];
            if (list.GetEdgeTriangles()[face].Link[EDGE_OF_LINK[i]] & EdgeTriangle::ACTIVE_EDGE)
                link |= AdjTriangle::ACTIVE_EDGE;
            else
                link &= ~AdjTriangle::ACTIVE_EDGE;
        }
    return true;
}
}
