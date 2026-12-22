// the controls that change single bones after the animation.
#include "Decomp.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnScript.h"

// 823f8478
void USkelControlBase::SetSkelControlActive(UBOOL bActive)
{
    for (USkelControlBase* control = this;; control = control->NextControl) {
        control->StrengthTarget = bActive ? 1.f : 0.f;
        control->BlendTimeToGo = bActive ? control->BlendInTime : control->BlendOutTime;
        if (!(control->BlendTimeToGo > 0.f)) {
            control->ControlStrength = control->StrengthTarget;
            control->BlendTimeToGo = 0.f;
        }
        if (!control->NextControl || !control->bPropagateSetActive)
            return;
    }
}

// 82263d60
void USkelControlBase::execSetSkelControlActive(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bActive);
    P_FINISH;
    SetSkelControlActive(bActive);
}

// 82263e10
void USkelControlBase::execSetSkelControlStrength(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newStrength);
    P_GET_FLOAT(blendTime);
    P_FINISH;
    const FLOAT strength = newStrength < 0.f ? 0.f : newStrength < 1.f ? newStrength : 1.f;
    const FLOAT time = blendTime >= 0.f ? blendTime : 0.f;
    if (StrengthTarget != strength || time < BlendTimeToGo) {
        StrengthTarget = strength;
        BlendTimeToGo = time;
        if (!(time > 0.f)) {
            ControlStrength = strength;
            BlendTimeToGo = 0.f;
        }
    }
}
