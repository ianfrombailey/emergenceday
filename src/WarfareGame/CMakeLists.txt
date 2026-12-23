add_library(WarfareGame STATIC
    Src/WarAI_Drone.cpp
    Src/WarAI_DroneCover.cpp
    Src/WarEvents.cpp
    Src/WarPawn.cpp
    Src/WarPawnCover.cpp
    Src/WarfareGameNames.cpp
    Src/WarUnwritten.cpp
    Src/WarfareGameClasses.cpp
    Src/WarfareGameNativeStubs.cpp
    Src/EmptyNatives.cpp
    Src/WarActorNatives.cpp
    Src/WarObjectNatives.cpp
    Src/WarProfileSettings.cpp
    Src/TelemetryNatives.cpp
    Src/WarfareGameNativeTargets.cpp
    Src/WarfareGameRegistrants.cpp
)
target_include_directories(WarfareGame PUBLIC Inc)
target_link_libraries(WarfareGame PUBLIC OnlineSubsystemLive)
