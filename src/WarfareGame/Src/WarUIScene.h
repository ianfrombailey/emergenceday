// what the menus and scenes of the game share.
#pragma once

#include "UnClass.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"

inline UGameUISceneClient* GetSceneClient()
{
    if (!GEngine || !GEngine->GameViewport || !GEngine->GameViewport->UIController)
        return nullptr;
    return GEngine->GameViewport->UIController->SceneClient;
}

inline UBOOL IsMap(const TCHAR* name) { return appStricmp(*static_cast<UGameEngine*>(GEngine)->LastURL.Map, name) == 0; }

template <class Parms>
void CallEvent(UObject* object, const TCHAR* name, Parms& parms)
{
    object->ProcessEvent(object->FindFunctionChecked(FName(name)), &parms);
}

inline void CallEvent(UObject* object, const TCHAR* name) { object->ProcessEvent(object->FindFunctionChecked(FName(name)), nullptr); }
