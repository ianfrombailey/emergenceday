#include "PxcContactMesh.h"

// 82a9a408
bool PxcContactPlaneConvex(const PxcGeometry&, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams&)
{
    const auto& mesh = *static_cast<const PxcConvexMesh*>(b.Mesh);
    const PxcMat34 toPlane = PxcMat34::From(PxcToLocal(poseA, poseB));
    const PxcMat34 plane = PxcMat34::From(poseA);
    bool any = false;
    for (u32 i = 0; i < mesh.VertexCount; ++i)
    {
        const PxcVec3 point = toPlane.Transform(ToPxc(mesh.Vertices[i]));
        if (point.x > 0.0f)
            continue;
        contacts.Add(plane.Transform(point), PxcScale(plane.X, -1.0f), point.x, 0, 0);
        any = true;
    }
    return any;
}

// 82a9a0f0
bool PxcContactPlaneMesh(const PxcGeometry&, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params)
{
    const auto& mesh = *static_cast<const InternalTriangleMesh*>(b.Mesh);
    PxcContactCache& cache = *params.Cache;
    const PxcVec3 normal = PxcAxisX(poseA.q);
    const float distance = -PxcDot(normal, poseA.p);
    Opcode::Plane plane;
    plane.Normal = {normal.x, normal.y, normal.z};
    plane.Distance = distance;
    const Opcode::Matrix4x4 world = ToMatrix(poseB);
    if (!cache.Planes.Collide(cache.PlanesQuery, &plane, 1, mesh.CollisionModel, &world) || !cache.Planes.HasContact())
        return false;
    const PxcMat34 toWorld = PxcMat34::From(poseB);
    const IceContainer& touched = *cache.Planes.GetTouched();
    cache.ReserveStamps(mesh.NbVertices);
    const u32 stamp = cache.NextStamp();
    bool any = false;
    for (u32 i = 0; i < touched.GetNbEntries(); ++i)
    {
        for (const u32 index : mesh.Triangles[touched.GetEntries()[i]].Vertex)
        {
            // triangles share their vertices, each one gives a contact at most
            if (cache.Stamps[index] == stamp)
                continue;
            cache.Stamps[index] = stamp;
            const PxcVec3 point = toWorld.Transform(ToPxc(mesh.Vertices[index]));
            const float separation = PxcDot(point, normal) + distance;
            if (separation > 0.0f)
                continue;
            contacts.Add(point, PxcScale(normal, -1.0f), separation, 0, touched.GetEntries()[i]);
            any = true;
        }
    }
    return any;
}
