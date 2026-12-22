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
    Src/UnMemStack.cpp
    Src/UnWorldVolumes.cpp
    Src/UnTexture.cpp
    Src/EngineNames.cpp
    Src/UnMatrix.cpp
    Src/UnAnimNode.cpp
    Src/UnAnimNodeBlends.cpp
    Src/UnAnimNodeSequence.cpp
    Src/UnAnimNodeAim.cpp
    Src/UnAnimNodeSynch.cpp
    Src/UnAnimTree.cpp
    Src/UnMorphNodes.cpp
    Src/UnSkelControl.cpp
    Src/UnAnimUnwritten.cpp
)
target_include_directories(Engine PUBLIC Inc)
target_link_libraries(Engine PUBLIC Core)
