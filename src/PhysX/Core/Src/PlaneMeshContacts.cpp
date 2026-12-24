#include "ContactFunctions.h"
#include "MeshRay.h"
#include "MeshShapeSim.h"
#include "OpcodeVolume.h"

static const char PlaneMeshFile[] = NX_SOURCE_FILE("Core\\Common\\src\\ContactPlaneMesh.cpp");

// 82a1c6a8: every corner of the touched triangles that lies behind the plane is a contact.
void CollidePlaneWithMesh(ShapeSim& planeShape, ShapeSim& meshShape, ContactPair& pair, ContactContext& context)
{
    const NxPlane& plane = static_cast<PlaneShapeSim&>(planeShape).Plane;
    const SimTriangleMesh& mesh = *static_cast<MeshShapeSim&>(meshShape).Mesh;
    const NxMat34& pose = meshShape.GetWorldPose();

    Opcode::VolumeCache cache;
    cache.Touched = &context.Touched;
    Opcode::PlanesCollider collider;
    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(pose);
    if (!collider.Collide(cache, reinterpret_cast<const Opcode::Plane*>(&plane), 1, mesh.Model, &toWorld))
        NxReportError(NXE_INTERNAL_ERROR, PlaneMeshFile, 0x74, nullptr, "Opcode is not OK.");
    if (!collider.HasContact())
        return;

    context.Visited.Begin(mesh.VertexCount);
    const IceContainer& touched = *collider.GetTouched();
    for (u32 i = 0; i < touched.GetNbEntries(); ++i)
    {
        const u32 triangle = touched.GetEntries()[i];
        for (int corner = 0; corner < 3; ++corner)
        {
            const u32 vertex = mesh.Triangles[triangle * 3 + corner];
            if (!context.Visited.Add(vertex))
                continue;
            const NxVec3 point = pose.Multiply(mesh.Vertices[vertex]);
            const NxReal distance = plane.normal.Dot(point) + plane.d;
            if (distance <= 0.0f)
                pair.AddContact(&meshShape, &planeShape, point, plane.normal, mesh.Materials ? mesh.Materials[triangle] : 0xffff, planeShape.Material, distance);
        }
    }
}
