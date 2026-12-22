add_library(FaceFX STATIC
    Src/FxMemory.cpp
    Src/FxString.cpp
    Src/FxObject.cpp
    Src/FxArchive.cpp
    Src/FxNamedObject.cpp
    Src/FxAnimCurve.cpp
    Src/FxAnimSet.cpp
    Src/FxFaceGraph.cpp
    Src/FxSDK.cpp
)
target_include_directories(FaceFX PUBLIC Inc)
target_link_libraries(FaceFX PUBLIC Common)
