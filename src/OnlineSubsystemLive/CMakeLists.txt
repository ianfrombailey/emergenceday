add_library(OnlineSubsystemLive STATIC
    Src/OnlineSubsystemLiveClasses.cpp
)
target_include_directories(OnlineSubsystemLive PUBLIC Inc)
target_link_libraries(OnlineSubsystemLive PUBLIC GameFramework)
