add_library(FaceFX STATIC
    Src/FxMemory.cpp
    Src/FxString.cpp
    Src/FxObject.cpp
    Src/FxArchive.cpp
    Src/FxNamedObject.cpp
    Src/FxAnimCurve.cpp
    Src/FxAnimSet.cpp
    Src/FxBone.cpp
    Src/FxLinkFn.cpp
    Src/FxFaceGraphNode.cpp
    Src/FxFaceGraph.cpp
    Src/FxUnrealNodes.cpp
    Src/FxMasterBoneList.cpp
    Src/FxPhonemeMap.cpp
    Src/FxAnimPlayer.cpp
    Src/FxActor.cpp
    Src/FxActorInstance.cpp
    Src/FxSDK.cpp
)
target_include_directories(FaceFX PUBLIC Inc)
target_link_libraries(FaceFX PUBLIC Common)
