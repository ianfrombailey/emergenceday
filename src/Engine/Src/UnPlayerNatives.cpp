// natives of the player and the online settings.
#include "UnScenePrivate.h"
#include "UnScript.h"

// 8226fbc8: only the derived classes have a client to bind
void USessionSettingsProvider::execBindProviderClient(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, dataSourceClass);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = 0;
}

// 822a1020: whether the renderer has drawn the actor in the last frame of this player
void ULocalPlayer::execGetActorVisibility(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, testActor);
    P_FINISH;
    const std::lock_guard<std::mutex> lock(GActorVisibilityMutex);
    const FActorVisibilityHistory* const history = static_cast<const FActorVisibilityHistory*>(ActorVisibilityHistory.State);
    *static_cast<UBOOL*>(Result) = history && history->WasActorVisible(testActor);
}
