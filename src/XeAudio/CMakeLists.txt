add_library(XeAudio STATIC
    Src/XeAudioDevice.cpp
    Src/XeAudioEffects.cpp
    Src/XeAudioEqualizer.cpp
    Src/XeAudioSource.cpp
    Src/XeAudioXdkUnported.cpp
)
target_include_directories(XeAudio PUBLIC Inc)
target_link_libraries(XeAudio PUBLIC Engine)
