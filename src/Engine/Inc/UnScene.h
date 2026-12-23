// what components need from the renderer: the scene and the drawn object of a skeletal mesh.
#pragma once

#include "UnRenderResource.h"

class UWorld;

// the lists of what is drawn. more calls are known only by their slot.
class FSceneInterface {
public:
    virtual void AddPrimitive(UPrimitiveComponent* primitive) = 0;    // 0x00
    virtual void RemovePrimitive(UPrimitiveComponent* primitive) = 0; // 0x04
    virtual void AddLight(ULightComponent* light) = 0;               // 0x08
    virtual void RemoveLight(ULightComponent* light) = 0;            // 0x0c
    virtual void AddSceneCapture(USceneCaptureComponent* capture) = 0;    // 0x10
    virtual void RemoveSceneCapture(USceneCaptureComponent* capture) = 0; // 0x14
    virtual UWorld* GetWorld() = 0;                                   // 0x28
};
inline FSceneInterface* GetScene(const UActorComponent* component) { return static_cast<FSceneInterface*>(component->Scene); }

// the side of a skeletal mesh component that belongs to the renderer
class FSkeletalMeshObject : public FDeferredCleanupInterface {
public:
    INT MinDesiredLODLevel = 0;  // 0x04, the lod the last frame wanted
    FLOAT MaxDistanceFactor = 0; // 0x08, the biggest size on screen of the last frame

    virtual ~FSkeletalMeshObject() = default;
    void FinishCleanup() override { delete this; }
    virtual void ReleaseResources() = 0; // 0x0c
    virtual void Update(INT lodIndex, USkeletalMeshComponent* component, const TArray<FActiveMorph>& activeMorphs) = 0; // 0x10
};
inline FSkeletalMeshObject* GetMeshObject(const USkeletalMeshComponent* component) { return static_cast<FSkeletalMeshObject*>(component->MeshObject); }
