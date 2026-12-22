add_library(Core STATIC
    Src/UnMath.cpp
    Src/UnMathNatives.cpp
    Src/UnMemory.cpp
    Src/UnNames.cpp
    Src/UnOutputDevice.cpp
    Src/UnQuatNatives.cpp
    Src/UnScript.cpp
    Src/UnStringNatives.cpp
    Src/UnTemplate.cpp
    Src/UnVectorNatives.cpp
)
target_include_directories(Core PUBLIC Inc)
target_link_libraries(Core PUBLIC Common)
