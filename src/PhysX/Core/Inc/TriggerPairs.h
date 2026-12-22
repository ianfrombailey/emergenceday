// the shapes that touch a trigger in this step and in the one before.
#pragma once

#include "CoreArray.h"

class ContactContext;
class ShapeSim;

struct TriggerPair
{
    ShapeSim* Trigger;
    ShapeSim* Other;
};

struct TriggerEvent
{
    ShapeSim* Trigger;                                  // 00
    ShapeSim* Other;                                    // 04
    u32 Status;                                         // 08: a NX_TRIGGER_ON_ value
};

class TriggerPairs
{
public:
    void Add(const TriggerPair* pairs, u32 count);
    // the shape goes away, its pairs of the last step are forgotten.
    void RemoveShape(const ShapeSim* shape);
    // compares the two steps, the pairs of this step become the previous ones.
    void Update(CoreArray<TriggerEvent>& events);

private:
    CoreArray<TriggerPair> Lists[2];                    // 08, 1c
    CoreArray<TriggerPair>* Previous = &Lists[0];       // 00
    CoreArray<TriggerPair>* Current = &Lists[1];        // 04
};
