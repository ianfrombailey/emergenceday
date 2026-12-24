// the mesh triangles of a scene.
#include "BroadPhaseVolume.h"
#include "MeshRay.h"
#include "MeshShapeSim.h"
#include "OpcodeVolume.h"
#include "SceneQueries.h"
#include "SceneQueryScope.h"

// 829f46c8: only the shapes without a body are looked at.
void CollectMeshTriangles(Scene& scene, const NxBounds3& bounds, CoreArray<NxVec3>& corners)
{
    if (!scene.StaticShapeCount)
        return;
    const SceneQueryScope scope(scene);
    const Opcode::OrientedBox box{(bounds.max + bounds.min) * 0.5f, (bounds.max - bounds.min) * 0.5f, {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
    IceContainer touched;
    Opcode::BoxCache cache;
    cache.Touched = &touched;
    Opcode::BoxCollider collider;
    for (PxActor* const actor : scene.Framework.Actors)
    {
        if (actor->Type != PX_ACTOR_SHAPE)
            continue;
        const ShapeSim& shape = *static_cast<ShapeActor*>(actor)->OwnShape;
        if (shape.Type != NX_SHAPE_MESH)
            continue;
        NxBounds3 world;
        shape.QueryWorldBounds(world);
        if (bounds.min.x > world.max.x || world.min.x > bounds.max.x || bounds.min.y > world.max.y || world.min.y > bounds.max.y ||
            bounds.min.z > world.max.z || world.min.z > bounds.max.z)
            continue;
        const SimTriangleMesh& mesh = *static_cast<const MeshShapeSim&>(shape).Mesh;
        const NxMat34& pose = shape.GetWorldPose();
        const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(pose);
        touched.Reset();
        collider.SetFlags(0);
        if (!collider.Collide(cache, box, mesh.Model, nullptr, &toWorld) || !collider.HasContact())
            continue;
        for (u32 i = 0; i < touched.GetNbEntries(); ++i)
            for (u32 corner = 0; corner < 3; ++corner)
                corners.PushBack(pose.Multiply(mesh.Vertices[mesh.Triangles[touched.GetEntries()[i] * 3 + corner]]));
    }
}
