# headers only until the first source file is written
add_library(WarfareGame INTERFACE)
target_include_directories(WarfareGame INTERFACE Inc)
target_link_libraries(WarfareGame INTERFACE Engine)
