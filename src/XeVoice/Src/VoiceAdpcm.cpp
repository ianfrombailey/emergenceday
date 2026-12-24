#include "VoiceAdpcm.h"

#include <algorithm>
#include <cstdlib>

namespace XeVoice
{
namespace
{
const s16 LogSteps[] = {-2048, 4, 135, 213, 273, 323, 373, 425};   // 82bb5674
const s16 SpeedSteps[] = {0, 0, 0, 512, 512, 512, 1536, 3584};     // 82bb5694
const s16 ScaleSteps[] = {-12, 18, 41, 64, 112, 198, 355, 1122};   // 82bb56a4
const s16 Thresholds[] = {-124, 80, 178, 246, 300, 349, 400, 2048};

constexpr u8 NoStep = 0xf; // the code of a difference too small to send

// the bits of a value without its sign
u32 CountBits(s16 value)
{
    u32 bits = static_cast<u16>(value ^ (value >> 15));
    u32 count = 0;
    for (; bits; bits >>= 1)
        count++;
    return count;
}

s32 Shift(s32 value, s32 left) { return left < 0 ? value >> -left : static_cast<s32>(static_cast<u32>(value) << left); }

// a sample as a float with 4 bits of exponent and 6 of mantissa
s16 ToFloat(s16 value, bool negative)
{
    const u32 exponent = CountBits(value);
    const u16 mantissa = static_cast<u16>(Shift(value, 6 - static_cast<s32>(exponent)));
    return static_cast<s16>((mantissa | 0x20) + exponent * 0x40 + (negative ? 0xfc00 : 0));
}

// a coefficient times one of those floats
s16 Multiply(s16 coefficient, s16 number)
{
    const bool negative = coefficient < 0;
    s32 magnitude = coefficient >> 2;
    if (negative)
        magnitude = -magnitude & 0x1fff;
    u32 bits = 0;
    while (magnitude >> bits)
        bits++;
    const s32 mantissa = magnitude ? (magnitude << 6) >> bits : 0x20;
    const s32 exponent = ((number >> 6) & 0xf) + static_cast<s32>(bits);
    const s32 product = (((number & 0x3f) * mantissa + 0x30) & 0x1ffffff0) << 3;
    const s16 result = static_cast<s16>(Shift(product, exponent - 0x1a) & 0x7fff);
    return negative != ((number >> 10 & 1) != 0) ? -result : result;
}
}  // namespace

// 82946120
s16 AdpcmState::Process(bool decode, s16 input)
{
    s16 zeros = 0;
    for (u32 i = 0; i < 6; i++)
        zeros = static_cast<s16>(zeros + Multiply(B[i], Dq[i]));
    const s16 estimate = static_cast<s16>(static_cast<s16>(Multiply(A[0], Sr[0]) + zeros + Multiply(A[1], Sr[1])) >> 1);
    Sr[1] = Sr[0];

    const s16 speed = Ap < 0x100 ? static_cast<s16>(Ap >> 2) : 0x40;
    const s16 distance = static_cast<s16>(Yu - YlHigh);
    const s16 part = static_cast<s16>(std::abs(distance) * speed >> 6);
    const s16 scale = static_cast<s16>(YlHigh + (distance < 0 ? -part : part));

    s16 code = input;
    if (!decode) {
        const s16 difference = static_cast<s16>(input - estimate);
        const s16 size = static_cast<s16>(difference < 0 ? -difference : difference);
        const s32 exponent = static_cast<s32>(CountBits(static_cast<s16>(size | 1))) - 1;
        const s16 level = static_cast<s16>(exponent * 0x80 - (scale >> 2) + (Shift(size, 7 - exponent) & 0x7f));
        if (level < Thresholds[0]) {
            code = NoStep;
        } else {
            code = 1;
            while (code < 8 && level >= Thresholds[code])
                code++;
            if (code == 8)
                code = 1;
            if (difference < 0)
                code = ~code & 0xf;
        }
    }

    const bool negative = code >> 3 != 0;
    const u32 step = negative ? code ^ 0xf : code;
    const s16 level = static_cast<s16>(LogSteps[step] + (scale >> 2));
    const s16 change = level < 0 ? 0 : static_cast<s16>(Shift((level & 0x7f) + 0x80, (level >> 7 & 0xf) - 7));

    // a sudden big step after a pure tone starts the predictor again
    const s16 slowExponent = static_cast<s16>(YlHigh >> 9);
    s16 limit = 0x3e00;
    if (slowExponent < 9)
        limit = static_cast<s16>(Shift((YlHigh >> 4 & 0x1f) + 0x20, slowExponent));
    const bool restart = Tone == 1 && change > static_cast<s16>(((limit >> 1) + limit) >> 1);

    Yu = static_cast<s16>(std::clamp<s32>(static_cast<s16>(scale + static_cast<s16>((ScaleSteps[step] * 0x20 - scale) >> 5)), 0x220, 0x1400));
    s32 slow = YlLow + YlHigh * 0x40;
    slow += static_cast<s16>(Yu + static_cast<s16>(-slow >> 6));
    YlLow = slow & 0x3f;
    YlHigh = static_cast<s16>(slow >> 6);

    const s16 signedChange = negative ? -change : change;
    const s16 zeroSum = static_cast<s16>((zeros >> 1) + signedChange);
    const s16 signal = static_cast<s16>(estimate + signedChange);
    const s16 result = decode ? static_cast<s16>(std::clamp<s32>(signal, -0x2000, 0x1fff)) : code;
    Sr[0] = ToFloat(static_cast<s16>(signal < 0 ? -signal : signal), signal < 0);

    const s16 zeroStep = change ? 0x80 : 0;
    const s16 sign = static_cast<s16>(negative ? 0xfc00 : 0);
    for (u32 i = 0; i < 6; i++) {
        const s16 leak = static_cast<s16>(B[i] >> 8);
        const s16 step6 = static_cast<s16>(Dq[i] ^ sign) < 0 ? static_cast<s16>(leak + zeroStep) : static_cast<s16>(leak - zeroStep);
        B[i] = restart ? 0 : static_cast<s16>(B[i] - step6);
    }
    for (u32 i = 5; i; i--)
        Dq[i] = Dq[i - 1];
    Dq[0] = ToFloat(change, negative);

    const bool sameAsLast = static_cast<s16>(Pk[0] ^ zeroSum) >= 0;
    const bool sameAsBefore = static_cast<s16>(Pk[1] ^ zeroSum) >= 0;
    Pk[1] = Pk[0];
    Pk[0] = zeroSum;

    s16 firstStep = 0, secondStep = 0;
    if (zeroSum) {
        const s16 first = static_cast<s16>(std::clamp<s32>(A[0], -0x1fff, 0x1fff));
        firstStep = 0xc0;
        secondStep = static_cast<s16>(static_cast<s16>((sameAsLast ? -first : first) + (sameAsBefore ? 0x1000 : -0x1000)) >> 5);
    }
    const s16 second = static_cast<s16>(std::clamp<s32>(static_cast<s16>(A[1] - (A[1] >> 7) + secondStep), -0x3000, 0x3000));
    const s16 bound = static_cast<s16>(0x3c00 - second);
    const s16 first = static_cast<s16>(A[0] - ((A[0] >> 8) + (sameAsLast ? -firstStep : firstStep)));
    A[1] = restart ? 0 : second;
    A[0] = restart ? 0 : std::min(std::max(first, static_cast<s16>(-bound)), bound);
    const bool tone = second < -0x2e00;
    Tone = tone && !restart;

    DmShort = static_cast<s16>(DmShort + (static_cast<s16>(SpeedSteps[step] - DmShort) >> 5));
    DmLong = static_cast<s16>(DmLong + (static_cast<s16>(SpeedSteps[step] * 4 - DmLong) >> 7));
    const s16 spread = static_cast<s16>(std::abs(static_cast<s16>(DmShort * 4 - DmLong)));
    const bool steady = spread < (static_cast<u16>(DmLong) >> 3) && scale > 0x5ff && !tone;
    Ap = restart ? 0x100 : static_cast<s16>(Ap + (static_cast<s16>((steady ? 0 : 0x200) - Ap) >> 4));
    return result;
}

// 82bb5738
s16 DecodeMuLaw(u8 code)
{
    const u32 bits = ~code & 0xffu;
    const s32 magnitude = static_cast<s32>(((bits & 0xf) << 3) + 0x84) << (bits >> 4 & 7);
    return static_cast<s16>(bits & 0x80 ? 0x84 - magnitude : magnitude - 0x84);
}
}  // namespace XeVoice
