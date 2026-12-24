// what the raycasts of the mesh shapes share.
#pragma once

#include "ContactCore.h"
#include "OpcodeRay.h"

#include <cmath>

// the context of this thread, until the end of the scope.
class ScopedContactContext
{
public:
    explicit ScopedContactContext(ContactCore& core) : Core(core), Context(core.AcquireContext()) {}
    ~ScopedContactContext() { Core.ReleaseContext(Context); }
    ScopedContactContext(const ScopedContactContext&) = delete;
    ScopedContactContext& operator=(const ScopedContactContext&) = delete;
    ContactContext* operator->() const { return Context; }

private:
    ContactCore& Core;
    ContactContext* Context;
};

inline Opcode::Matrix4x4 ToRowVectorMatrix(const NxMat34& pose)
{
    Opcode::Matrix4x4 matrix;
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 3; ++column)
            matrix.m[row][column] = pose.M.m[column][row];
    matrix.m[0][3] = matrix.m[1][3] = matrix.m[2][3] = 0.0f;
    matrix.m[3][0] = pose.t.x;
    matrix.m[3][1] = pose.t.y;
    matrix.m[3][2] = pose.t.z;
    matrix.m[3][3] = 1.0f;
    return matrix;
}

inline void NormalizeUnlessZero(NxVec3& v)
{
    const NxReal length = std::sqrt(v.Dot(v));
    if (length != 0.0f)
        v *= 1.0f / length;
}
