# headers only until the first source file is written
add_library(Engine INTERFACE)
target_include_directories(Engine INTERFACE Inc)
target_link_libraries(Engine INTERFACE Core)
