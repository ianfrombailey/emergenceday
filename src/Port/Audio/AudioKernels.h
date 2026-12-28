// port: the loops the mixer, the decoders and the output share, four samples at a time
#pragma once

#include <arm_neon.h>
#include <cstddef>
#include <cstdint>

#include "PortNeon.h"

namespace port::audio {

// floats to 16 bit, held to [-1, 1] and cut towards 0
inline void ToS16(const float* from, int16_t* to, size_t count)
{
    const float32x4_t most = vdupq_n_f32(1.0f), least = vdupq_n_f32(-1.0f);
    const auto four = [&](const float* at) { return vmovn_s32(vcvtq_s32_f32(vmulq_n_f32(vmaxq_f32(vminq_f32(vld1q_f32(at), most), least), 32767.0f))); };
    size_t i = 0;
    for (; i + 8 <= count; i += 8)
        vst1q_s16(to + i, vcombine_s16(four(from + i), four(from + i + 4)));
    for (; i < count; i++) {
        const float sample = from[i] < -1.0f ? -1.0f : from[i] > 1.0f ? 1.0f : from[i];
        to[i] = static_cast<int16_t>(sample * 32767.0f);
    }
}

// 16 bit to floats
inline void FromS16(const int16_t* from, float* to, size_t count)
{
    size_t i = 0;
    for (; i + 8 <= count; i += 8) {
        const int16x8_t v = vld1q_s16(from + i);
        vst1q_f32(to + i, vcvtq_n_f32_s32(vmovl_s16(vget_low_s16(v)), 15));
        vst1q_f32(to + i + 4, vcvtq_n_f32_s32(vmovl_s16(vget_high_s16(v)), 15));
    }
    for (; i < count; i++)
        to[i] = static_cast<float>(from[i]) * (1.0f / 32768.0f);
}

// 16 bit frames of two channels to a run of floats each
inline void SplitS16(const int16_t* from, float* left, float* right, size_t frames)
{
    size_t i = 0;
    for (; i + 4 <= frames; i += 4) {
        const int16x4x2_t v = vld2_s16(from + i * 2);
        vst1q_f32(left + i, vcvtq_n_f32_s32(vmovl_s16(v.val[0]), 15));
        vst1q_f32(right + i, vcvtq_n_f32_s32(vmovl_s16(v.val[1]), 15));
    }
    for (; i < frames; i++) {
        left[i] = static_cast<float>(from[i * 2]) * (1.0f / 32768.0f);
        right[i] = static_cast<float>(from[i * 2 + 1]) * (1.0f / 32768.0f);
    }
}

// to += from * gain
inline void AddScaled(float* to, const float* from, float gain, size_t count)
{
    const float32x4_t by = vdupq_n_f32(gain);
    size_t i = 0;
    for (; i + 8 <= count; i += 8) {
        const float32x4_t a = vmlaq_f32(vld1q_f32(to + i), vld1q_f32(from + i), by);
        const float32x4_t b = vmlaq_f32(vld1q_f32(to + i + 4), vld1q_f32(from + i + 4), by);
        vst1q_f32(to + i, a);
        vst1q_f32(to + i + 4, b);
    }
    for (; i < count; i++)
        to[i] += from[i] * gain;
}

// to += the four runs, each times its gain (in that order, as four AddScaled would)
inline void AddFourScaled(float* to, const float* const from[4], const float gains[4], size_t count)
{
    const float32x4_t by = vld1q_f32(gains);
    const float32x2_t low = vget_low_f32(by), high = vget_high_f32(by);
    const float *a = from[0], *b = from[1], *c = from[2], *d = from[3];
    size_t i = 0;
    for (; i + 8 <= count; i += 8) {
        float32x4_t x = vmlaq_lane_f32(vld1q_f32(to + i), vld1q_f32(a + i), low, 0), y = vmlaq_lane_f32(vld1q_f32(to + i + 4), vld1q_f32(a + i + 4), low, 0);
        x = vmlaq_lane_f32(x, vld1q_f32(b + i), low, 1);
        y = vmlaq_lane_f32(y, vld1q_f32(b + i + 4), low, 1);
        x = vmlaq_lane_f32(x, vld1q_f32(c + i), high, 0);
        y = vmlaq_lane_f32(y, vld1q_f32(c + i + 4), high, 0);
        vst1q_f32(to + i, vmlaq_lane_f32(x, vld1q_f32(d + i), high, 1));
        vst1q_f32(to + i + 4, vmlaq_lane_f32(y, vld1q_f32(d + i + 4), high, 1));
    }
    for (; i < count; i++)
        to[i] = (((to[i] + a[i] * gains[0]) + b[i] * gains[1]) + c[i] * gains[2]) + d[i] * gains[3];
}

// 16 bit samples times a gain, cut towards 0. two gains: the frames' left and right
inline void ScaleS16(const int16_t* from, int16_t* to, float left, float right, size_t count)
{
    const float gains[4] = {left, right, left, right};
    const float32x4_t by = vld1q_f32(gains);
    size_t i = 0;
    for (; i + 8 <= count; i += 8) {
        const int16x8_t v = vld1q_s16(from + i);
        const int32x4_t a = vcvtq_s32_f32(vmulq_f32(vcvtq_f32_s32(vmovl_s16(vget_low_s16(v))), by));
        const int32x4_t b = vcvtq_s32_f32(vmulq_f32(vcvtq_f32_s32(vmovl_s16(vget_high_s16(v))), by));
        vst1q_s16(to + i, vcombine_s16(vmovn_s32(a), vmovn_s32(b)));
    }
    for (; i < count; i++)
        to[i] = static_cast<int16_t>(static_cast<int32_t>(static_cast<float>(from[i]) * gains[i & 1]));
}

// one channel to frames of two, each side with its gain
inline void SpreadS16(const int16_t* from, int16_t* to, float left, float right, size_t frames)
{
    size_t i = 0;
    for (; i + 4 <= frames; i += 4) {
        const float32x4_t v = vcvtq_f32_s32(vmovl_s16(vld1_s16(from + i)));
        vst2_s16(to + i * 2, (int16x4x2_t{{vmovn_s32(vcvtq_s32_f32(vmulq_n_f32(v, left))), vmovn_s32(vcvtq_s32_f32(vmulq_n_f32(v, right)))}}));
    }
    for (; i < frames; i++) {
        to[i * 2] = static_cast<int16_t>(static_cast<int32_t>(static_cast<float>(from[i]) * left));
        to[i * 2 + 1] = static_cast<int16_t>(static_cast<int32_t>(static_cast<float>(from[i]) * right));
    }
}

// 16 bit samples summed in 32 (the first of a sum: set), and the sum held to 16 bit
inline void SetWide(int32_t* to, const int16_t* from, size_t count)
{
    size_t i = 0;
    for (; i + 4 <= count; i += 4)
        vst1q_s32(to + i, vmovl_s16(vld1_s16(from + i)));
    for (; i < count; i++)
        to[i] = from[i];
}
inline void AddWide(int32_t* to, const int16_t* from, size_t count)
{
    size_t i = 0;
    for (; i + 4 <= count; i += 4)
        vst1q_s32(to + i, vaddw_s16(vld1q_s32(to + i), vld1_s16(from + i)));
    for (; i < count; i++)
        to[i] += from[i];
}
inline void NarrowWide(const int32_t* from, int16_t* to, size_t count)
{
    size_t i = 0;
    for (; i + 4 <= count; i += 4)
        vst1_s16(to + i, vqmovn_s32(vld1q_s32(from + i)));
    for (; i < count; i++)
        to[i] = static_cast<int16_t>(from[i] > 0x7fff ? 0x7fff : from[i] < -0x8000 ? -0x8000 : from[i]);
}
inline void AddHeld(int16_t* to, const int16_t* from, size_t count)
{
    size_t i = 0;
    for (; i + 8 <= count; i += 8)
        vst1q_s16(to + i, vqaddq_s16(vld1q_s16(to + i), vld1q_s16(from + i)));
    for (; i < count; i++) {
        const int32_t sum = to[i] + from[i];
        to[i] = static_cast<int16_t>(sum > 0x7fff ? 0x7fff : sum < -0x8000 ? -0x8000 : sum);
    }
}

// 16 bit frames between their neighbours: frame i lies at (place + i * step) / 2^32 in from
inline void InterpolateS16(const int16_t* from, int16_t* out, size_t frames, bool stereo, uint64_t place, uint64_t step)
{
    const auto between = [](int16x4_t a, int16x4_t b, float32x4_t t) {
        return vadd_s16(vmovn_s32(vcvtq_s32_f32(vmulq_f32(vcvtq_f32_s32(vsubl_s16(b, a)), t))), a);
    };
    size_t i = 0;
    if (stereo) {
        for (; i + 2 <= frames; i += 2) {
            const uint64_t next = place + step;
            const int32x2x2_t v = vuzp_s32(vreinterpret_s32_s16(vld1_s16(from + (place >> 32) * 2)), vreinterpret_s32_s16(vld1_s16(from + (next >> 32) * 2)));
            const float32x4_t t = vcvtq_n_f32_u32(vcombine_u32(vdup_n_u32(static_cast<uint32_t>(place)), vdup_n_u32(static_cast<uint32_t>(next))), 32);
            vst1_s16(out + i * 2, between(vreinterpret_s16_s32(v.val[0]), vreinterpret_s16_s32(v.val[1]), t));
            place = next + step;
        }
    } else {
        for (; i + 4 <= frames; i += 4) {
            uint32_t parts[4];
            int16_t pairs[8];
            for (int k = 0; k < 4; k++, place += step) {
                __builtin_memcpy(pairs + k * 2, from + (place >> 32), 4);
                parts[k] = static_cast<uint32_t>(place);
            }
            const int16x4x2_t v = vld2_s16(pairs);
            vst1_s16(out + i, between(v.val[0], v.val[1], vcvtq_n_f32_u32(vld1q_u32(parts), 32)));
        }
    }
    const size_t channels = stereo ? 2 : 1;
    for (; i < frames; i++, place += step) {
        const int16_t* at = from + (place >> 32) * channels;
        const float t = static_cast<float>(static_cast<uint32_t>(place)) * (1.0f / 4294967296.0f);
        for (size_t c = 0; c < channels; c++)
            out[i * channels + c] = static_cast<int16_t>(static_cast<int32_t>(static_cast<float>(at[channels + c] - at[c]) * t) + at[c]);
    }
}

// two runs to frames of two
inline void Interleave(const float* left, const float* right, float* to, size_t frames)
{
    size_t i = 0;
    for (; i + 4 <= frames; i += 4)
        vst2q_f32(to + i * 2, (float32x4x2_t{{vld1q_f32(left + i), vld1q_f32(right + i)}}));
    for (; i < frames; i++) {
        to[i * 2] = left[i];
        to[i * 2 + 1] = right[i];
    }
}

// a = a * keep + b * add
inline void Blend(float* a, const float* b, float keep, float add, size_t count)
{
    size_t i = 0;
    for (; i + 4 <= count; i += 4)
        vst1q_f32(a + i, vmlaq_n_f32(vmulq_n_f32(vld1q_f32(a + i), keep), vld1q_f32(b + i), add));
    for (; i < count; i++)
        a[i] = a[i] * keep + b[i] * add;
}

// samples between their neighbours: out[i] lies at (fraction + i * step) / 2^32 in from, which holds one sample more than the last
// place asked for
inline void Interpolate(const float* from, float* out, size_t count, uint32_t fraction, uint64_t step)
{
    const uint32_t whole = static_cast<uint32_t>(step >> 32), part = static_cast<uint32_t>(step);
    const auto next = [&] {
        const float* at = from;
        const uint32_t sum = fraction + part;
        from += whole + (sum < fraction);
        fraction = sum;
        return at;
    };
    const uint32_t places[4] = {fraction, fraction + part, fraction + part * 2, fraction + part * 3};
    uint32x4_t place = vld1q_u32(places);
    const uint32x4_t four = vdupq_n_u32(part * 4);
    size_t i = 0;
    for (; i + 4 <= count; i += 4) {
        const float32x2_t a = vld1_f32(next()), b = vld1_f32(next()), c = vld1_f32(next()), d = vld1_f32(next());
        const float32x4x2_t pair = vuzpq_f32(vcombine_f32(a, b), vcombine_f32(c, d));
        vst1q_f32(out + i, vmlaq_f32(pair.val[0], vsubq_f32(pair.val[1], pair.val[0]), vcvtq_n_f32_u32(place, 32)));
        place = vaddq_u32(place, four);
    }
    for (; i < count; i++) {
        const float t = static_cast<float>(fraction) * (1.0f / 4294967296.0f);
        const float* at = next();
        out[i] = at[0] + (at[1] - at[0]) * t;
    }
}

// a walk over places a step of 1/2^32 parts apart: the whole samples by carry, no 64 bit product for each
struct FWalk {
    uint32_t Whole, Part, Fraction;
    ptrdiff_t At = 0;
    FWalk(uint32_t fraction, uint64_t step) : Whole(static_cast<uint32_t>(step >> 32)), Part(static_cast<uint32_t>(step)), Fraction(fraction) {}
    ptrdiff_t Next()
    {
        const ptrdiff_t at = At;
        const uint32_t sum = Fraction + Part;
        At += static_cast<ptrdiff_t>(Whole) + (sum < Fraction);
        Fraction = sum;
        return at;
    }
    // the parts of the next four places, made in the vector unit: words stored by the cpu and loaded there at once wait for each other
    uint32x4_t Parts() const
    {
        static constexpr uint32_t counts[4] = {0, 1, 2, 3};
        return vmlaq_n_u32(vdupq_n_u32(Fraction), vld1q_u32(counts), Part);
    }
};

// a cubic through four samples, t of the way from the second to the third
inline float32x4_t Curve(float32x4_t p0, float32x4_t p1, float32x4_t p2, float32x4_t p3, float32x4_t t)
{
    const float32x4_t cube = vsubq_f32(vaddq_f32(vmulq_n_f32(vsubq_f32(p1, p2), 3.0f), p3), p0);
    float32x4_t square = vmlaq_n_f32(vsubq_f32(vaddq_f32(p0, p0), p3), p2, 4.0f);
    square = vmlaq_f32(vmlsq_n_f32(square, p1, 5.0f), t, cube);
    return vmlaq_f32(p1, vmulq_n_f32(t, 0.5f), vmlaq_f32(vsubq_f32(p2, p0), t, square));
}

// four rows of the samples round a place each, turned to the four samples of all places
inline float32x4x4_t Turned(float32x4_t a, float32x4_t b, float32x4_t c, float32x4_t d)
{
    const float32x4x2_t x = vtrnq_f32(a, b), y = vtrnq_f32(c, d);
    return {{vcombine_f32(vget_low_f32(x.val[0]), vget_low_f32(y.val[0])), vcombine_f32(vget_low_f32(x.val[1]), vget_low_f32(y.val[1])),
             vcombine_f32(vget_high_f32(x.val[0]), vget_high_f32(y.val[0])), vcombine_f32(vget_high_f32(x.val[1]), vget_high_f32(y.val[1]))}};
}

// count samples (a multiple of four) at places from the fraction on, by the curve. from points at the first place's own frame, a
// frame before it and two behind the last place must be there
inline void CurveMono(const float* from, float* out, size_t count, uint32_t fraction, uint64_t step)
{
    FWalk walk(fraction, step);
    for (size_t i = 0; i < count; i += 4) {
        const float32x4_t t = vcvtq_n_f32_u32(walk.Parts(), 32);
        const float *a = from + walk.Next() - 1, *b = from + walk.Next() - 1, *c = from + walk.Next() - 1, *d = from + walk.Next() - 1;
        const float32x4x4_t p = Turned(vld1q_f32(a), vld1q_f32(b), vld1q_f32(c), vld1q_f32(d));
        vst1q_f32(out + i, Curve(p.val[0], p.val[1], p.val[2], p.val[3], t));
    }
}
inline void CurveStereo(const float* from, float* left, float* right, size_t count, uint32_t fraction, uint64_t step)
{
    FWalk walk(fraction, step);
    for (size_t i = 0; i < count; i += 4) {
        const float32x4_t t = vcvtq_n_f32_u32(walk.Parts(), 32);
        const float32x4x2_t a = vld2q_f32(from + (walk.Next() - 1) * 2), b = vld2q_f32(from + (walk.Next() - 1) * 2);
        const float32x4x2_t c = vld2q_f32(from + (walk.Next() - 1) * 2), d = vld2q_f32(from + (walk.Next() - 1) * 2);
        const float32x4x4_t l = Turned(a.val[0], b.val[0], c.val[0], d.val[0]), r = Turned(a.val[1], b.val[1], c.val[1], d.val[1]);
        vst1q_f32(left + i, Curve(l.val[0], l.val[1], l.val[2], l.val[3], t));
        vst1q_f32(right + i, Curve(r.val[0], r.val[1], r.val[2], r.val[3], t));
    }
}
// six channels: each place's own curve over all of them at once
inline void CurveSix(const float* from, float* const out[6], size_t count, uint32_t fraction, uint64_t step)
{
    FWalk walk(fraction, step);
    for (size_t i = 0; i < count; i += 4) {
        const float32x4_t t = vcvtq_n_f32_u32(walk.Parts(), 32);
        float32x4_t first[4];
        float32x2_t rest[4];
        const float32x2_t ts[2] = {vget_low_f32(t), vget_high_f32(t)};
        for (int k = 0; k < 4; k++) {
            const float* const at = from + (walk.Next() - 1) * 6;
            const float32x4_t own = k & 1 ? vdupq_lane_f32(ts[k >> 1], 1) : vdupq_lane_f32(ts[k >> 1], 0);
            first[k] = Curve(vld1q_f32(at), vld1q_f32(at + 6), vld1q_f32(at + 12), vld1q_f32(at + 18), own);
            const auto two = [&](int frame) { return vcombine_f32(vld1_f32(at + frame * 6 + 4), vdup_n_f32(0.0f)); };
            rest[k] = vget_low_f32(Curve(two(0), two(1), two(2), two(3), own));
        }
        const float32x4x4_t four = Turned(first[0], first[1], first[2], first[3]);
        for (int c = 0; c < 4; c++)
            vst1q_f32(out[c] + i, four.val[c]);
        const float32x4x2_t two = vuzpq_f32(vcombine_f32(rest[0], rest[1]), vcombine_f32(rest[2], rest[3]));
        vst1q_f32(out[4] + i, two.val[0]);
        vst1q_f32(out[5] + i, two.val[1]);
    }
}
// two channels by straight lines
inline void LineStereo(const float* from, float* left, float* right, size_t count, uint32_t fraction, uint64_t step)
{
    FWalk walk(fraction, step);
    for (size_t i = 0; i < count; i += 4) {
        const float32x4_t t = vcvtq_n_f32_u32(walk.Parts(), 32);
        const float *a = from + walk.Next() * 2, *b = from + walk.Next() * 2, *c = from + walk.Next() * 2, *d = from + walk.Next() * 2;
        const float32x4x4_t p = Turned(vld1q_f32(a), vld1q_f32(b), vld1q_f32(c), vld1q_f32(d));
        vst1q_f32(left + i, vmlaq_f32(p.val[0], vsubq_f32(p.val[2], p.val[0]), t));
        vst1q_f32(right + i, vmlaq_f32(p.val[1], vsubq_f32(p.val[3], p.val[1]), t));
    }
}

// to += from * a gain that goes from one value to another over the run
inline void AddRamped(float* to, const float* from, float before, float after, size_t count)
{
    if (before == after) {
        if (after != 0.0f)
            AddScaled(to, from, after, count);
        return;
    }
    static constexpr float counts[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    const float step = (after - before) / static_cast<float>(count);
    float32x4_t volume = vmlaq_n_f32(vdupq_n_f32(before), vld1q_f32(counts), step);
    const float32x4_t four = vdupq_n_f32(step * 4.0f);
    for (size_t i = 0; i < count; i += 4) {
        vst1q_f32(to + i, vmlaq_f32(vld1q_f32(to + i), vld1q_f32(from + i), volume));
        volume = vaddq_f32(volume, four);
    }
}

// the largest sample, whatever its sign. count is a multiple of eight
inline float Peak(const float* samples, size_t count)
{
    float32x4_t most = vdupq_n_f32(0.0f);
    for (size_t i = 0; i < count; i += 8)
        most = vmaxq_f32(most, vmaxq_f32(vabsq_f32(vld1q_f32(samples + i)), vabsq_f32(vld1q_f32(samples + i + 4))));
    const float32x2_t two = vpmax_f32(vget_low_f32(most), vget_high_f32(most));
    return vget_lane_f32(vpmax_f32(two, two), 0);
}

// whether every sample is closer to 0 than the limit
inline bool IsBelow(const float* samples, size_t count, float limit)
{
    size_t i = 0;
    for (; i + 16 <= count; i += 16) {
        const float32x4_t a = vmaxq_f32(vabsq_f32(vld1q_f32(samples + i)), vabsq_f32(vld1q_f32(samples + i + 4)));
        const float32x4_t b = vmaxq_f32(vabsq_f32(vld1q_f32(samples + i + 8)), vabsq_f32(vld1q_f32(samples + i + 12)));
        const uint32x4_t over = port::AtLeast(vmaxq_f32(a, b), vdupq_n_f32(limit));
        const uint32x2_t any = vorr_u32(vget_low_u32(over), vget_high_u32(over));
        if (vget_lane_u32(vpmax_u32(any, any), 0))
            return false;
    }
    for (; i < count; i++)
        if (samples[i] >= limit || -samples[i] >= limit)
            return false;
    return true;
}

}
