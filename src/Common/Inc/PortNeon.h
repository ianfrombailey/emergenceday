// four comparisons at once. gcc makes scalar ones of vcgeq_f32 and vcgtq_f32 on the vita, each with a wait for the vector unit.
#pragma once

#include <arm_neon.h>

namespace port {

// a >= b, all bits set where it is so
inline uint32x4_t AtLeast(float32x4_t a, float32x4_t b)
{
#if defined(__arm__)
    uint32x4_t mask;
    __asm__("vcge.f32 %q0, %q1, %q2" : "=w"(mask) : "w"(a), "w"(b));
    return mask;
#else
    return vcgeq_f32(a, b);
#endif
}

// a > b
inline uint32x4_t Above(float32x4_t a, float32x4_t b)
{
#if defined(__arm__)
    uint32x4_t mask;
    __asm__("vcgt.f32 %q0, %q1, %q2" : "=w"(mask) : "w"(a), "w"(b));
    return mask;
#else
    return vcgtq_f32(a, b);
#endif
}

}
