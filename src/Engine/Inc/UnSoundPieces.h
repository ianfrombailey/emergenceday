#pragma once

#include "PortWaveStream.h"
#include "UnTemplate.h"

class FArchive;
class USoundNodeWave;
struct FStreamedWave;

// port: the data of a long wave in pieces. one block of several megabytes needs a hole of that size, which a full memory does not have
struct FSoundPieces {
    static constexpr INT PieceBytes = 0x8000; // whole xma packets, so that no packet lies in two pieces

    FSoundPieces() = default;
    FSoundPieces(const FSoundPieces&) = delete;
    FSoundPieces& operator=(const FSoundPieces&) = delete;
    ~FSoundPieces();

    BYTE* Head = nullptr; // the three sizes, the format and the seek table
    INT DataBytes = 0;
    TArray<BYTE*> Pieces;
    FStreamedWave* Streamed = nullptr; // a longer one, whose data stays on the disc. Pieces is empty then
};

// reads the wave's data in pieces. 0 when it is short or stored in another way, the archive is then where it was
UBOOL LoadSoundPieces(FArchive& ar, USoundNodeWave* wave);
// the pieces of a wave, the caller owns them from now on. null for a wave that has none
FSoundPieces* TakeSoundPieces(const USoundNodeWave* wave);

// memory for one piece, from the block set aside for sounds where there is one
BYTE* AllocateSoundPiece(INT bytes);
void FreeSoundPiece(BYTE* piece);

// a long wave that stays on the disc (UnSoundStream.cpp). the archive stands at its data and is moved past it. null: read it whole
FStreamedWave* OpenStreamedWave(FArchive& ar, const USoundNodeWave* wave, const BYTE* head, INT formatSize, INT seekTableSize, INT dataSize);
port::WaveStream* AsWaveStream(FStreamedWave* wave);
void DeleteStreamedWave(FStreamedWave* wave);
