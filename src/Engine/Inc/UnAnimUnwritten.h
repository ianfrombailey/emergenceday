// what the animation code needs from other parts that are not written yet.
#pragma once

#include "EngineClasses.h"

// the world info of the running world: GWorld at 82bfa09c, its persistent level, the first actor
AWorldInfo* GetWorldInfo();

// UAudioDevice::CreateComponent and UAudioComponent::Play
UAudioComponent* CreateAudioComponent(USoundCue* cue, void* scene, AActor* owner, UBOOL bPlay, UBOOL bStopWhenOwnerDestroyed);
void PlayAudioComponent(UAudioComponent* component);

// UWorld::RBPhysScene at 0x158
void* GetWorldPhysScene();
// NxScene::releaseCloth (slot 0x144) of the scene 82579560 finds by index. false when the scene is gone.
UBOOL ReleaseCloth(void* cloth, INT sceneIndex, UBOOL bHardwareScene);
void StopAudioComponent(UAudioComponent* component);
// makes the animations of a set known to the face of an asset
void MountFaceFXAnimSet(UFaceFXAsset* asset, UFaceFXAnimSet* animSet);
