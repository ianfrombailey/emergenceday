# headers only until the first source file is written
add_library(OnlineSubsystemLive INTERFACE)
target_include_directories(OnlineSubsystemLive INTERFACE Inc)
target_link_libraries(OnlineSubsystemLive INTERFACE Engine)
