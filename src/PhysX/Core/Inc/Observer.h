// objects that are told when a body goes away.
#pragma once

#include "CoreArray.h"

class Observable;

constexpr int OBSERVED_OBJECT_DELETED = 0x100;

class Observer
{
public:
    virtual void OnObservedEvent(int event, Observable* object) = 0;

protected:
    ~Observer() = default;
};

class Observable
{
public:
    // 82905a50
    void AddObserver(Observer* observer) { Observers.PushBack(observer); }
    // 829059a8
    void RemoveObserver(Observer* observer)
    {
        for (u32 i = 0; i < Observers.Size(); ++i)
        {
            if (Observers[i] != observer)
                continue;
            Observers.ReplaceWithLast(i);
            if (Observers.Size() == 0)
                OnLastObserverRemoved();
            return;
        }
    }

protected:
    ~Observable() = default;
    virtual void OnLastObserverRemoved() {}

    CoreArray<Observer*> Observers;                     // 04
};
