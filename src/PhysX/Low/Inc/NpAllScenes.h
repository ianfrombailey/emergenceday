// meshes belong to the sdk and not to a scene: their calls take the lock of every scene.
#pragma once

#include "NpScene.h"

// runs body with all scenes locked. when one is busy, reports the error and returns failed.
template<class Result, class Body>
Result NpWithAllScenes(const char* file, int line, const char* function, Result failed, const Body& body)
{
    const NxArray<NpScene*>& scenes = GNpPhysicsSDK->Scenes;
    u32 locked = 0;
    // (port: as NpWriteScope, a step that this thread may end is ended first)
    while (locked < scenes.Size() && (scenes[locked]->Lock->TryLock() || (GNpSettleStep && GNpSettleStep() && scenes[locked]->Lock->TryLock())))
        ++locked;

    Result result = failed;
    if (locked == scenes.Size())
        result = body();
    else
        NxReportError(NXE_INVALID_OPERATION, file, line, 0, NX_WRITE_LOCK_MESSAGE, function);
    for (u32 i = 0; i < locked; ++i)
        scenes[i]->Lock->Unlock();
    return result;
}
