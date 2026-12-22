// the rows the solver works on. each one holds two bodies apart in one direction, or in a plane for the joint types.
#pragma once

#include "PxcArray.h"

struct PxsSolverBody;
struct PxsSolverRow;
struct PxsContactPatch;

// told about every row when an island is solved.
class PxsRowFeedback
{
public:
    virtual void Update(const PxsSolverRow& row) = 0;

protected:
    ~PxsRowFeedback() = default;
};

enum PxsRowType : u8
{
    PXS_ROW_CONTACT = 1,
    PXS_ROW_JOINT = 2,
    PXS_ROW_JOINT_ANISOTROPIC = 3,
    PXS_ROW_AXIS = 4,
    PXS_ROW_ANGULAR = 5,
    PXS_ROW_FRICTION = 6,
};

// 80 bytes. LinearA and LinearB are the direction, for the joint types the point on each body. AngularA and AngularB are the arms or
// the directions of the angular part, for the joint types the impulse in the plane and the rotation of the joint.
struct PxsSolverRow
{
    PxcVec3 LinearA;                      // 0
    float Bias;                           // c, the velocity to reach. static friction of the joint types
    PxcVec3 LinearB;                      // 10
    float Response;                       // 1c, inverse mass seen by a contact. second static friction of type 3
    PxcVec3 AngularA;                     // 20
    float Friction;                       // 2c, the relaxed response of a contact
    PxcQuat AngularB;                     // 30, a contact has x, y, z. w is the dynamic friction of type 6
    PxcVec3 ResponseA;                    // 40
    PxsContactPatch* Patch;               // 4c, contact types
    float Friction2;                      // 4c, joint types
    PxcVec3 ResponseB;                    // 50, the bias in the axes of the joint for its types
    float Impulse;                        // 5c
    float Impulse2;                       // 60, the ratio of the frictions in type 3
    float MaxForce;                       // 64
    float MinForce;                       // 68
    u8 Type;                              // 6c
    u8 Enabled;                           // 6d
    u8 Iterations;                        // 6e
    u8 Remaining;                         // 6f, rows that follow in the same block
    PxsSolverBody* BodyA;                 // 70
    PxsSolverBody* BodyB;                 // 74
    float BounceVelocity;                 // 78
    PxsRowFeedback* Feedback;             // 7c

    float GetRelativeVelocity() const;
};

// the rows of one thread.
class PxsSolverRows
{
public:
    PxsSolverRows() = default;
    ~PxsSolverRows() { PxcAlignedFree(Rows); }
    PxsSolverRows(const PxsSolverRows&) = delete;
    PxsSolverRows& operator=(const PxsSolverRows&) = delete;

    void Begin(u32 capacity, PxsSolverBody* world);
    // a cleared row between two bodies, null stands for the world.
    PxsSolverRow& Add(PxsRowType type, PxsSolverBody* bodyA, PxsSolverBody* bodyB);
    u32 GetSize() const { return Size; }
    PxsSolverRow& operator[](u32 i) { return Rows[i]; }

private:
    void Grow();

    u32 Size = 0;                    // 4
    u32 Capacity = 0;                // 8
    PxsSolverBody* World = nullptr;  // c
    PxsSolverRow* Rows = nullptr;    // 10
};
