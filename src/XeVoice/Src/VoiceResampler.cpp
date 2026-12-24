#include "VoiceResampler.h"

#include <algorithm>
#include <cmath>

namespace XeVoice
{
namespace
{
constexpr double InputScale = 1.41421356; // 820537d8

// 82bb5438
const double HalfBand[] = {
    -0.00613495, 0.009200285, 0.02776074, 0.01864452, -0.01240866, -0.01380392, 0.01872155, 0.01896213,
    -0.02533786, -0.02702634, 0.03641154, 0.04207501, -0.05895984, -0.07987955, 0.1390016, 0.4124934,
    0.4124934, 0.1390016, -0.07987955, -0.05895984, 0.04207501, 0.03641154, -0.02702634, -0.02533786,
    0.01896213, 0.01872155, -0.01380392, -0.01240866, 0.01864452, 0.02776074, 0.009200285, -0.00613495};
// 82bb5538
const double SixthBand[] = {
    0.02348701, 0.008450345, 0.005052943, -0.002009222, -0.01175133, -0.02210177, -0.03010529, -0.03272331,
    -0.02715083, -0.01210143, 0.01209042, 0.04317951, 0.07718542, 0.109086, 0.1338419, 0.1473476,
    0.1473476, 0.1338419, 0.109086, 0.07718542, 0.04317951, 0.01209042, -0.01210143, -0.02715083,
    -0.03272331, -0.03010529, -0.02210177, -0.01175133, -0.002009222, 0.005052943, 0.008450345, 0.02348701};
}  // namespace

// 82942a28
u32 Resampler::Process(s16* output, const s16* input, u32 count, EMode mode)
{
    u32 step = 1;
    const double* filter = HalfBand;
    if (mode == EMode::Halve) {
        step = 2;
    } else if (mode == EMode::Double) {
        for (u32 i = 0; i < count; i++) {
            output[i * 2] = input[i];
            output[i * 2 + 1] = 0;
        }
        count *= 2;
        input = output;
    } else {
        step = 6;
        filter = SixthBand;
    }
    u32 taken = 0;
    while (taken < count) {
        for (u32 i = 0; i < step; i++) {
            History[Position] = *input++ * InputScale;
            Position = (Position + 1) % Steps;
        }
        taken += step;
        double sum = 0.;
        for (u32 i = 0; i < Steps; i++)
            sum = std::fma(History[(Position + i) % Steps], filter[i], sum);
        *output++ = static_cast<s16>(std::clamp(static_cast<s32>(sum), -0x8000, 0x7fff));
    }
    return taken / step;
}
}  // namespace XeVoice
