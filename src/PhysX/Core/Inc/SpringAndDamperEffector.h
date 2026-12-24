// a spring and a damper between two bodies.
#pragma once

#include "Observer.h"
#include "Pose.h"

class Body;
class Scene;

// console offsets, shared with the descriptor of the public interface.
struct SpringAndDamperParameters
{
    NxReal distCompressSaturate = 0.0f;                 // 4c
    NxReal distRelaxed = 0.0f;                          // 50
    NxReal distStretchSaturate = 0.0f;                  // 54
    NxReal maxCompressForce = 0.0f;                     // 58
    NxReal maxStretchForce = 0.0f;                      // 5c
    NxReal velCompressSaturate = 0.0f;                  // 60
    NxReal velStretchSaturate = 0.0f;                   // 64
    NxReal dampMaxCompressForce = 0.0f;                 // 68
    NxReal dampMaxStretchForce = 0.0f;                  // 6c
};

struct SpringAndDamperState
{
    Body* body[2];
    NxVec3 position[2];                                 // in the world
    SpringAndDamperParameters parameters;
};

class Effector : public Observer, public CoreObject
{
public:
    explicit Effector(Scene* scene) : OwnerScene(scene) {}
    virtual ~Effector();

    Scene* GetScene() const { return OwnerScene; }
    void SetApiObject(void* object) { ApiObject = object; }
    void* GetApiObject() const { return ApiObject; }
    void SetBodies(Body* body0, Body* body1);
    // applies the forces of one step.
    void Update() { Apply(Bodies[0], Bodies[1]); }
    void OnObservedEvent(int event, Observable* object) override;

    Effector* Next = nullptr;                           // 20: in the scene

protected:
    virtual void Apply(Body* body0, Body* body1) = 0;

    Scene* OwnerScene;                                  // 24
    void* ApiObject = nullptr;                          // 28
    Body* Bodies[2] = {};                               // 2c
};

class SpringAndDamperEffector final : public Effector
{
public:
    using Effector::Effector;

    void Release() { delete this; }                     // 829b9340
    void SaveToDesc(SpringAndDamperState& state) const;
    void SetBodies(Body* body0, const NxVec3& position0, Body* body1, const NxVec3& position1);
    void GetBodies(Body*& body0, NxVec3& position0, Body*& body1, NxVec3& position1) const;
    void SetLinearSpring(NxReal distCompressSaturate, NxReal distRelaxed, NxReal distStretchSaturate,
                         NxReal maxCompressForce, NxReal maxStretchForce);
    void GetLinearSpring(NxReal& distCompressSaturate, NxReal& distRelaxed, NxReal& distStretchSaturate,
                         NxReal& maxCompressForce, NxReal& maxStretchForce) const;
    void SetLinearDamper(NxReal velCompressSaturate, NxReal velStretchSaturate, NxReal maxCompressForce,
                         NxReal maxStretchForce);
    void GetLinearDamper(NxReal& velCompressSaturate, NxReal& velStretchSaturate, NxReal& maxCompressForce,
                         NxReal& maxStretchForce) const;

    NxReal GetSpringForce(NxReal distance) const;
    NxReal GetDamperForce(NxReal velocity) const;

private:
    void Apply(Body* body0, Body* body1) override;

    NxVec3 LocalPosition[2];                            // 34
    SpringAndDamperParameters P;                        // 4c
};
