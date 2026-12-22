add_library(Engine STATIC
    Src/EngineClasses.cpp
    Src/EngineNativeStubs.cpp
    Src/EngineRegistrants.cpp
    Src/MoveUnwritten.cpp
    Src/UnController.cpp
    Src/UnControllerNatives.cpp
    Src/UnControllerSenses.cpp
    Src/UnControllerMove.cpp
    Src/UnPawn.cpp
    Src/UnPawnAdjust.cpp
    Src/UnPawnMove.cpp
    Src/UnPawnReach.cpp
    Src/UnWorldVolumes.cpp
    Src/UnActorCollision.cpp
    Src/UnActorTick.cpp
    Src/UnActorTouch.cpp
    Src/UnPhysics.cpp
    Src/UnPhysicsModes.cpp
    Src/UnPawnPhysics.cpp
    Src/UnPawnPhysicsModes.cpp
    Src/UnNavigationPoint.cpp
    Src/UnLightMap.cpp
    Src/UnClient.cpp
    Src/UnLevel.cpp
    Src/UnNetwork.cpp
    Src/UnMaterial.cpp
    Src/UnMeshComponents.cpp
    Src/UnFaceFXAsset.cpp
    Src/UnPostLoad.cpp
    Src/UnTerrain.cpp
    Src/UnModel.cpp
    Src/UnRenderResource.cpp
    Src/UnSerialize.cpp
    Src/UnShader.cpp
    Src/UnSkeletalMesh.cpp
    Src/UnStaticMesh.cpp
    Src/UnTexture.cpp
    Src/EngineNames.cpp
    Src/UnMatrix.cpp
    Src/UnAnimNode.cpp
    Src/UnAnimNodeBlends.cpp
    Src/UnAnimNodeSequence.cpp
    Src/UnAnimNodeAim.cpp
    Src/UnAnimNodeSynch.cpp
    Src/UnAnimTree.cpp
    Src/UnActorComponent.cpp
    Src/UnSkeletalComponentBones.cpp
    Src/UnSkeletalComponentUpdate.cpp
    Src/UnPrimitiveComponent.cpp
    Src/UnFaceFXSupport.cpp
    Src/UnAnimSequence.cpp
    Src/UnAnimNotify.cpp
    Src/UnMorphNodes.cpp
    Src/UnSkelControl.cpp
    Src/UnAnimUnwritten.cpp
)
target_include_directories(Engine PUBLIC Inc)
target_link_libraries(Engine PUBLIC Core)
target_include_directories(Engine PRIVATE ../FaceFX/Inc)
if(TARGET FaceFX)
    target_link_libraries(Engine PRIVATE FaceFX)
endif()
