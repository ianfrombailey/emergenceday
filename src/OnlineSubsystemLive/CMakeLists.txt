add_library(OnlineSubsystemLive STATIC
    Src/OnlineSubsystemLiveClasses.cpp
    Src/OnlineSubsystemLiveNames.cpp
    Src/OnlineSubsystemLiveNativeStubs.cpp
    Src/OnlineSubsystemLiveRegistrants.cpp
    Src/UnLiveBeacon.cpp
    Src/UnLiveKernel.cpp
    Src/UnLivePacket.cpp
    Src/UnLiveProfiles.cpp
    Src/UnLiveSessions.cpp
    Src/UnLiveStats.cpp
    Src/UnLiveTasks.cpp
    Src/UnLiveTick.cpp
    Src/UnOnlinePlayers.cpp
    Src/UnOnlineSubsystemLiveNatives.cpp
    Src/UnOnlineVoice.cpp
    Src/UnVinceOnlineSubsystem.cpp
)
target_include_directories(OnlineSubsystemLive PUBLIC Inc)
target_link_libraries(OnlineSubsystemLive PUBLIC UnrealScriptTest XeVoice)
