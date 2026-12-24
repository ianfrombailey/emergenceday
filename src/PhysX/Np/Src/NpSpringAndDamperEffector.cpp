#include "NpSpringAndDamperEffector.h"

#include "Body.h"
#include "NpActor.h"
#include "SpringAndDamperEffector.h"

#define EFFECTOR_FILE NX_SOURCE_FILE("Physics\\src\\NpSpringAndDamperEffector.cpp")

template<class Body>
void NpSpringAndDamperEffector::Locked(const char* function, int line, const Body& body)
{
    const NpWriteScope scope(Lock);
    if (scope)
        body();
    else
        NxReportError(NXE_INVALID_OPERATION, EFFECTOR_FILE, line, nullptr, NX_WRITE_LOCK_MESSAGE, function);
}

// 82971b80
NpSpringAndDamperEffector::~NpSpringAndDamperEffector() { Core->Release(); }

// 82971cc8
void NpSpringAndDamperEffector::saveToDesc(NxSpringAndDamperEffectorDesc& desc)
{
    Locked("NpSpringAndDamperEffector::saveToDesc", 0x22, [&] {
        SpringAndDamperState state;
        Core->SaveToDesc(state);
        desc.body1 = Actors[0];
        desc.body2 = Actors[1];
        desc.pos1 = state.position[0];
        desc.pos2 = state.position[1];
        const SpringAndDamperParameters& p = state.parameters;
        desc.springDistCompressSaturate = p.distCompressSaturate;
        desc.springDistRelaxed = p.distRelaxed;
        desc.springDistStretchSaturate = p.distStretchSaturate;
        desc.springMaxCompressForce = p.maxCompressForce;
        desc.springMaxStretchForce = p.maxStretchForce;
        desc.damperVelCompressSaturate = p.velCompressSaturate;
        desc.damperVelStretchSaturate = p.velStretchSaturate;
        desc.damperMaxCompressForce = p.dampMaxCompressForce;
        desc.damperMaxStretchForce = p.dampMaxStretchForce;
    });
}

// 82971da0
void NpSpringAndDamperEffector::setBodies(NxActor* body1, const NxVec3& global1, NxActor* body2, const NxVec3& global2)
{
    Locked("NpSpringAndDamperEffector::setBodies", 0x2c, [&] {
        const auto getBody = [](NxActor* actor) {
            BodyCore* body = actor ? actor->GetBody() : nullptr;
            return body ? body->GetSimulationBody() : nullptr;
        };
        Core->SetBodies(getBody(body1), global1, getBody(body2), global2);
        Actors[0] = body1;
        Actors[1] = body2;
    });
}

// 82971ea8
void NpSpringAndDamperEffector::setLinearSpring(NxReal distCompressSaturate, NxReal distRelaxed, NxReal distStretchSaturate,
                                                NxReal maxCompressForce, NxReal maxStretchForce)
{
    Locked("NpSpringAndDamperEffector::setLinearSpring", 0x38, [&] {
        Core->SetLinearSpring(distCompressSaturate, distRelaxed, distStretchSaturate, maxCompressForce, maxStretchForce);
    });
}

// 829720b8
void NpSpringAndDamperEffector::getLinearSpring(NxReal& distCompressSaturate, NxReal& distRelaxed, NxReal& distStretchSaturate,
                                                NxReal& maxCompressForce, NxReal& maxStretchForce)
{
    Core->GetLinearSpring(distCompressSaturate, distRelaxed, distStretchSaturate, maxCompressForce, maxStretchForce);
}

// 82971fb8
void NpSpringAndDamperEffector::setLinearDamper(NxReal velCompressSaturate, NxReal velStretchSaturate, NxReal maxCompressForce,
                                                NxReal maxStretchForce)
{
    Locked("NpSpringAndDamperEffector::setLinearDamper", 0x3e, [&] {
        Core->SetLinearDamper(velCompressSaturate, velStretchSaturate, maxCompressForce, maxStretchForce);
    });
}

// 829720d0
void NpSpringAndDamperEffector::getLinearDamper(NxReal& velCompressSaturate, NxReal& velStretchSaturate, NxReal& maxCompressForce,
                                                NxReal& maxStretchForce)
{
    Core->GetLinearDamper(velCompressSaturate, velStretchSaturate, maxCompressForce, maxStretchForce);
}
