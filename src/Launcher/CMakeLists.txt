add_executable(emergenceday
    Src/Main.cpp
)
# whole archives, so the game's static objects are kept even though nothing references them
target_link_libraries(emergenceday PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,Common,Core>")
target_link_libraries(emergenceday PRIVATE OnlineSubsystemLive WarfareGame)
