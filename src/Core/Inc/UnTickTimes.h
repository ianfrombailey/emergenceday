// dev aid: with EDAY_TICK_TIMES=1 the time of each script function and of each class of actor and component in the tick, without what is
// timed inside it, printed every 300 ticks with the longest first
#pragma once
#include "UnClass.h"

extern bool GTimesTicks;

struct FTickTime {
    explicit FTickTime(const UObject* what) : What(GTimesTicks ? what : nullptr)
    {
        if (What)
            Begin();
    }
    ~FTickTime()
    {
        if (What)
            End();
    }
    void Begin();
    void End();

    const UObject* What;
    FTickTime* Outer = nullptr;
    QWORD Start = 0, Inner = 0;
};

void ReportTickTimes();
// before objects are freed: the times are kept by their addresses
void ForgetTickTimes();
