add_library(XeDrv STATIC
    Src/UnForceFeedback.cpp
    Src/UnXenonClient.cpp
    Src/UnXenonSocket.cpp
    Src/UnXenonThreads.cpp
    Src/UnXenonViewport.cpp
)
target_include_directories(XeDrv PUBLIC Inc)
target_link_libraries(XeDrv PUBLIC Engine)
