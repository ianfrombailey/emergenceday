// what the sdk tells about two actors that touch, and the reader for the points where they do.
#pragma once

#include "NxMath.h"

class NxActor;
class NxShape;

// bits of a shape pair in the stream.
constexpr u32 STREAM_HAS_FEATURES = 0x4;
constexpr u32 STREAM_HAS_FORCES = 0x80;

// what the api tells the game about a pair.
struct NxContactPair
{
    NxActor* actors[2];                                 // 00
    const u32* stream;                                  // 08
    NxVec3 sumNormalForce;                              // 0c
    NxVec3 sumFrictionForce;                            // 18
};

class NxUserContactReport
{
public:
    virtual void onContactNotify(NxContactPair& pair, u32 events) = 0;                  // 00

protected:
    ~NxUserContactReport() = default;
};

enum NxContactPairFlag : u32
{
    NX_IGNORE_PAIR = 0x1,
    NX_NOTIFY_ON_START_TOUCH = 0x2,
    NX_NOTIFY_ON_END_TOUCH = 0x4,
    NX_NOTIFY_ON_TOUCH = 0x8,
    NX_NOTIFY_ALL = 0xfe,
};

// goes through the shape pairs of a stream, their patches with one normal each and the points of those. the engine has it inline in 82579710.
class NxContactStreamIterator
{
public:
    explicit NxContactStreamIterator(const u32* stream) : Next(stream), PairsLeft(stream ? *Next++ : 0) {}

    bool goNextPair();
    bool goNextPatch();
    bool goNextPoint();
    NxShape* getShape(u32 index) const { return Shapes[index]; }
    const NxVec3& getPatchNormal() const { return Normal; }
    const NxVec3& getPoint() const { return Point; }
    NxReal getSeparation() const { return Separation; }

private:
    template<class T> void Read(T& value);

    const u32* Next;
    u32 PairsLeft;
    u32 PatchesLeft = 0;
    u32 PointsLeft = 0;
    u32 Format = 0;
    NxShape* Shapes[2] = {};
    NxVec3 Normal;
    NxVec3 Point;
    NxReal Separation = 0.0f;
};
