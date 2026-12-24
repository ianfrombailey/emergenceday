// the parts of a step that the low level does. each one is a task that the core waits for.
#pragma once

#include "PxdConstraint.h"

constexpr int PXD_TASK_SUCCEEDED = 2;

// a contact that began or ended in this step.
struct PxdTouch
{
    PxdHandle contact = 0;                              // 00
    void* userData = nullptr;                           // 04
};

PxdHandle PxdContactsUpdate(PxdHandle context, NxReal timeStep);                // 829efd58
PxdHandle PxdDynamicsUpdate(PxdHandle context, NxReal timeStep);                // 829acdc0
void PxdGetTouchCounts(PxdHandle context, int& began, int& ended);              // 829efd98
void PxdGetTouches(PxdHandle context, PxdTouch* began, PxdTouch* ended);        // 829efde8
int PxdTaskWait(PxdHandle task);                        // 829f4f08
void PxdTaskRelease(PxdHandle task);                    // 829f4f58
