// the api object of a spring between two actors.
#pragma once

#include "NpSceneLock.h"
#include "NxEffectors.h"

class SpringAndDamperEffector;

class NpSpringAndDamperEffector final : public NxSpringAndDamperEffector
{
public:
    explicit NpSpringAndDamperEffector(SpringAndDamperEffector* core) : Core(core) {}   // 829721c8
    ~NpSpringAndDamperEffector();

    SpringAndDamperEffector* GetCore() const { return Core; }                           // 829720f8

    void saveToDesc(NxSpringAndDamperEffectorDesc& desc);
    void setBodies(NxActor* body1, const NxVec3& global1, NxActor* body2, const NxVec3& global2) override;
    void setLinearSpring(NxReal distCompressSaturate, NxReal distRelaxed, NxReal distStretchSaturate, NxReal maxCompressForce,
                         NxReal maxStretchForce) override;
    void getLinearSpring(NxReal& distCompressSaturate, NxReal& distRelaxed, NxReal& distStretchSaturate, NxReal& maxCompressForce,
                         NxReal& maxStretchForce) override;
    void setLinearDamper(NxReal velCompressSaturate, NxReal velStretchSaturate, NxReal maxCompressForce,
                         NxReal maxStretchForce) override;
    void getLinearDamper(NxReal& velCompressSaturate, NxReal& velStretchSaturate, NxReal& maxCompressForce,
                         NxReal& maxStretchForce) override;

    NpSceneLock* Lock = nullptr;                        // 10
    NpSceneLock* SecondLock = nullptr;                  // 14

private:
    template<class Body>
    void Locked(const char* function, int line, const Body& body);

    SpringAndDamperEffector* Core;                      // 18
    NxActor* Actors[2] = {};                            // 1c
};
