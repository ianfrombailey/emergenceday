#include "PxdStep.h"

#include "PxdObjects.h"

namespace
{
PxdTask* GetTask(PxdHandle task) { return PxdGetContextOf(task)->GetTask(task); }
}

// 829efe38
PxdHandle PxdContextCreate(int type)
{
    PxdContextObject* context = PxdCreateContextObject(type);
    return context ? context->GetHandle() : 0;
}

// 829efe88
void PxdContextRelease(PxdHandle context)
{
    if (PxdContextObject* object = PxdGetContext(context))
        PxdReleaseContextObject(object);
    else
        PxdReportError(1, "Invalid Handle: %s\n", "PxdContextDestroy");
}

// 829efee0
void PxdContextSetSubTaskCallback(PxdHandle context, PxdTaskCallback callback, void* user)
{
    if (PxdContextObject* object = PxdGetContext(context))
        object->SetSubTaskCallback(callback, user);
    else
        PxdReportError(1, "Invalid Handle: %s\n", "PxdContextSetSubTaskCallback");
}

// 829ace00
void PxdContextSetFloat(PxdHandle context, int parameter, NxReal value)
{
    if (parameter == PXD_CONTEXT_BOUNCE_THRESHOLD)
        PxdGetContext(context)->SetBounceThreshold(value);
    else
        PxdReportError(1, "Invalid handle/type combination: %s", "PxdDynamicsSetFloat");
}

// 829efd58
PxdHandle PxdContactsUpdate(PxdHandle context, NxReal timeStep) { return PxdGetContext(context)->UpdateContacts(timeStep); }

// 829acdc0
PxdHandle PxdDynamicsUpdate(PxdHandle context, NxReal timeStep) { return PxdGetContext(context)->UpdateDynamics(timeStep); }

// 829efd98
void PxdGetTouchCounts(PxdHandle context, int& began, int& ended) { PxdGetContext(context)->GetTouchCounts(began, ended); }

// 829efde8
void PxdGetTouches(PxdHandle context, PxdTouch* began, PxdTouch* ended) { PxdGetContext(context)->GetTouches(began, ended); }

// 829f4f08
int PxdTaskWait(PxdHandle task) { return GetTask(task)->Wait(); }

// 829f4f58
void PxdTaskRelease(PxdHandle task) { GetTask(task)->Release(); }
