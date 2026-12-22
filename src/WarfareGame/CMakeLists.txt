add_library(WarfareGame STATIC
    Src/WarfareGameClasses.cpp
)
target_include_directories(WarfareGame PUBLIC Inc)
target_link_libraries(WarfareGame PUBLIC OnlineSubsystemLive)
