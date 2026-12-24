#include "LoadedTriangleMesh.h"

bool LoadedTriangleMesh::Load(const NxStream& stream)
{
    const bool loaded = Mesh.load(stream);
    const InternalTriangleMesh& data = Mesh.Mesh;
    VertexCount = data.NbVertices;
    TriangleCount = data.NbTriangles;
    Vertices = data.Vertices;
    Triangles = data.Triangles ? data.Triangles->Vertex : nullptr;
    Model = data.CollisionModel;
    Materials = data.Materials;
    FaceRemap = data.FaceRemap;
    Bounds = Mesh.GetBounds();
    Sphere = Mesh.GetSphere();
    GeomEpsilon = Mesh.GetGeomEpsilon();
    EdgeFlags = data.ExtraTrigData;
    HeightFieldSide = Mesh.GetHeightFieldSide();
    HeightFieldAxis = Mesh.GetHeightFieldAxis();
    return loaded;
}

NxInertiaTensor LoadedTriangleMesh::GetMassInformation() const
{
    const NxMeshMassInfo info = Mesh.getMassInfo();
    return {info.mass, info.inertia, info.center};
}

const Opcode::Adjacencies* LoadedTriangleMesh::GetAdjacency()
{
    if (!Mesh.Mesh.Adjacency)
        Mesh.Mesh.ComputeAdjacency();
    return Mesh.Mesh.Adjacency;
}

const Opcode::EdgeList* LoadedTriangleMesh::GetEdges()
{
    if (!Mesh.Mesh.Edges)
        Mesh.Mesh.ComputeEdges();
    return Mesh.Mesh.Edges;
}

const NxVec3* LoadedTriangleMesh::GetNormals()
{
    if (!Mesh.Mesh.Normals)
        Mesh.Mesh.ComputeNormals();
    return Mesh.Mesh.Normals;
}
