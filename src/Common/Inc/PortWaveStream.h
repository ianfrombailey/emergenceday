// the data of a long wave that stays on the disc. the mixer asks for packets, the owner reads them ahead.
#pragma once

#include <cstdint>

namespace port {

struct WaveStream {
    virtual ~WaveStream() = default;
    // the 2048 bytes of a packet. false when they are not read yet, they are asked for then
    virtual bool CopyPacket(uint32_t packet, uint8_t* to) = 0;
    // has the data of a packet read soon
    virtual void Want(uint32_t packet) = 0;

    // the wave's seek table: the count of streams, then for each the count of its packets and the first sample of each
    const uint32_t* Seek = nullptr;
    uint32_t SeekWords = 0;
    // the last header byte of each packet (how many packets of other streams follow), null for a wave of one stream
    const uint8_t* Skips = nullptr;
};

}
