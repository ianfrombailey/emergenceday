add_library(XeVoice STATIC
    Src/VoiceAdpcm.cpp
    Src/VoiceChatStream.cpp
    Src/VoiceCodecStages.cpp
    Src/VoiceEffects.cpp
    Src/VoiceEngine.cpp
    Src/VoiceJitterBuffer.cpp
    Src/VoiceMicrophone.cpp
    Src/VoicePackets.cpp
    Src/VoiceResampler.cpp
    Src/VoiceTalkers.cpp
    Src/XeVoiceXdkUnported.cpp
)
target_include_directories(XeVoice PUBLIC Inc)
target_include_directories(XeVoice PRIVATE Src)
target_link_libraries(XeVoice PUBLIC XeAudio PRIVATE XeVoiceCodec)
