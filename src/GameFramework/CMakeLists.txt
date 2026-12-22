add_library(GameFramework STATIC
    Src/GameFrameworkClasses.cpp
)
target_include_directories(GameFramework PUBLIC Inc)
target_link_libraries(GameFramework PUBLIC Engine)
