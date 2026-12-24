// what the scene queries share.
#pragma once

#include "ContactCore.h"
#include "Scene.h"

// holds the lock of the shapes and the caches of the thread.
class SceneQueryScope
{
public:
    explicit SceneQueryScope(Scene& scene) : OwnerScene((scene.ShapeLock.Lock(), scene)), Context(*scene.Contacts->AcquireContext()) {}
    ~SceneQueryScope()
    {
        OwnerScene.Contacts->ReleaseContext(&Context);
        OwnerScene.ShapeLock.Unlock();
    }
    SceneQueryScope(const SceneQueryScope&) = delete;
    SceneQueryScope& operator=(const SceneQueryScope&) = delete;

    Scene& OwnerScene;
    ContactContext& Context;
};

constexpr u32 STATIC_PRUNING_TYPES = 1u << PRUNING_STATIC;
constexpr u32 DYNAMIC_PRUNING_TYPES = 0xe;

inline u32 PruningTypes(u32 shapes)
{
    return (shapes & NX_STATIC_SHAPES ? STATIC_PRUNING_TYPES : 0) | (shapes & NX_DYNAMIC_SHAPES ? DYNAMIC_PRUNING_TYPES : 0);
}

inline Opcode::OrientedBox ToOrientedBox(const NxBox& box)
{
    const auto axis = [&](int i) { return NxVec3{box.rot.m[0][i], box.rot.m[1][i], box.rot.m[2][i]}; };
    return {box.center, box.extents, {axis(0), axis(1), axis(2)}};
}
