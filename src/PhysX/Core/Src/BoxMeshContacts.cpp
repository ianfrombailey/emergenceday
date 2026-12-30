// a box against a mesh that is a height field.
#include "ContactFunctions.h"
#include "MeshRay.h"
#include "MeshTriangle.h"
#include "OpcodeVolume.h"

static PxcVec3 ToPxc(const NxVec3& v) { return {v.x, v.y, v.z}; }

// 82a461d0: the point of the first segment that is nearest to the second. both are given as start and direction.
static NxVec3 ClosestPointOnSegment(const NxVec3& start0, const NxVec3& along0, const NxVec3& start1, const NxVec3& along1)
{
    const auto clamp = [](NxReal value) { return value < 0.0f ? 0.0f : value > 1.0f ? 1.0f : value; };
    const NxVec3 offset = start1 - start0;
    const NxReal a00 = along0.Dot(along0), a11 = along1.Dot(along1), a01 = along0.Dot(along1);
    const NxReal b0 = along0.Dot(offset), b1 = along1.Dot(offset);
    NxReal s = clamp((b0 * a11 - b1 * a01) / (a11 * a00 - a01 * a01));
    const NxReal t = (s * a01 - b1) / a11;
    if (t < 0.0f)
        s = clamp(b0 / a00);
    else if (t > 1.0f)
        s = clamp((b0 + a01) / a00);
    return start0 + along0 * s;
}

void CollideEdgeWithMeshEdge(ContactPair& pair, ShapeSim& shape, MeshShapeSim& meshShape, u32 triangle, const NxSegment& edge, const NxSegment& meshEdge,
                             const NxVec3& up)
{
    float depth;
    PxcVec3 meeting;
    if (!PxcSweepEdgeSegment(ToPxc(edge.p0), ToPxc(edge.p1), ToPxc(up), ToPxc(meshEdge.p0), ToPxc(meshEdge.p1), depth, meeting))
        return;
    // port: an edge that lies almost along the way out gives a depth that is only rounding. the two cannot be further apart than this
    if (depth > std::fmax(up.Dot(meshEdge.p0), up.Dot(meshEdge.p1)) - std::fmin(up.Dot(edge.p0), up.Dot(edge.p1)) + 0.02f)
        return;
    const NxVec3 point = ClosestPointOnSegment(edge.p0, edge.p1 - edge.p0, meshEdge.p0, meshEdge.p1 - meshEdge.p0);
    NxVec3 normal = UnitOrZero((edge.p0 - edge.p1).Cross(meshEdge.p0 - meshEdge.p1));
    if (normal.Dot(up) < 0.0f)
        normal = -normal;
    AddTriangleContact(pair, shape, meshShape, *meshShape.Mesh, triangle, point, normal, -depth);
}

