add_library(WarfareGame STATIC
    Src/WarAI_Drone.cpp
    Src/WarAI_DroneCover.cpp
    Src/WarEvents.cpp
    Src/WarPawn.cpp
    Src/WarPawnCover.cpp
    Src/WarTurret.cpp
    Src/WarCoverLink.cpp
    Src/WarfareGameNames.cpp
    Src/WarUnwritten.cpp
    Src/WarfareGameClasses.cpp
    Src/WarfareGameNativeStubs.cpp
    Src/EmptyNatives.cpp
    Src/WarActorNatives.cpp
    Src/WarObjectNatives.cpp
    Src/WarProfileSettings.cpp
    Src/WarUINatives.cpp
    Src/WarUIActions.cpp
    Src/WarUIActionsMaps.cpp
    Src/WarUIWidgets.cpp
    Src/WarSaveGames.cpp
    Src/WarCheckpoint.cpp
    Src/WarUIScenes.cpp
    Src/WarContent.cpp
    Src/TelemetryNatives.cpp
    Src/WarfareGameNativeTargets.cpp
    Src/WarfareGameRegistrants.cpp
)
target_include_directories(WarfareGame PUBLIC Inc)
target_link_libraries(WarfareGame PUBLIC OnlineSubsystemLive)
