// writes the pieces of the lzo1x format
#pragma once

#include "UnMemory.h"

#include <cstring>

namespace LzoFormat {
constexpr INT NearDistance = 0x800; // a match of up to 8 bytes takes 2 bytes
constexpr INT MiddleDistance = 0x4000;
constexpr INT FarDistance = 0xbfff;
}

class LzoWriter {
public:
    explicit LzoWriter(BYTE* packed) : Packed(packed), Out(packed) {}

    INT Size() const { return static_cast<INT>(Out - Packed); }

    void Literals(const BYTE* data, INT count)
    {
        if (!count)
            return;
        if (count <= 3 && Out != Packed)
            AddTo(2, count);
        else
            LongLiterals(count);
        Copy(data, count);
    }

    // up to 238 bytes at the very start
    void FirstLiterals(const BYTE* data, INT count)
    {
        *Out++ = static_cast<BYTE>(count + 17);
        Copy(data, count);
    }

    void Match(INT distance, INT length)
    {
        if (length <= 8 && distance <= LzoFormat::NearDistance) {
            distance--;
            *Out++ = static_cast<BYTE>((length - 1) << 5 | (distance & 7) << 2);
            *Out++ = static_cast<BYTE>(distance >> 3);
            return;
        }
        INT code = 0x20, longest = 33;
        if (distance <= LzoFormat::MiddleDistance)
            distance--;
        else {
            distance -= LzoFormat::MiddleDistance;
            code = 0x10 | (distance >> 11 & 8);
            longest = 9;
        }
        if (length <= longest)
            *Out++ = static_cast<BYTE>(code | (length - 2));
        else
            Long(code, length - longest);
        Distance(distance);
    }

    // a length that the bytes before give away: 2 up to 0x400 back, 3 after a long run of literals
    void ShortMatch(INT distance)
    {
        distance--;
        *Out++ = static_cast<BYTE>((distance & 3) << 2);
        *Out++ = static_cast<BYTE>(distance >> 2);
    }

    void End()
    {
        *Out++ = 0x11;
        *Out++ = 0;
        *Out++ = 0;
    }

    // the parts, for formats that put them in another order
    void Byte(DWORD value) { *Out++ = static_cast<BYTE>(value); }
    // the free bits of the match before hold up to 3 literals
    void AddTo(INT back, DWORD count) { Out[-back] |= count; }
    void LongLiterals(INT count)
    {
        if (count <= 18)
            Byte(count - 3);
        else
            Long(0, count - 18);
    }
    void Copy(const BYTE* data, INT count)
    {
        memcpy(Out, data, count);
        Out += count;
    }
    void Long(INT code, INT rest)
    {
        *Out++ = static_cast<BYTE>(code);
        Rest(rest);
    }
    // a zero byte stands for 255 more
    void Rest(INT rest)
    {
        for (; rest > 255; rest -= 255)
            *Out++ = 0;
        *Out++ = static_cast<BYTE>(rest);
    }

private:
    // the low two bits hold the count of up to 3 literals after the match
    void Distance(INT distance)
    {
        *Out++ = static_cast<BYTE>(distance << 2);
        *Out++ = static_cast<BYTE>(distance >> 6);
    }

    BYTE* const Packed;
    BYTE* Out;
};