namespace
{
const char BoxMeshFile[] = NX_SOURCE_FILE("Core\\Common\\src\\ContactBoxMeshICE.cpp");

// 82a13dc8: the only touched triangle, when nothing of the box gets over an edge.
bool CollideInsideTriangle(BoxShapeSim& boxShape, MeshShapeSim& meshShape, u32 index, ContactPair& pair)
{
    const MeshTriangle triangle = GetWorldTriangle(*meshShape.Mesh, meshShape.GetWorldPose(), index);
    const NxBox box = boxShape.GetBox();
    if (!triangle.HoldsSphere(box.center, std::sqrt(box.extents.Dot(box.extents))))
        return false;
    const NxPlane plane = triangle.GetPlane();
    NxVec3 corners[8];
    NxComputeBoxPoints(box, corners);
    for (const NxVec3& corner : corners)
    {
        const NxReal separation = plane.normal.Dot(corner) + plane.d;
        if (separation < 0.0f)
            pair.AddContact(&boxShape, &meshShape, corner, plane.normal, 0xffff, 0xffff, separation);
    }
    return true;
}

// 82a13030: corners of the box in the triangles, corners of the triangles in the box, then edges against edges.
void CollideTriangles(ContactContext& context, const IceContainer& touched, BoxShapeSim& boxShape, MeshShapeSim& meshShape, ContactPair& pair)
{
    constexpr NxReal EDGE_TOLERANCE = 0.01f;
    static const u32 edgeBits[3] = {0x1, 0x4, 0x2};     // 8207a430

    SimTriangleMesh& mesh = *meshShape.Mesh;
    const NxMat34& pose = meshShape.GetWorldPose();
    const NxBox box = boxShape.GetBox();
    NxVec3 corners[8], cornerNormals[8];
    NxComputeBoxPoints(box, corners);
    NxComputeBoxVertexNormals(box, cornerNormals);
    const NxU32* boxEdges = NxGetBoxEdges();

    const NxVec3 up = GetWayOut(mesh);
    const NxVec3 localDown = box.rot.MultiplyByTranspose(-up);
    const NxVec3* normals = mesh.GetNormals();

    context.Visited.Begin(mesh.VertexCount);
    u32 usedCorners = 0;
    for (u32 i = 0; i < touched.GetNbEntries(); ++i)
    {
        const u32 index = touched.GetEntries()[i];
        const MeshTriangle triangle = GetWorldTriangle(mesh, pose, index);
        const NxPlane plane = triangle.GetPlane();
        for (u32 corner = 0; corner < 8; ++corner)
        {
            if (usedCorners & 1u << corner || plane.normal.Dot(cornerNormals[corner]) >= 0.0f)
                continue;
            const NxReal separation = plane.normal.Dot(corners[corner]) + plane.d;
            if (separation >= 0.0f || !triangle.IsUnderPoint(corners[corner], mesh.HeightFieldAxis))
                continue;
            AddTriangleContact(pair, boxShape, meshShape, mesh, index, corners[corner], plane.normal, separation);
            usedCorners |= 1u << corner;
        }

        for (int corner = 0; corner < 3; ++corner)
        {
            const u32 vertex = mesh.Triangles[index * 3 + corner];
            const NxVec3& point = triangle.Corners[corner];
            if (context.Visited.Contains(vertex) || !NxBoxContainsPoint(box, point))
                continue;
            // from the corner down to the side of the box.
            float enter, leave;
            const NxVec3 local = box.rot.MultiplyByTranspose(point - box.center);
            if (PxcRayBounds(ToPxc(-box.extents), ToPxc(box.extents), ToPxc(local), ToPxc(localDown), enter, leave) == -1)
                continue;
            AddTriangleContact(pair, boxShape, meshShape, mesh, index, point - up * std::fabs(leave), pose.M.Multiply(normals[vertex]), -leave);
            context.Visited.Add(vertex);
        }

        const u32 edgeFlags = mesh.EdgeFlags[index];
        for (int boxEdge = 0; boxEdge < 12; ++boxEdge)
        {
            NxVec3 start = corners[boxEdges[boxEdge * 2]], end = corners[boxEdges[boxEdge * 2 + 1]];
            const NxVec3 longer = UnitOrZero(end - start) * EDGE_TOLERANCE;
            start = start - longer;
            end += longer;
            for (int edge = 0; edge < 3; ++edge)
            {
                if (edgeFlags & edgeBits[edge])
                    continue;
                const NxVec3& a = triangle.Corners[edge];
                const NxVec3& b = triangle.Corners[(edge + 1) % 3];
                CollideEdgeWithMeshEdge(pair, boxShape, meshShape, index, {start, end}, {a, b}, up);
            }
        }
    }
}
}

// 82a14798
void CollideBoxWithMesh(ShapeSim& a, ShapeSim& b, ContactPair& pair, ContactContext& context)
{
    BoxShapeSim& boxShape = static_cast<BoxShapeSim&>(a);
    MeshShapeSim& meshShape = static_cast<MeshShapeSim&>(b);
    const SimTriangleMesh& mesh = *meshShape.Mesh;
    if (mesh.HeightFieldAxis == SimTriangleMesh::NO_AXIS)
        return;

    const NxBox box = boxShape.GetBox();
    Opcode::OrientedBox volume{box.center, box.extents, {}};
    for (int axis = 0; axis < 3; ++axis)
        volume.Axes[axis] = box.rot.GetColumn(axis);
    Opcode::BoxCache cache;
    cache.Touched = &context.Touched;
    Opcode::BoxCollider collider;
    collider.SetFlags(Opcode::VolumeCollider::NO_PRIMITIVE_TESTS);
    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(meshShape.GetWorldPose());
    if (!collider.Collide(cache, volume, mesh.Model, nullptr, &toWorld))
    {
        NxReportError(NXE_INTERNAL_ERROR, BoxMeshFile, 0x2e4, nullptr, "Opcode is not OK.");
        return;
    }
    if (!collider.HasContact())
        return;
    const IceContainer& touched = *collider.GetTouched();
    if (touched.GetNbEntries() == 1 && CollideInsideTriangle(boxShape, meshShape, touched.GetEntries()[0], pair))
        return;
    CollideTriangles(context, touched, boxShape, meshShape, pair);
}
