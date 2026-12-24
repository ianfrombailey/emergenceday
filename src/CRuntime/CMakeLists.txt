add_library(CRuntime STATIC
    Src/ArrayFunctions.cpp
    Src/ExceptionFrame.cpp
    Src/MachineFrameUnported.cpp
    Src/OpenFile.cpp
    Src/OpenFileUnported.cpp
)
target_include_directories(CRuntime PUBLIC Inc)
target_link_libraries(CRuntime PUBLIC Common)
