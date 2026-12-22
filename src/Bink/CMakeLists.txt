add_library(Bink STATIC
    Src/AudioDecode.cpp
    Src/Background.cpp
    Src/Bink.cpp
    Src/Blocks.cpp
    Src/Bundles.cpp
    Src/Fft.cpp
    Src/FileReader.cpp
    Src/Planes.cpp
    Src/RadMemory.cpp
    Src/XAudioSound.cpp
)
target_include_directories(Bink PUBLIC Inc)
target_link_libraries(Bink PUBLIC Common)
