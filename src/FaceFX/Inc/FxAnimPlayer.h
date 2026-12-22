// what plays one of an actor's animations on its face graph.
#pragma once

#include "FxAnimSet.h"

namespace OC3Ent {
namespace Face {

class FxActor;

enum FxPlayState {
    PS_Starting = 0,   // told by a player that reports its ends, one tick before it plays
    PS_StartAudio = 1, // told by the tick that passes time 0
    PS_Playing = 2,
    PS_Ending = 3,     // told by a player that reports its ends, one tick before it stops
    PS_Stopped = 4,
};

// 0x3c bytes, vtable 82055608
class FxAnimPlayer {
public:
    // 828e9cd0
    explicit FxAnimPlayer(FxActor* actor = nullptr);
    // 828e9d98 (deleting 828e9ec0, global delete)
    virtual ~FxAnimPlayer() {}

    // 82a3c468 (shared)
    void SetActor(FxActor* actor) { Actor = actor; }
    // 828e9eb8
    void SetReportEnds(bool report) { ReportEnds = report; }
    // 828ea448: an animation of a group started (the one playing stopped first), false when there is none.
    // startAtZero skips what lies before time 0.
    bool Play(const FxName& animName, const FxName& groupName, bool startAtZero);
    // 828e9de0
    void Stop();
    // 828e9f10: the graph's nodes and bone weights set for a time: the audio's when it is not negative, else the
    // time since the start. an animation at its end is stopped, unless the audio goes on.
    u32 Tick(double appTime, float audioTime);
    // 828ea2b0: the graph's nodes and bone weights set for a time of the animation
    void EvaluateAt(float time);

    FxActor* Actor;                // 0x04
    FxName GroupName;              // 0x08
    FxName AnimName;               // 0x0c
    FxAnim* Anim;                  // 0x10
    double StartTime;              // 0x14: the application's, unknown (-2^31) until the first tick
    double Unknown1C;              // 0x1c: only reset
    double Unknown24;              // 0x24: only reset
    float CurrentTime;             // 0x2c
    float StartOffset;             // 0x30: how far before time 0 the animation starts
    bool Started;                  // 0x34: past time 0
    bool ReportEnds;               // 0x35
    bool StartAtZero;              // 0x36
    u32 State;                     // 0x38

private:
    void Reset();
    // inlined: the graph's values and bone weights before the animation gives its own
    void Prepare();
};

} // namespace Face
} // namespace OC3Ent
