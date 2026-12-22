// the real transforms of takuya ooura's public fft package (split radix, single precision), as linked into bink.
#pragma once

// 82af57e0: the real discrete fourier transform of n values, backwards for a negative sign
void rdft(int n, int isgn, float* a, int* ip, float* w);
// 82af5940: the discrete cosine transform, backwards for a negative sign
void ddct(int n, int isgn, float* a, int* ip, float* w);
