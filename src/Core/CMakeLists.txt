add_library(Core STATIC
    Src/CoreClasses.cpp
    Src/UnArchive.cpp
    Src/UnClass.cpp
    Src/UnMath.cpp
    Src/UnMathNatives.cpp
    Src/UnMemory.cpp
    Src/UnMisc.cpp
    Src/UnNames.cpp
    Src/UnObj.cpp
    Src/UnPackage.cpp
    Src/UnProp.cpp
    Src/UnPropStruct.cpp
    Src/UnStruct.cpp
    Src/UnOutputDevice.cpp
    Src/UnQuatNatives.cpp
    Src/UnScript.cpp
    Src/UnState.cpp
    Src/UnStringNatives.cpp
    Src/UnTemplate.cpp
    Src/UnVectorNatives.cpp
)
target_include_directories(Core PUBLIC Inc)
target_link_libraries(Core PUBLIC Common)
