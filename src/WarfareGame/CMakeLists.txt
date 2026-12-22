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
    Src/WarfareGameRegistrants.cpp
)
target_include_directories(WarfareGame PUBLIC Inc)
target_link_libraries(WarfareGame PUBLIC OnlineSubsystemLive)
