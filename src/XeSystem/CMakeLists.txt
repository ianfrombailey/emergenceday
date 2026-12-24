add_library(XeSystem STATIC
    Src/EndianSwap.cpp
    Src/KernelCalls.cpp
    Src/XeSystemXdkUnported.cpp
)
target_include_directories(XeSystem PUBLIC Inc)
target_link_libraries(XeSystem PUBLIC Common)
