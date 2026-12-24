// finds the time inside a step where two fast shapes meet and stops their bodies there. number is the console offset.
#pragma once

#include "SkeletonVolume.h"

class Body;
class Scene;
class ShapeSim;
struct Pose;

class ContinuousCollider
{
public:
    // a shape with a skeleton against a mesh or a convex shape.
    void CollideWithTriangles(ShapeSim& moving, ShapeSim& other);
    // both shapes have skeletons.
    void CollideSkeletons(ShapeSim& a, ShapeSim& b);

private:
    // all give the part of the step until the contact, NX_MAX_REAL without one.
    // the bodies first move and then turn, or the other way round. the second motion starts at the new pose.
    NxReal MoveIntoTriangles(ShapeSim& moving, ShapeSim& other, bool isSecond, NxReal part);
    NxReal TurnIntoTriangles(ShapeSim& moving, ShapeSim& other, bool isSecond, NxReal part);
    NxReal MoveSkeletons(ShapeSim& a, ShapeSim& b, bool isSecond, NxReal part);
    NxReal TurnSkeletons(ShapeSim& a, ShapeSim& b, bool isSecond, NxReal part);

    // the first meeting of the two volumes, as a part of the motion. 1 without one, then nothing is written.
    // two edges give no point. the normal looks against the direction or out of the face.
    NxReal Sweep(const NxVec3& direction, const NxVec3& motion, NxVec3& point, NxVec3& normal) const;     // 82a263d8

    // fills Moving with the skeletons of the shape that the scene lets touch the other one. the pose is the one of the mass frame.
    void SetMoving(const Pose& pose, const Body& body, ShapeSim& shape, const NxVec3& direction, const ShapeSim& other);     // 82a20d38

    // the first meeting of Moving with triangles of a mesh or a convex shape, given like the one of Sweep. the volume, the direction
    // and the motion are in the frame of the shape, a result is in the world.
    NxReal SweepTriangles(const ShapeSim& shape, const u32* triangles, u32 count, const NxVec3& direction, const NxVec3& motion, NxVec3& point,
                          NxVec3& normal) const;        // 82a23a10

    // fills Placed with the skeletons of the shape, the pose is the one of the mass frame.
    void SetPlaced(const Pose& pose, const Body& body, ShapeSim& shape);                    // 82a208e0
    // the triangles in the world. an edge or a vertex outside of the bounds is not used.
    void SetPlacedTriangles(const ShapeSim& shape, const NxBounds3& bounds, const u32* triangles, u32 count);       // 82a216f8
    // the first meeting of Placed, which turns, with PlacedTriangles. nothing is written without one.
    void SweepTurn(NxReal& time, NxVec3& point, NxVec3& normal);                            // 82a28938

    // the same for a second skeleton in PlacedTriangles, with every part of it in use.
    void SweepSkeletonTurn(NxReal& time, NxVec3& point, NxVec3& normal);                    // 82a2b318

    MovingSkeletonVolume Moving;
    PlacedSkeletonVolume Placed;                        // 34
    PlacedSkeletonVolume PlacedTriangles;               // 68
    NxVec3 Rotation;                                    // 9c: the angle times the axis
    NxVec3 Center;                                      // a8
    NxVec3 Axis;                                        // b4
    NxReal Angle = 0.0f;                                // c0
};
