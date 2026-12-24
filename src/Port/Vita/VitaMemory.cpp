// memcpy, memmove, memset and memcmp for the whole program, before newlib's: those hand every call to the system's library, which
// in vita3k is an import, some 0.7 us each whatever the size (the game makes tens of thousands a frame).
#include <cstddef>
#include <cstdint>

#include <arm_neon.h>
#include <psp2/kernel/clib.h>

namespace {

// from here on the system's own is at least as fast
constexpr size_t Large = 4096;

struct __attribute__((packed, may_alias)) Word {
    uint32_t Value;
};
struct __attribute__((packed, may_alias)) Half {
    uint16_t Value;
};

// each block is read whole before it is written, so places that overlap come out right when to is the lower one
inline void CopyUp(uint8_t* to, const uint8_t* from, size_t bytes)
{
    for (; bytes >= 64; bytes -= 64, to += 64, from += 64) {
        __builtin_prefetch(from + 192);
        const uint8x16_t a = vld1q_u8(from), b = vld1q_u8(from + 16), c = vld1q_u8(from + 32), d = vld1q_u8(from + 48);
        vst1q_u8(to, a);
        vst1q_u8(to + 16, b);
        vst1q_u8(to + 32, c);
        vst1q_u8(to + 48, d);
    }
    for (; bytes >= 16; bytes -= 16, to += 16, from += 16)
        vst1q_u8(to, vld1q_u8(from));
    if (bytes & 8) {
        vst1_u8(to, vld1_u8(from));
        to += 8;
        from += 8;
    }
    if (bytes & 4) {
        reinterpret_cast<Word*>(to)->Value = reinterpret_cast<const Word*>(from)->Value;
        to += 4;
        from += 4;
    }
    if (bytes & 2) {
        reinterpret_cast<Half*>(to)->Value = reinterpret_cast<const Half*>(from)->Value;
        to += 2;
        from += 2;
    }
    if (bytes & 1)
        *to = *from;
}

// from the ends on, for a to inside what is read
void CopyDown(uint8_t* to, const uint8_t* from, size_t bytes)
{
    to += bytes;
    from += bytes;
    for (; bytes >= 64; bytes -= 64) {
        to -= 64;
        from -= 64;
        const uint8x16_t a = vld1q_u8(from), b = vld1q_u8(from + 16), c = vld1q_u8(from + 32), d = vld1q_u8(from + 48);
        vst1q_u8(to, a);
        vst1q_u8(to + 16, b);
        vst1q_u8(to + 32, c);
        vst1q_u8(to + 48, d);
    }
    for (; bytes >= 16; bytes -= 16) {
        to -= 16;
        from -= 16;
        vst1q_u8(to, vld1q_u8(from));
    }
    for (; bytes >= 4; bytes -= 4) {
        to -= 4;
        from -= 4;
        reinterpret_cast<Word*>(to)->Value = reinterpret_cast<const Word*>(from)->Value;
    }
    for (; bytes; bytes--)
        *--to = *--from;
}

}

extern "C" {

void* memmove(void* to, const void* from, size_t bytes)
{
    const uintptr_t ahead = reinterpret_cast<uintptr_t>(to) - reinterpret_cast<uintptr_t>(from);
    if (__builtin_expect(bytes >= Large, 0))
        return sceClibMemmove(to, from, bytes);
    if (__builtin_expect(ahead < bytes, 0)) {
        if (ahead)
            CopyDown(static_cast<uint8_t*>(to), static_cast<const uint8_t*>(from), bytes);
        return to;
    }
    CopyUp(static_cast<uint8_t*>(to), static_cast<const uint8_t*>(from), bytes);
    return to;
}

// (the system's takes places that overlap too, in vita3k at least, and so does this one)
void* memcpy(void* __restrict to, const void* __restrict from, size_t bytes)
{
    const uintptr_t ahead = reinterpret_cast<uintptr_t>(to) - reinterpret_cast<uintptr_t>(from);
    if (__builtin_expect(bytes >= Large, 0))
        return sceClibMemcpy(to, from, bytes);
    if (__builtin_expect(ahead < bytes, 0)) {
        if (ahead)
            CopyDown(static_cast<uint8_t*>(to), static_cast<const uint8_t*>(from), bytes);
        return to;
    }
    CopyUp(static_cast<uint8_t*>(to), static_cast<const uint8_t*>(from), bytes);
    return to;
}

void* memset(void* to, int value, size_t bytes)
{
    if (__builtin_expect(bytes >= Large, 0))
        return sceClibMemset(to, value, bytes);
    uint8_t* at = static_cast<uint8_t*>(to);
    const uint8x16_t block = vdupq_n_u8(static_cast<uint8_t>(value));
    const uint32_t word = static_cast<uint8_t>(value) * 0x01010101u;
    for (; bytes >= 64; bytes -= 64, at += 64) {
        vst1q_u8(at, block);
        vst1q_u8(at + 16, block);
        vst1q_u8(at + 32, block);
        vst1q_u8(at + 48, block);
    }
    for (; bytes >= 16; bytes -= 16, at += 16)
        vst1q_u8(at, block);
    for (; bytes >= 4; bytes -= 4, at += 4)
        reinterpret_cast<Word*>(at)->Value = word;
    for (; bytes; bytes--)
        *at++ = static_cast<uint8_t>(value);
    return to;
}

// (newlib's goes byte by byte when one of the places is not on a word)
int memcmp(const void* one, const void* other, size_t bytes)
{
    const uint8_t *a = static_cast<const uint8_t*>(one), *b = static_cast<const uint8_t*>(other);
    const auto differs = [&](size_t at) { return reinterpret_cast<const Word*>(a + at)->Value ^ reinterpret_cast<const Word*>(b + at)->Value; };
    while (bytes >= 16 && !(differs(0) | differs(4) | differs(8) | differs(12))) {
        a += 16;
        b += 16;
        bytes -= 16;
    }
    while (bytes >= 4 && !differs(0)) {
        a += 4;
        b += 4;
        bytes -= 4;
    }
    for (; bytes; bytes--, a++, b++)
        if (*a != *b)
            return int(*a) - int(*b);
    return 0;
}

}
