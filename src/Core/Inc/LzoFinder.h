// finds the nearest match of every length at each place of a block
#pragma once

#include "UnMemory.h"

#include <vector>

struct LzoMatches {
    static constexpr DWORD Kept = 8;

    // of a match that is this long, Length at the most. short ones take the place of the last that is kept.
    DWORD Index(DWORD length) const { return Length - length < Kept ? Length - length : Kept - 1; }
    DWORD DistanceOf(DWORD length) const { return Distance[Index(length)]; }

    DWORD Length = 0;
    DWORD Distance[Kept] = {}; // of Length, Length - 1 and so on
};

struct LzoFinderSetup {
    DWORD BlockSize = 0;     // 0: all of the data
    DWORD Window = 0;        // the farthest distance, 0: all of the data
    DWORD MinLength = 2;
    DWORD MaxLength = ~0u;
    DWORD GoodLength = 0;    // stops the search, 0: never
    DWORD WholeLength = 0;   // nothing begins inside of such a match, 0: never
};

class LzoFinder {
public:
    LzoFinder(const BYTE* data, DWORD size, const LzoFinderSetup& setup);

    // the matches from this place to End(). keeps what the last block found from here on.
    void Fill(DWORD begin);

    DWORD End() const { return Filled; }
    LzoMatches& At(DWORD at) { return Block[at - Begin]; }
    const LzoMatches& At(DWORD at) const { return Block[at - Begin]; }

private:
    static constexpr DWORD None = ~0u;
    static constexpr DWORD Compared = 0x400; // the tree is sorted by this many bytes

    // the bytes at a place are sorted between those of its two branches
    struct FNode {
        DWORD Below = None;
        DWORD Above = None;
    };

    bool Reaches(DWORD at, DWORD from) const { return from != None && at - from <= Setup.Window; }
    FNode& NodeOf(DWORD at) { return Nodes[at % Nodes.size()]; }
    void Find(DWORD at, DWORD left, LzoMatches& found);
    DWORD Insert(DWORD at, DWORD from, DWORD most);
    void Lengthen(DWORD at, LzoMatches& found, DWORD most) const;

    const BYTE* const Data;
    const DWORD Size;
    LzoFinderSetup Setup;
    DWORD Begin = 0;
    DWORD Filled = 0;
    std::vector<LzoMatches> Block;
    std::vector<FNode> Nodes;
    std::vector<DWORD> LastByte; // the last place of each byte
    std::vector<DWORD> LastPair; // and of each two bytes, the root of their tree
    DWORD Nearest[Compared + 1]; // the place of the match for each length
};
