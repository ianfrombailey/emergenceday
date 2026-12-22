// components that change while they are in a scene.
#pragma once

#include <utility>

#include "EngineClasses.h"

// takes a component out while its values change and puts it back at the end
struct FComponentReattachContext {
    UActorComponent* Component = nullptr;
    void* Scene = nullptr;
    AActor* Owner = nullptr;

    // 821bf208
    explicit FComponentReattachContext(UActorComponent* component)
    {
        if ((!component->bAttached && component->IsValidComponent()) || !component->Scene)
            return;
        Component = component;
        if (component->bAttached)
            component->Detach();
        std::swap(Owner, component->Owner);
        std::swap(Scene, component->Scene);
    }
    // 821bf2c8
    ~FComponentReattachContext()
    {
        if (!Component || !Component->IsValidComponent())
            return;
        if (Component->bAttached)
            Component->Detach();
        Component->Scene = Scene;
        Component->Owner = Owner;
        Component->Attach();
    }
};
