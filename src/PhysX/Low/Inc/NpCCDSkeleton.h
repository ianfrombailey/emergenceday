// api object of a ccd skeleton, counted by the shapes that use it.
#pragma once

#include "Decomp.h"

class NpCCDSkeleton;

class CCDSkeleton
{
public:
    virtual NpCCDSkeleton* GetNpSkeleton() const = 0;   // 08

protected:
    ~CCDSkeleton() = default;
};

class NpCCDSkeleton
{
public:
    virtual ~NpCCDSkeleton() = default;

    u32 RefCount = 0;               // 04
    CCDSkeleton* Core = nullptr;    // 08
};
