// one use of a FaceFX actor: the animation it plays and the registers the game sets.
#pragma once

#include "FxActor.h"
#include "FxAnimPlayer.h"

namespace OC3Ent {
namespace Face {

// a node the game drives: a value reached over a time, then another one (0x28 bytes)
struct FxRegister {
    FxFaceGraphNode* Node;     // 0x00
    float Value;               // 0x04: what the node came to in the last frame
    float InterpStartValue;    // 0x08
    float FirstValue;          // 0x0c: unknown when the register is not set
    float NextValue;           // 0x10
    float RegisterValue;       // 0x14: given to the node
    float FirstInterpInverse;  // 0x18: 1 / duration, 0 for at once
    float NextInterpInverse;   // 0x1c
    float InterpStartTime;     // 0x20: unknown until the next tick
    u32 Operation;             // 0x24: the node's UserOperation
};

// a delta node's last input, kept by each instance (0x08 bytes)
struct FxDeltaValue {
    FxDeltaNode* Node;    // 0x00
    float PreviousValue;  // 0x04
};

// 0x64 bytes
class FxActorInstance : public FxNamedObject {
    // 828e9878, 828e98b8, 828e8a98 (version 0 under FxNamedObject, size 0x64, no create function). 82bd2568
    FX_DECLARE_CLASS(FxActorInstance)
public:
    // 828e9c60
    explicit FxActorInstance(FxActor* actor = nullptr);
    // 828e9790 (deleting 828e99a0): let go by the actor
    ~FxActorInstance() override;
    // 0x0c 829b9ab0 (shared empty function)
    void Serialize(FxArchive&) override {}
    // 0x10 828e8cb0: the graph's delta nodes and user values set to this instance's, before it is evaluated
    virtual void BeginFrame();
    // 0x14 828e8d30: the graph's results kept
    virtual void EndFrame();

    // 828e99f0: an actor taken, once
    void SetActor(FxActor* actor);
    // 828e8db8: the registers and the animation moved on (see FxAnimPlayer::Tick)
    u32 Tick(double appTime, float audioTime);
    // 828e8b18: the graph set to a time of an animation that is not played
    void EvaluateAnim(const FxName& animName, const FxName& groupName, float time);
    // 828e98f8: a node's register made, false when it has one
    bool AddRegister(FxFaceGraphNode* node);
    // 828e8ff8: a register sent to a value and then to another, made when it is new
    bool SetRegister(const FxName& name, u32 operation, float firstValue, float firstDuration, float nextValue,
                     float nextDuration);
    // 828e9268: a node's last value, a register made for it when it has none
    float GetRegister(const FxName& name);

    FxActor* Actor;                     // 0x08
    bool TickWhenStopped;               // 0x0c: the current time nodes go on without an animation
    FxAnimPlayer Player;                // 0x10
    FxArray<FxDeltaValue> DeltaValues;  // 0x4c
    FxArray<FxRegister> Registers;      // 0x58

private:
    FxRegister* FindRegister(const FxName& name);
};

} // namespace Face
} // namespace OC3Ent
