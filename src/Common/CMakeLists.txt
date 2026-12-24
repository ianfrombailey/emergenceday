add_library(Common STATIC
    Src/Crt.cpp
    Src/Decomp.cpp
    Src/Stages.cpp
)
target_include_directories(Common PUBLIC Inc)
