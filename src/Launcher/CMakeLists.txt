add_executable(emergenceday
    Src/FullScreenMovieBink.cpp
    Src/LaunchEngineLoop.cpp
    Src/Main.cpp
    Src/SplashScreen.cpp
    Src/SystemMemory.cpp
)
target_include_directories(emergenceday PRIVATE Inc)
if(VITA)
    include("${VITASDK}/share/vita.cmake" REQUIRED)
    target_link_libraries(emergenceday PRIVATE
        # whole archives, so the game's static objects are kept even though nothing references them
        -Wl,--whole-archive Common Core -Wl,--no-whole-archive
        -Wl,--start-group OnlineSubsystemLive UnrealScriptTest WarfareGame XeAudio XeDrv Bink PortHost PortGfx Port -Wl,--end-group
        # whole, so libstdc++ sees pthread and its threads and mutexes work instead of being no-ops
        -Wl,--whole-archive pthread -Wl,--no-whole-archive)
    return()
endif()
# whole archives, so the game's static objects are kept even though nothing references them
target_link_libraries(emergenceday PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,Common,Core>")
target_link_libraries(emergenceday PRIVATE OnlineSubsystemLive UnrealScriptTest WarfareGame XeAudio XeDrv Bink PortHost PortGfx)
