add_executable(emergenceday
    Src/BinkXdkUnported.cpp
    Src/FullScreenMovieBink.cpp
    Src/LaunchEngineLoop.cpp
    Src/Main.cpp
    Src/SplashScreen.cpp
    Src/SystemMemory.cpp
)
target_include_directories(emergenceday PRIVATE Inc)
# whole archives, so the game's static objects are kept even though nothing references them
target_link_libraries(emergenceday PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,Common,Core>")
target_link_libraries(emergenceday PRIVATE OnlineSubsystemLive UnrealScriptTest WarfareGame XeAudio XeDrv Bink)
