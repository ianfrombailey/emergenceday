// functions the widgets call that are not written yet.
#include "UnWorld.h"
#include "UnTickable.h"
#include "UnCanvas.h"
#include "UnFullScreenMovie.h"
#include "UnUI.h"
#include "UnScene.h"

FFullScreenMovieSupport* GFullScreenMovie; // 82bd3754
void ReleasePendingResources() { NOT_DECOMPILED(0x825888d0); }
void NotifyStreamingOfLevelChange() { NOT_DECOMPILED(0); } // slot 0xc of 82be81e4
void ULevel::InitLevelRBPhys() { NOT_DECOMPILED(0x82480d98); }
void ULevel::TermLevelRBPhys(void*) { NOT_DECOMPILED(0x82481268); }

struct FSceneViewFamily;
class FViewport;
void TickTextureStreaming(FLOAT) { NOT_DECOMPILED(0x82be81e4); } // slot 0x04 of the object there
void CaptureViewportMouse(void*, UBOOL) {} // the console has no mouse
void ResumeRendering() { NOT_DECOMPILED(0x8254ffd0); }
void StartRenderingThread() { NOT_DECOMPILED(0x82445050); }
void StopRenderingThread() { NOT_DECOMPILED(0x82445138); }
FPrimitiveHashBase* CreatePrimitiveHash() { NOT_DECOMPILED(0x8256bb10); }
void* CreateRBPhysScene(const FVector&) { NOT_DECOMPILED(0x82482718); }
void DestroyRBPhysScene(void*) { NOT_DECOMPILED(0x82482c58); }
UBOOL ExecRBCommands(const TCHAR*, FOutputDevice&) { NOT_DECOMPILED(0x82483438); }
