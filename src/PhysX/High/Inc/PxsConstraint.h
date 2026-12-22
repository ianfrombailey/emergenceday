// something that holds two bodies together or limits one: it adds rows to the island its bodies are in.
#pragma once

#include "PxsSolverRow.h"

class PxsBody;

class PxsConstraint
{
public:
    virtual ~PxsConstraint() = default;
    virtual void PrepareRows(PxsSolverRows& rows, float dt) = 0;

    PxsBody* BodyA = nullptr;  // 4, null for the world
    PxsBody* BodyB = nullptr;  // 8
};
