#include "LzoCompress.h"
#include "LzoWriter.h"

#include <cstring>
#include <vector>

namespace {

using namespace LzoFormat;

constexpr INT MinMatch = 3;
constexpr INT Tail = 13;             // no match begins in the last bytes

DWORD Scramble(DWORD value) { return value * 0x21 >> 5; }

// where to remember a place, from the bytes there
struct FastSlots {
    static constexpr DWORD Count = 0x200;
    static DWORD First(const BYTE* p) { return Scramble((p[1] ^ p[2] << 5) << 3 ^ p[0]) & 0x1ff; }
    static DWORD Second(DWORD first) { return first ^ 0x1ff; }
};

struct DefaultSlots {
    static constexpr DWORD Count = 0x8000;
    static DWORD First(const BYTE* p) { return Scramble(((p[3] << 6 ^ p[2]) << 5 ^ p[1]) << 5 ^ p[0]) & 0x7fff; }
    static DWORD Second(DWORD first) { return (first & 0x7ff) ^ 0x401f; }
};

// 82557dc8, 8255ce98: writes matches as they are found and returns how many bytes at the end are left.
// places are 16 bits. the original takes them from the address, here they count from the start of the data.
template<class Slots>
INT WriteMatches(LzoWriter& writer, const BYTE* data, INT size)
{
    std::vector<WORD> places(Slots::Count);
    const auto find = [&](INT at, DWORD slot, INT& distance) {
        distance = static_cast<WORD>(at - places[slot]);
        places[slot] = static_cast<WORD>(at);
        return distance && distance <= FarDistance && distance <= at;
    };
    // a far match of only 3 bytes does not pay
    const auto pays = [&](INT at, INT distance) { return distance <= NearDistance || data[at - distance + 3] == data[at + 3]; };

    INT done = 0;
    INT at = 4;
    while (at < size - Tail) {
        const DWORD slot = Slots::First(data + at);
        INT distance;
        bool found = find(at, slot, distance);
        if (found && !pays(at, distance))
            found = find(at, Slots::Second(slot), distance) && pays(at, distance);
        if (!found || memcmp(data + at - distance, data + at, MinMatch)) {
            // goes faster through data that does not repeat
            const INT waiting = at - done;
            at += waiting < 18 ? 1 : waiting < 31 ? 2 : 3;
            continue;
        }
        writer.Literals(data + done, at - done);
        INT length = MinMatch;
        while (at + length < size && data[at - distance + length] == data[at + length])
            length++;
        writer.Match(distance, length);
        at += length;
        done = at;
    }
    return size - done;
}

} // namespace

INT LzoCompress(BYTE* packed, const BYTE* data, INT size, ELzoSearch search)
{
    LzoWriter writer(packed);
    INT left = size;
    if (size > Tail)
        left = search == LZO_SearchFast ? WriteMatches<FastSlots>(writer, data, size) : WriteMatches<DefaultSlots>(writer, data, size);
    const BYTE* rest = data + size - left;
    if (!writer.Size() && left && left <= 0xee)
        writer.FirstLiterals(rest, left);
    else
        writer.Literals(rest, left);
    writer.End();
    return writer.Size();
}
