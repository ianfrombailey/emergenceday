// the parts of a step that the low level does. each one is a task that the core waits for.
#pragma once

#include "PxdTaskCallback.h"
#include "PxdConstraint.h"

constexpr int PXD_TASK_SUCCEEDED = 2;

// a contact that began or ended in this step.
struct PxdTouch
{
    PxdHandle contact = 0;                              // 00
    void* userData = nullptr;                           // 04
};

constexpr int PXD_CONTEXT_BOUNCE_THRESHOLD = 1;

// 0 when all contexts are used.
PxdHandle PxdContextCreate(int type);                   // 829efe38
void PxdContextRelease(PxdHandle context);              // 829efe88
void PxdContextSetSubTaskCallback(PxdHandle context, PxdTaskCallback callback, void* user);    // 829efee0
void PxdContextSetFloat(PxdHandle context, int parameter, NxReal value);       // 829ace00
PxdHandle PxdContactsUpdate(PxdHandle context, NxReal timeStep);                // 829efd58
PxdHandle PxdDynamicsUpdate(PxdHandle context, NxReal timeStep);                // 829acdc0
void PxdGetTouchCounts(PxdHandle context, int& began, int& ended);              // 829efd98
void PxdGetTouches(PxdHandle context, PxdTouch* began, PxdTouch* ended);        // 829efde8
int PxdTaskWait(PxdHandle task);                        // 829f4f08
void PxdTaskRelease(PxdHandle task);                    // 829f4f58
