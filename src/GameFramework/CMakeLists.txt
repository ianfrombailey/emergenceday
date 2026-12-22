add_library(GameFramework STATIC
    Src/GameFrameworkClasses.cpp
    Src/GameFrameworkNativeStubs.cpp
    Src/GameFrameworkRegistrants.cpp
)
target_include_directories(GameFramework PUBLIC Inc)
target_link_libraries(GameFramework PUBLIC Engine)
