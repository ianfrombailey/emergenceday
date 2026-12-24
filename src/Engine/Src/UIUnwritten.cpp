// functions the widgets call that are not written yet.
#include "UnWorld.h"
#include "UnTickable.h"
#include "UnCanvas.h"
#include "UnFullScreenMovie.h"
#include "UnUI.h"
#include "UnScene.h"

FFullScreenMovieSupport* GFullScreenMovie; // 82bd3754
void (*GPlayMovieCallback)(const FString&);

struct FSceneViewFamily;
class FViewport;
void CaptureViewportMouse(void*, UBOOL) {} // the console has no mouse
