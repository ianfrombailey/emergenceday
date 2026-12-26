// port: decoder for xma2, the xbox 360 audio codec dare's sound data uses. xma is wma pro frames in
// 2048 byte packets. the decoding follows ffmpeg's wmaprodec.c, so this file and Xma.cpp are LGPL 2.1 or later.
#pragma once

#include <cstdint>
#include <vector>

namespace port {

class XmaDecoder {
public:
    static constexpr uint32_t PacketSize = 2048;
    static constexpr uint32_t SamplesPerFrame = 512;
    // samples trimmed from the start of a wave (encoder delay)
    static constexpr uint32_t Delay = 64;

    // one xma stream has one or two channels
    XmaDecoder(uint32_t channels, uint32_t sampleRate);
    ~XmaDecoder();
    // copies the whole decoding state, so a copy can resume from the same point (used for loops)
    XmaDecoder(const XmaDecoder& other);
    XmaDecoder& operator=(const XmaDecoder& other);

    // forget everything decoded so far, for a new wave or a seek to a block start
    void Reset();
    // a start at a packet in the middle of a wave: the first frame decoded only primes the overlap and no delay is trimmed
    void ResetMidStream();
    // decodes one packet and appends its samples to out, interleaved, in [-1, 1]
    void DecodePacket(const uint8_t* packet, std::vector<float>& out);
    // after the last packet: appends the samples still held back by the overlap
    void Flush(std::vector<float>& out);

    // from the next block on: blocks made at half their length from the lower half of their tones (half the band, about
    // half the transform's work), for a voice too quiet to tell
    void SetCoarse(bool coarse);

    uint32_t GetChannels() const;

private:
    struct State;
    State* S;
};

}
