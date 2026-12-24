// the functions of the pair table that need more than a volume test. numbers are console offsets.
#pragma once

#include "CollisionDispatch.h"

// a trigger pair remembers in its cache what decided the last question.
bool SphereOverlapsConvex(ShapeSim& sphere, ShapeSim& convex, OverlapCache& cache, ContactContext& context);    // 82a1a8e8
bool BoxOverlapsConvex(ShapeSim& box, ShapeSim& convex, OverlapCache& cache, ContactContext& context);          // 82a15718
bool CapsuleOverlapsConvex(ShapeSim& capsule, ShapeSim& convex, OverlapCache& cache, ContactContext& context);  // 82a0fde8
bool ConvexOverlapsConvex(ShapeSim& a, ShapeSim& b, OverlapCache& cache, ContactContext& context);               // 82a0aae8
bool ConvexOverlapsHeightField(ShapeSim& convex, ShapeSim& heightField, OverlapCache& cache, ContactContext& context);   // 82a07c60
bool PlaneOverlapsConvex(ShapeSim& plane, ShapeSim& convex, OverlapCache& cache, ContactContext& context);      // 82a1cd58
bool PlaneOverlapsMesh(ShapeSim& plane, ShapeSim& mesh, OverlapCache& cache, ContactContext& context);          // 82a1c378

void CollidePlaneWithWheel(ShapeSim& plane, ShapeSim& wheel, ContactPair& pair, ContactContext& context);       // 82a1d7d0
// a sphere, a box or a capsule.
void CollideShapeWithWheel(ShapeSim& shape, ShapeSim& wheel, ContactPair& pair, ContactContext& context);       // 82a1dec0, 82a1e5b8
void CollideWheelWithConvex(ShapeSim& wheel, ShapeSim& convex, ContactPair& pair, ContactContext& context);     // 82a1efa0
void CollideWheelWithMesh(ShapeSim& wheel, ShapeSim& mesh, ContactPair& pair, ContactContext& context);         // 82a1f690
void CollidePlaneWithMesh(ShapeSim& plane, ShapeSim& mesh, ContactPair& pair, ContactContext& context);         // 82a1c6a8

// a mesh that is a height field is solid on one side. the other meshes are left to the low level.
void CollideSphereWithMesh(ShapeSim& sphere, ShapeSim& mesh, ContactPair& pair, ContactContext& context);       // 82a19508
void CollideBoxWithMesh(ShapeSim& box, ShapeSim& mesh, ContactPair& pair, ContactContext& context);             // 82a14798
void CollideCapsuleWithMesh(ShapeSim& capsule, ShapeSim& mesh, ContactPair& pair, ContactContext& context);     // 82a0e6d0
void CollideConvexWithMesh(ShapeSim& convex, ShapeSim& mesh, ContactPair& pair, ContactContext& context);       // 82a62d88
void CollideMeshes(ShapeSim& a, ShapeSim& b, ContactPair& pair, ContactContext& context);                      // 82a077c0
