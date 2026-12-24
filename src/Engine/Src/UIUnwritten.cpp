// functions the widgets call that are not written yet.
#include "UnWorld.h"
#include "UnTickable.h"
#include "UnCanvas.h"
#include "UnFullScreenMovie.h"
#include "UnUI.h"
#include "UnScene.h"

FFullScreenMovieSupport* GFullScreenMovie; // 82bd3754
void (*GPlayMovieCallback)(const FString&);
void InitGameRBPhys() { NOT_DECOMPILED(0x82482458); }
void ReleasePendingResources() { NOT_DECOMPILED(0x825888d0); }
void ULevel::InitLevelRBPhys() { NOT_DECOMPILED(0x82480d98); }
void ULevel::TermLevelRBPhys(void*) { NOT_DECOMPILED(0x82481268); }

struct FSceneViewFamily;
class FViewport;
void CaptureViewportMouse(void*, UBOOL) {} // the console has no mouse
void* CreateRBPhysScene(const FVector&) { NOT_DECOMPILED(0x82482718); }
void DestroyRBPhysScene(void*) { NOT_DECOMPILED(0x82482c58); }
UBOOL ExecRBCommands(const TCHAR*, FOutputDevice&) { NOT_DECOMPILED(0x82483438); }
