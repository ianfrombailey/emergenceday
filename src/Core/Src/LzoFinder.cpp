#include "LzoFinder.h"

#include <algorithm>

LzoFinder::LzoFinder(const BYTE* data, DWORD size, const LzoFinderSetup& setup)
    : Data(data), Size(size), Setup(setup), LastByte(0x100, None), LastPair(0x10000, None)
{
    const auto limit = [](DWORD value, DWORD most) { return value ? std::min(value, most) : most; };
    Setup.Window = limit(Setup.Window, Size);
    Setup.BlockSize = limit(Setup.BlockSize, Size);
    Setup.MaxLength = limit(Setup.MaxLength, None);
    Setup.GoodLength = Setup.GoodLength ? std::min(Setup.GoodLength, Setup.MaxLength) : None;
    Setup.WholeLength = Setup.WholeLength ? std::max(std::min(Setup.WholeLength, Setup.MaxLength), 2u) : None;
    Block.resize(Setup.BlockSize + 2);
    Nodes.resize(Setup.Window + 1);
}

void LzoFinder::Fill(DWORD begin)
{
    const DWORD kept = Filled > begin ? Filled - begin : 0;
    std::copy_n(Block.begin() + (Filled - kept - Begin), kept, Block.begin());
    Begin = begin;
    DWORD at = begin + kept;
    Filled = std::max(Filled, begin + std::min(Setup.BlockSize, Size - begin));
    while (at < Filled) {
        LzoMatches& found = At(at);
        Find(at, Filled - at, found);
        const DWORD end = found.Length >= Setup.WholeLength ? at + found.Length : at + 1;
        while (++at < end) {
            At(at).Length = 0;
            NodeOf(at) = FNode();
        }
    }
}

void LzoFinder::Find(DWORD at, DWORD left, LzoMatches& found)
{
    found.Length = 0;
    NodeOf(at) = FNode();
    if (at + 3 > Size)
        return;
    const BYTE* const here = Data + at;
    DWORD length = 0;
    if (Setup.MinLength == 1) {
        DWORD& last = LastByte[here[0]];
        if (Reaches(at, last)) {
            Nearest[1] = last;
            length = 1;
        }
        last = at;
    }
    DWORD& last = LastPair[here[0] | here[1] << 8];
    if (Reaches(at, last)) {
        Nearest[2] = last;
        length = Insert(at, last, std::min(Size - at, Compared));
    }
    last = at;

    length = std::min(length, left);
    if (length < Setup.MinLength)
        return;
    length = std::min(length, Setup.MaxLength);
    found.Length = length;
    for (DWORD i = 0; i < LzoMatches::Kept && length - i >= Setup.MinLength; i++)
        found.Distance[i] = at - Nearest[length - i];
    if (length == Compared)
        Lengthen(at, found, std::min(left, Setup.MaxLength));
}

// puts a place in the tree as its root. on the way down it meets the nearest match of each length.
DWORD LzoFinder::Insert(DWORD at, DWORD from, DWORD most)
{
    const BYTE* const here = Data + at;
    DWORD* below = &NodeOf(at).Below;
    DWORD* above = &NodeOf(at).Above;
    DWORD best = 2, bestBelow = 2, bestAbove = 2;
    while (Reaches(at, from)) {
        const BYTE* const there = Data + from;
        FNode& node = NodeOf(from);
        DWORD length = std::min(bestBelow, bestAbove);
        while (length < most && here[length] == there[length])
            length++;
        for (DWORD i = best + 1; i <= length; i++)
            Nearest[i] = from;
        const bool good = length > best && length >= Setup.GoodLength;
        best = std::max(best, length);
        if (length == most) {
            // takes the place of the older one
            *below = Reaches(at, node.Below) ? node.Below : None;
            *above = Reaches(at, node.Above) ? node.Above : None;
            return best;
        }
        if (there[length] < here[length]) {
            bestBelow = std::max(bestBelow, length);
            *below = from;
            if (good) {
                *above = None;
                return best;
            }
            below = &node.Above;
            from = node.Above;
        } else {
            bestAbove = std::max(bestAbove, length);
            *above = from;
            if (good) {
                *below = None;
                return best;
            }
            above = &node.Below;
            from = node.Below;
        }
    }
    *below = None;
    *above = None;
    return best;
}

void LzoFinder::Lengthen(DWORD at, LzoMatches& found, DWORD most) const
{
    const DWORD distance = found.Distance[0];
    DWORD length = found.Length;
    while (length < most && Data[at + length] == Data[at + length - distance])
        length++;
    const DWORD more = std::min(length - found.Length, LzoMatches::Kept);
    std::copy_backward(found.Distance, found.Distance + LzoMatches::Kept - more, found.Distance + LzoMatches::Kept);
    std::fill_n(found.Distance, more, distance);
    found.Length = length;
}
