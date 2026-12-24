add_library(UnrealScriptTest STATIC
    Src/UnrealScriptTestClasses.cpp
    Src/UnrealScriptTestNames.cpp
    Src/UnrealScriptTestNatives.cpp
    Src/UnrealScriptTestNativeStubs.cpp
    Src/UnrealScriptTestRegistrants.cpp
)
target_include_directories(UnrealScriptTest PUBLIC Inc)
target_link_libraries(UnrealScriptTest PUBLIC GameFramework)
