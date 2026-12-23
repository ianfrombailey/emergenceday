// functions the widgets call that are not written yet.
#include "UnWorld.h"
#include "UnTickable.h"
#include "UnCanvas.h"
#include "UnFullScreenMovie.h"
#include "UnUI.h"

void UPlayerInput::ResetInput() { NOT_DECOMPILED(0x82384e78); }
void DrawTile(FCanvas*, FLOAT, FLOAT, FLOAT, FLOAT, FLOAT, FLOAT, FLOAT, FLOAT, const FMaterialInstance*) { NOT_DECOMPILED(0x823286f8); }
UBOOL IsInRenderingThread() { NOT_DECOMPILED(0x82445210); }
FFullScreenMovieSupport* GFullScreenMovie; // 82bd3754
void FlushRenderingCommands() { NOT_DECOMPILED(0x824453f8); }
void NotifyStreamingOfLevelChange() { NOT_DECOMPILED(0); } // slot 0xc of 82be81e4
void ULevel::IncrementalUpdateComponents(INT) { NOT_DECOMPILED(0x8243ffd8); }
void ULevel::InitLevelRBPhys() { NOT_DECOMPILED(0x82480d98); }
void ULevel::TermLevelRBPhys(void*) { NOT_DECOMPILED(0x82481268); }

TArray<FTickable*> FTickable::Objects; // 82c0c974, UWorld::Tick 823ceab8 goes through it
FTickable::FTickable() { Objects.AddItem(this); }

// 821bce20
FTickable::~FTickable()
{
    for (INT i = Objects.Num() - 1; i >= 0; i--)
        if (Objects(i) == this)
            Objects.Remove(i);
}
void UAudioDevice::Flush(FSceneInterface*) { NOT_DECOMPILED(0x822e4538); }
