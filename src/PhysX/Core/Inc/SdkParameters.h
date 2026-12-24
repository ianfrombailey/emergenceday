// the store behind the parameters of the sdk.
#pragma once

#include "NxParameters.h"

// all parameters get their defaults.
void NxResetSdkParameters();                                    // 82965608 82995ef8
// the low level uses the memory and the error stream of the sdk.
void NxConnectLowLevel();                                       // in 82965608
// false for an unknown parameter and for a value that is out of its range.
bool NxSetSdkParameter(NxParameter parameter, NxReal value);    // 829651a8
NxReal NxGetSdkParameter(NxParameter parameter);                // 82965288
