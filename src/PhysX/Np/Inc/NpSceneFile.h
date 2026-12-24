// the source name that the errors of the scene carry.
#pragma once

#include "NxFoundation.h"

#define SCENE_FILE NX_SOURCE_FILE("Physics\\src\\NpScene.cpp")

// runs body when nothing else holds the lock of the scene.
template<class Body>
void NpSceneImpl::Locked(const char* function, int line, const Body& body)
{
    const NpWriteScope scope(Lock);
    if (scope)
        body();
    else
        NxReportError(NXE_INVALID_OPERATION, SCENE_FILE, line, nullptr, NX_WRITE_LOCK_MESSAGE, function);
}
