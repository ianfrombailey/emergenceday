add_library(XeVoiceCodec STATIC
    Src/BitPack.cpp
    Src/CodecTables.cpp
    Src/Decoder.cpp
    Src/Dsp.cpp
    Src/Encoder.cpp
    Src/LevelControl.cpp
    Src/PitchSearch.cpp
    Src/Quantize.cpp
    Src/VoiceCodec.cpp
)
target_compile_features(XeVoiceCodec PUBLIC cxx_std_17)
# fused operations are written out where the original has them.
target_compile_options(XeVoiceCodec PRIVATE -ffp-contract=off)
target_include_directories(XeVoiceCodec PUBLIC Inc)
