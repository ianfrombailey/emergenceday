// how the low level starts a part of a step, or waits for all of them.
#pragma once

#include "PxcFoundation.h"

enum PxdTaskOp : s32
{
    PXD_TASK_RUN = 0,   // call function(data), now or on another thread
    PXD_TASK_WAIT = 1,  // return when everything that was started is done
};

using PxdTaskFunction = void (*)(void* data);
using PxdTaskCallback = void (*)(s32 op, PxdTaskFunction function, void* data, void* user);
