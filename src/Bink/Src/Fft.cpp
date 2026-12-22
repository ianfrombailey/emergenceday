#include "Fft.h"

#include <cmath>

namespace
{
constexpr float kQuarterPi = 0.785398163f;

// the double precision functions, rounded: the single precision ones differ in the last bit
float Cos(float x)
{
    return static_cast<float>(std::cos(static_cast<double>(x)));
}

float Sin(float x)
{
    return static_cast<float>(std::sin(static_cast<double>(x)));
}

// 82af11d0: the cosine table, halved for every level of the recursion
void makewt(int nw, int* ip, float* w)
{
    ip[0] = nw;
    ip[1] = 1;
    if (nw <= 2)
        return;
    int nwh = nw >> 1;
    const float delta = kQuarterPi / nwh;
    const float wn4r = Cos(delta * nwh);
    w[0] = 1.0f;
    w[1] = wn4r;
    if (nwh >= 4)
    {
        w[2] = 0.5f / Cos(delta * 2);
        w[3] = 0.5f / Cos(delta * 6);
    }
    for (int j = 4; j < nwh; j += 4)
    {
        w[j] = Cos(delta * j);
        w[j + 1] = Sin(delta * j);
        w[j + 2] = Cos(3 * (delta * j));
        w[j + 3] = Sin(3 * (delta * j));
    }
    int nw0 = 0;
    while (nwh > 2)
    {
        const int nw1 = nw0 + nwh;
        nwh >>= 1;
        w[nw1] = 1.0f;
        w[nw1 + 1] = wn4r;
        if (nwh >= 4)
        {
            const float wk1r = w[nw0 + 4];
            const float wk3r = w[nw0 + 6];
            w[nw1 + 2] = 0.5f / wk1r;
            w[nw1 + 3] = 0.5f / wk3r;
        }
        for (int j = 4; j < nwh; j += 4)
        {
            w[nw1 + j] = w[nw0 + 2 * j];
            w[nw1 + j + 1] = w[nw0 + 2 * j + 1];
            w[nw1 + j + 2] = w[nw0 + 2 * j + 2];
            w[nw1 + j + 3] = w[nw0 + 2 * j + 3];
        }
        nw0 = nw1;
    }
}

// 82af13f0: the cosine table of the real passes
void makect(int nc, int* ip, float* c)
{
    ip[1] = nc;
    if (nc <= 1)
        return;
    const int nch = nc >> 1;
    const float delta = kQuarterPi / nch;
    c[0] = Cos(delta * nch);
    c[nch] = 0.5f * c[0];
    for (int j = 1; j < nch; ++j)
    {
        c[j] = 0.5f * Cos(delta * j);
        c[nc - j] = 0.5f * Sin(delta * j);
    }
}

// 82af4438
void rftfsub(int n, float* a, int nc, const float* c)
{
    const int m = n >> 1;
    const int ks = 2 * nc / m;
    int kk = 0;
    for (int j = 2; j < m; j += 2)
    {
        const int k = n - j;
        kk += ks;
        const float wkr = 0.5f - c[nc - kk];
        const float wki = c[kk];
        const float xr = a[j] - a[k];
        const float xi = a[j + 1] + a[k + 1];
        const float yr = wkr * xr - wki * xi;
        const float yi = wkr * xi + wki * xr;
        a[j] -= yr;
        a[j + 1] -= yi;
        a[k] += yr;
        a[k + 1] -= yi;
    }
}

// 82af4508
void rftbsub(int n, float* a, int nc, const float* c)
{
    const int m = n >> 1;
    const int ks = 2 * nc / m;
    int kk = 0;
    for (int j = 2; j < m; j += 2)
    {
        const int k = n - j;
        kk += ks;
        const float wkr = 0.5f - c[nc - kk];
        const float wki = c[kk];
        const float xr = a[j] - a[k];
        const float xi = a[j + 1] + a[k + 1];
        const float yr = wkr * xr + wki * xi;
        const float yi = wkr * xi - wki * xr;
        a[j] -= yr;
        a[j + 1] -= yi;
        a[k] += yr;
        a[k + 1] -= yi;
    }
}

// 82af45d8
void dctsub(int n, float* a, int nc, const float* c)
{
    const int m = n >> 1;
    const int ks = nc / n;
    int kk = 0;
    for (int j = 1; j < m; ++j)
    {
        const int k = n - j;
        kk += ks;
        const float wkr = c[kk] - c[nc - kk];
        const float wki = c[kk] + c[nc - kk];
        const float xr = wki * a[j] - wkr * a[k];
        a[j] = wkr * a[j] + wki * a[k];
        a[k] = xr;
    }
    a[m] *= c[0];
}

// the transforms work on pairs of floats, the real and the imaginary part
struct Complex
{
    float r;
    float i;
};

Complex operator+(Complex a, Complex b)
{
    return {a.r + b.r, a.i + b.i};
}

Complex operator-(Complex a, Complex b)
{
    return {a.r - b.r, a.i - b.i};
}

Complex operator*(Complex a, Complex b)
{
    return {a.r * b.r - a.i * b.i, a.r * b.i + a.i * b.r};
}

Complex Conjugate(Complex a)
{
    return {a.r, -a.i};
}

// a times i
Complex TimesI(Complex a)
{
    return {-a.i, a.r};
}

// the two parts exchanged: the twiddle factor of the mirrored element
Complex Swap(Complex a)
{
    return {a.i, a.r};
}

// a turned by 45 degrees
Complex Turn(Complex a, float wn4r)
{
    return {wn4r * (a.r - a.i), wn4r * (a.i + a.r)};
}

Complex Load(const float* a)
{
    return {a[0], a[1]};
}

void Store(float* a, Complex value)
{
    a[0] = value.r;
    a[1] = value.i;
}

void SwapPairs(float* a, float* b)
{
    const Complex value = Load(a);
    Store(a, Load(b));
    Store(b, value);
}

void SwapPairsConjugate(float* a, float* b)
{
    const Complex value = Conjugate(Load(a));
    Store(a, Conjugate(Load(b)));
    Store(b, value);
}

// the radix 4 butterfly of the elements j, j + m, j + 2m and j + 3m. the last two still need their twiddle factors.
struct Upper
{
    Complex first;
    Complex third;
};

template <bool Conjugated = false>
Upper Butterfly(float* a, int m)
{
    const auto load = [](const float* p) { return Conjugated ? Conjugate(Load(p)) : Load(p); };
    const Complex a0 = load(a);
    const Complex a1 = load(a + m);
    const Complex a2 = load(a + 2 * m);
    const Complex a3 = load(a + 3 * m);
    const Complex x0 = a0 + a2;
    const Complex x1 = a0 - a2;
    const Complex x2 = a1 + a3;
    const Complex x3 = TimesI(a1 - a3);
    Store(a, x0 + x2);
    Store(a + m, x0 - x2);
    return {x1 + x3, x1 - x3};
}

void StoreUpper(float* a, int m, const Upper& upper, Complex wk1, Complex wk3)
{
    Store(a + 2 * m, wk1 * upper.first);
    Store(a + 3 * m, Conjugate(wk3) * upper.third);
}

// the element in the middle: both factors are 45 degrees
void StoreMiddle(float* a, int m, const Upper& upper, float wn4r)
{
    Store(a + 2 * m, Turn(upper.first, wn4r));
    const Complex third = upper.third;
    Store(a + 3 * m, {-wn4r * (third.r + third.i), -wn4r * (third.i - third.r)});
}

// 82af14f0 / 82af1a20: the elements in bit reversed order, the second one with the conjugates
template <bool Conjugated>
void BitReverse(int n, int* ip, float* a)
{
    const auto swap = Conjugated ? SwapPairsConjugate : SwapPairs;
    const auto negate = [a](int k)
    {
        if (Conjugated)
            a[k + 1] = -a[k + 1];
    };
    ip[0] = 0;
    int l = n;
    int m = 1;
    while ((m << 3) < l)
    {
        l >>= 1;
        for (int j = 0; j < m; ++j)
            ip[m + j] = ip[j] + l;
        m <<= 1;
    }
    const int m2 = 2 * m;
    if ((m << 3) == l)
    {
        for (int k = 0; k < m; ++k)
        {
            for (int j = 0; j < k; ++j)
            {
                const int j1 = 2 * j + ip[k];
                const int k1 = 2 * k + ip[j];
                swap(a + j1, a + k1);
                swap(a + j1 + m2, a + k1 + 2 * m2);
                swap(a + j1 + 2 * m2, a + k1 + m2);
                swap(a + j1 + 3 * m2, a + k1 + 3 * m2);
            }
            const int k1 = 2 * k + ip[k];
            negate(k1);
            swap(a + k1 + m2, a + k1 + 2 * m2);
            negate(k1 + 3 * m2);
        }
        return;
    }
    negate(0);
    negate(m2);
    for (int k = 1; k < m; ++k)
    {
        for (int j = 0; j < k; ++j)
        {
            const int j1 = 2 * j + ip[k];
            const int k1 = 2 * k + ip[j];
            swap(a + j1, a + k1);
            swap(a + j1 + m2, a + k1 + m2);
        }
        const int k1 = 2 * k + ip[k];
        negate(k1);
        negate(k1 + m2);
    }
}

void bitrv2(int n, int* ip, float* a)
{
    BitReverse<false>(n, ip, a);
}

void bitrv2conj(int n, int* ip, float* a)
{
    BitReverse<true>(n, ip, a);
}

void bitrv216(float* a)
{
    SwapPairs(a + 2, a + 16);
    SwapPairs(a + 4, a + 8);
    SwapPairs(a + 6, a + 24);
    SwapPairs(a + 10, a + 20);
    SwapPairs(a + 14, a + 28);
    SwapPairs(a + 22, a + 26);
}

// moves element from[k] to k, for every k but 0
template <int Count>
void Reorder(float* a, const int (&from)[Count])
{
    Complex old[Count];
    for (int k = 0; k < Count; ++k)
        old[k] = Load(a + 2 * k);
    for (int k = 1; k < Count; ++k)
        Store(a + 2 * k, old[from[k]]);
}

// 82af2040: bit reversed and backwards
void bitrv216neg(float* a)
{
    static constexpr int kFrom[16] = {0, 15, 7, 11, 3, 13, 5, 9, 1, 14, 6, 10, 2, 12, 4, 8};
    Reorder(a, kFrom);
}

void bitrv208(float* a)
{
    SwapPairs(a + 2, a + 8);
    SwapPairs(a + 6, a + 12);
}

void bitrv208neg(float* a)
{
    static constexpr int kFrom[8] = {0, 7, 3, 5, 1, 6, 2, 4};
    Reorder(a, kFrom);
}

// the first pass. the table holds every second factor, the ones between them are interpolated.
template <bool Conjugated>
void FirstPass(int n, float* a, const float* w)
{
    const int mh = n >> 3;
    const int m = 2 * mh;
    const Upper start = Butterfly<Conjugated>(a, m);
    Store(a + 2 * m, start.first);
    Store(a + 3 * m, start.third);

    const float wn4r = w[1];
    const float csc1 = w[2];
    const float csc3 = w[3];
    Complex wd1 = {1.0f, 0.0f};
    Complex wd3 = {1.0f, 0.0f};
    int k = 0;
    for (int j = 2; j < mh - 2; j += 4)
    {
        k += 4;
        const Complex next1 = {w[k], w[k + 1]};
        const Complex next3 = {w[k + 2], -w[k + 3]};
        const Complex wk1 = {csc1 * (wd1.r + next1.r), csc1 * (wd1.i + next1.i)};
        const Complex wk3 = {csc3 * (wd3.r + next3.r), csc3 * (wd3.i + next3.i)};
        wd1 = next1;
        wd3 = next3;
        StoreUpper(a + j, m, Butterfly<Conjugated>(a + j, m), wk1, wk3);
        StoreUpper(a + j + 2, m, Butterfly<Conjugated>(a + j + 2, m), wd1, wd3);
        const int j0 = m - j;
        StoreUpper(a + j0, m, Butterfly<Conjugated>(a + j0, m), Swap(wk1), Swap(wk3));
        StoreUpper(a + j0 - 2, m, Butterfly<Conjugated>(a + j0 - 2, m), Swap(wd1), Swap(wd3));
    }
    const Complex wk1 = {csc1 * (wd1.r + wn4r), csc1 * (wd1.i + wn4r)};
    const Complex wk3 = {csc3 * (wd3.r - wn4r), csc3 * (wd3.i - wn4r)};
    StoreUpper(a + mh - 2, m, Butterfly<Conjugated>(a + mh - 2, m), wk1, wk3);
    StoreMiddle(a + mh, m, Butterfly<Conjugated>(a + mh, m), wn4r);
    StoreUpper(a + mh + 2, m, Butterfly<Conjugated>(a + mh + 2, m), Swap(wk1), Swap(wk3));
}

// 82af2158
void cftf1st(int n, float* a, const float* w)
{
    FirstPass<false>(n, a, w);
}

// 82af2870: the same from the conjugates
void cftb1st(int n, float* a, const float* w)
{
    FirstPass<true>(n, a, w);
}

// 82af2f98
void cftmdl1(int n, float* a, const float* w)
{
    const int mh = n >> 3;
    const int m = 2 * mh;
    const Upper start = Butterfly(a, m);
    Store(a + 2 * m, start.first);
    Store(a + 3 * m, start.third);
    int k = 0;
    for (int j = 2; j < mh; j += 2)
    {
        k += 4;
        const Complex wk1 = {w[k], w[k + 1]};
        const Complex wk3 = {w[k + 2], -w[k + 3]};
        StoreUpper(a + j, m, Butterfly(a + j, m), wk1, wk3);
        const int j0 = m - j;
        StoreUpper(a + j0, m, Butterfly(a + j0, m), Swap(wk1), Swap(wk3));
    }
    StoreMiddle(a + mh, m, Butterfly(a + mh, m), w[1]);
}

// one element of the pass below: every input has its own factor
void TwistedButterfly(float* a, int m, Complex wk1, Complex wk3, Complex wd1, Complex wd3)
{
    const Complex a0 = Load(a);
    const Complex a1 = Load(a + m);
    const Complex a2 = TimesI(Load(a + 2 * m));
    const Complex a3 = TimesI(Load(a + 3 * m));
    const Complex y0 = wk1 * (a0 + a2);
    const Complex y2 = wd1 * (a1 + a3);
    Store(a, y0 + y2);
    Store(a + m, y0 - y2);
    const Complex y1 = Conjugate(wk3) * (a0 - a2);
    const Complex y3 = Conjugate(wd3) * (a1 - a3);
    Store(a + 2 * m, y1 + y3);
    Store(a + 3 * m, y1 - y3);
}

// 82af3320
void cftmdl2(int n, float* a, const float* w)
{
    const int mh = n >> 3;
    const int m = 2 * mh;
    const float wn4r = w[1];
    {
        const Complex a0 = Load(a);
        const Complex a1 = Load(a + m);
        const Complex a2 = TimesI(Load(a + 2 * m));
        const Complex a3 = TimesI(Load(a + 3 * m));
        const Complex y0 = Turn(a1 + a3, wn4r);
        const Complex y1 = TimesI(Turn(a1 - a3, wn4r));
        Store(a, a0 + a2 + y0);
        Store(a + m, a0 + a2 - y0);
        Store(a + 2 * m, a0 - a2 + y1);
        Store(a + 3 * m, a0 - a2 - y1);
    }
    int k = 0;
    int kr = 2 * m;
    for (int j = 2; j < mh; j += 2)
    {
        k += 4;
        kr -= 4;
        const Complex wk1 = {w[k], w[k + 1]};
        const Complex wk3 = {w[k + 2], -w[k + 3]};
        const Complex wd1 = {w[kr + 1], w[kr]};
        const Complex wd3 = {-w[kr + 3], w[kr + 2]};
        TwistedButterfly(a + j, m, wk1, wk3, wd1, wd3);
        TwistedButterfly(a + m - j, m, Swap(wd1), Swap(wd3), Swap(wk1), Swap(wk3));
    }
    const Complex wk1 = {w[m], w[m + 1]};
    TwistedButterfly(a + mh, m, wk1, {wk1.i, -wk1.r}, Swap(wk1), {-wk1.r, wk1.i});
}

// the last radix 4 pass over four elements, the second pair turned by 90 degrees
void StoreLast(float* a, Complex y0, Complex y1, Complex y2, Complex y3)
{
    Store(a, y0 + y2 + (y1 + y3));
    Store(a + 2, y0 + y2 - (y1 + y3));
    Store(a + 4, y0 - y2 + TimesI(y1 - y3));
    Store(a + 6, y0 - y2 - TimesI(y1 - y3));
}

// the same with the factors of an odd group
void StoreLastTurned(float* a, Complex y0, Complex y1, Complex y2, Complex y3, float wn4r)
{
    const Complex first = y0 + TimesI(y2);
    const Complex firstTurned = Turn(y1 + TimesI(y3), wn4r);
    const Complex second = y0 - TimesI(y2);
    const Complex secondTurned = TimesI(Turn(y1 - TimesI(y3), wn4r));
    Store(a, first + firstTurned);
    Store(a + 2, first - firstTurned);
    Store(a + 4, second + secondTurned);
    Store(a + 6, second - secondTurned);
}

// 82af3760: 16 elements
void cftf161(float* a, const float* w)
{
    const float wn4r = w[1];
    const float wk1i = wn4r * w[2];
    const Complex wk1 = {w[2] + wk1i, wk1i};
    const Upper u0 = Butterfly(a, 8);
    const Upper u1 = Butterfly(a + 2, 8);
    const Upper u2 = Butterfly(a + 4, 8);
    const Upper u3 = Butterfly(a + 6, 8);
    const Complex y9 = wk1 * u1.first;
    const Complex y10 = Turn(u2.first, wn4r);
    const Complex y11 = Swap(wk1) * u3.first;
    const Complex y13 = Swap(wk1) * u1.third;
    const Complex y14 = Turn(u2.third, wn4r);
    const Complex y15 = wk1 * u3.third;
    StoreLast(a + 16, u0.first, y9, y10, y11);
    StoreLast(a + 24, u0.third, y13, TimesI(y14), Complex{} - y15);
    StoreLast(a, Load(a), Load(a + 2), Load(a + 4), Load(a + 6));
    StoreLastTurned(a + 8, Load(a + 8), Load(a + 10), Load(a + 12), Load(a + 14), wn4r);
}

// 82af3b80: 16 elements of an odd group
void cftf162(float* a, const float* w)
{
    const float wn4r = w[1];
    const Complex wk1 = {w[4], w[5]};
    const Complex wk3 = {w[6], w[7]};
    const Complex wk2 = {w[8], w[9]};
    Complex plus[8];
    Complex minus[8];
    for (int j = 0; j < 8; ++j)
    {
        const Complex low = Load(a + 2 * j);
        const Complex high = TimesI(Load(a + 2 * j + 16));
        plus[j] = low + high;
        minus[j] = low - high;
    }

    Complex x = Turn(plus[4], wn4r);
    const Complex y0 = plus[0] + x;
    const Complex y4 = plus[0] - x;
    x = TimesI(Turn(minus[4], wn4r));
    const Complex y8 = minus[0] + x;
    const Complex y12 = minus[0] - x;

    Complex z = wk1 * plus[1];
    x = Swap(wk3) * plus[5];
    const Complex y1 = z + x;
    const Complex y5 = z - x;
    z = wk3 * minus[1];
    x = Conjugate(wk1) * minus[5];
    const Complex y9 = z - x;
    const Complex y13 = z + x;

    z = wk2 * plus[2];
    x = Swap(wk2) * plus[6];
    const Complex y2 = z + x;
    const Complex y6 = z - x;
    z = Swap(wk2) * minus[2];
    x = wk2 * minus[6];
    const Complex y10 = z - x;
    const Complex y14 = z + x;

    z = wk3 * plus[3];
    x = Swap(wk1) * plus[7];
    const Complex y3 = z + x;
    const Complex y7 = z - x;
    z = Conjugate(Swap(wk1)) * minus[3];
    x = Swap(wk3) * minus[7];
    const Complex y11 = z + x;
    const Complex y15 = z - x;

    StoreLast(a, y0, y1, y2, y3);
    StoreLastTurned(a + 8, y4, y5, y6, y7, wn4r);
    StoreLast(a + 16, y8, y9, y10, Complex{} - y11);
    StoreLastTurned(a + 24, y12, y13, y14, Complex{} - y15, wn4r);
}

// 82af40c0: 8 elements
void cftf081(float* a, const float* w)
{
    const float wn4r = w[1];
    const Upper u0 = Butterfly(a, 4);
    const Upper u1 = Butterfly(a + 2, 4);
    const Complex y0 = Load(a);
    const Complex y1 = Load(a + 2);
    const Complex y2 = Load(a + 4);
    const Complex y3 = TimesI(Load(a + 6));
    const Complex y5 = Turn(u1.first, wn4r);
    const Complex y7 = TimesI(Turn(u1.third, wn4r));
    Store(a, y0 + y1);
    Store(a + 2, y0 - y1);
    Store(a + 4, y2 + y3);
    Store(a + 6, y2 - y3);
    Store(a + 8, u0.first + y5);
    Store(a + 10, u0.first - y5);
    Store(a + 12, u0.third + y7);
    Store(a + 14, u0.third - y7);
}

// 82af4248: 8 elements of an odd group
void cftf082(float* a, const float* w)
{
    const float wn4r = w[1];
    const Complex wk1 = {w[4], w[5]};
    Complex plus[4];
    Complex minus[4];
    for (int j = 0; j < 4; ++j)
    {
        const Complex low = Load(a + 2 * j);
        const Complex high = TimesI(Load(a + 2 * j + 8));
        plus[j] = low + high;
        minus[j] = low - high;
    }
    Complex x = Turn(plus[2], wn4r);
    const Complex y0 = plus[0] + x;
    const Complex y2 = plus[0] - x;
    x = TimesI(Turn(minus[2], wn4r));
    const Complex y4 = minus[0] + x;
    const Complex y6 = minus[0] - x;
    const Complex c = wk1 * plus[1];
    const Complex d = Swap(wk1) * plus[3];
    const Complex e = Swap(wk1) * minus[1];
    const Complex f = wk1 * minus[3];
    Store(a, y0 + (c + d));
    Store(a + 2, y0 - (c + d));
    Store(a + 4, y2 + TimesI(c - d));
    Store(a + 6, y2 - TimesI(c - d));
    Store(a + 8, y4 + (e - f));
    Store(a + 10, y4 - (e - f));
    Store(a + 12, y6 + TimesI(e + f));
    Store(a + 14, y6 - TimesI(e + f));
}

// 82af47e8: the last passes of a group of 128 or 64 values
void cftfx41(int n, float* a, int nw, const float* w)
{
    if (n == 128)
    {
        cftf161(a, w + nw - 8);
        cftf162(a + 32, w + nw - 32);
        cftf161(a + 64, w + nw - 8);
        cftf161(a + 96, w + nw - 8);
        return;
    }
    cftf081(a, w + nw - 16);
    cftf082(a + 16, w + nw - 16);
    cftf081(a + 32, w + nw - 16);
    cftf081(a + 48, w + nw - 16);
}

void cftfx42(int n, float* a, int nw, const float* w)
{
    if (n == 128)
    {
        cftf161(a, w + nw - 8);
        cftf162(a + 32, w + nw - 32);
        cftf161(a + 64, w + nw - 8);
        cftf162(a + 96, w + nw - 32);
        return;
    }
    cftf081(a, w + nw - 16);
    cftf082(a + 16, w + nw - 16);
    cftf081(a + 32, w + nw - 16);
    cftf082(a + 48, w + nw - 16);
}

// 82af4888
void cftexp1(int n, float* a, int nw, const float* w)
{
    int l = n >> 2;
    for (; l > 128; l >>= 2)
    {
        for (int k = l; k < n; k <<= 2)
        {
            for (int j = k - l; j < n; j += 4 * k)
            {
                cftmdl1(l, a + j, w + nw - (l >> 1));
                cftmdl2(l, a + k + j, w + nw - l);
                cftmdl1(l, a + 2 * k + j, w + nw - (l >> 1));
            }
        }
        cftmdl1(l, a + n - l, w + nw - (l >> 1));
    }
    for (int k = l; k < n; k <<= 2)
    {
        for (int j = k - l; j < n; j += 4 * k)
        {
            cftmdl1(l, a + j, w + nw - (l >> 1));
            cftfx41(l, a + j, nw, w);
            cftmdl2(l, a + k + j, w + nw - l);
            cftfx42(l, a + k + j, nw, w);
            cftmdl1(l, a + 2 * k + j, w + nw - (l >> 1));
            cftfx41(l, a + 2 * k + j, nw, w);
        }
    }
    cftmdl1(l, a + n - l, w + nw - (l >> 1));
    cftfx41(l, a + n - l, nw, w);
}

// 82af4c60
void cftexp2(int n, float* a, int nw, const float* w)
{
    const int m = n >> 1;
    int l = n >> 2;
    for (; l > 128; l >>= 2)
    {
        for (int k = l; k < m; k <<= 2)
        {
            for (int j = k - l; j < m; j += 2 * k)
            {
                cftmdl1(l, a + j, w + nw - (l >> 1));
                cftmdl1(l, a + m + j, w + nw - (l >> 1));
            }
            for (int j = 2 * k - l; j < m; j += 4 * k)
            {
                cftmdl2(l, a + j, w + nw - l);
                cftmdl2(l, a + m + j, w + nw - l);
            }
        }
    }
    for (int k = l; k < m; k <<= 2)
    {
        for (int j = k - l; j < m; j += 2 * k)
        {
            cftmdl1(l, a + j, w + nw - (l >> 1));
            cftfx41(l, a + j, nw, w);
            cftmdl1(l, a + m + j, w + nw - (l >> 1));
            cftfx41(l, a + m + j, nw, w);
        }
        for (int j = 2 * k - l; j < m; j += 4 * k)
        {
            cftmdl2(l, a + j, w + nw - l);
            cftfx42(l, a + j, nw, w);
            cftmdl2(l, a + m + j, w + nw - l);
            cftfx42(l, a + m + j, nw, w);
        }
    }
}

// from this size on the passes recurse, to stay in the cache
constexpr int kRecursive = 512;

void cftrec2(int n, float* a, int nw, const float* w);

// 82af5060
void cftrec1(int n, float* a, int nw, const float* w)
{
    cftmdl1(n, a, w + nw - (n >> 1));
    if (n <= kRecursive)
    {
        cftexp1(n, a, nw, w);
        return;
    }
    const int m = n >> 2;
    cftrec1(m, a, nw, w);
    cftrec2(m, a + m, nw, w);
    cftrec1(m, a + 2 * m, nw, w);
    cftrec1(m, a + 3 * m, nw, w);
}

// 82af5140
void cftrec2(int n, float* a, int nw, const float* w)
{
    cftmdl2(n, a, w + nw - n);
    if (n <= kRecursive)
    {
        cftexp2(n, a, nw, w);
        return;
    }
    const int m = n >> 2;
    cftrec1(m, a, nw, w);
    cftrec2(m, a + m, nw, w);
    cftrec1(m, a + 2 * m, nw, w);
    cftrec2(m, a + 3 * m, nw, w);
}

// the passes behind the first one
void cftpasses(int n, float* a, int nw, const float* w)
{
    const int m = n >> 2;
    if (n > kRecursive)
    {
        cftrec1(m, a, nw, w);
        cftrec2(m, a + m, nw, w);
        cftrec1(m, a + 2 * m, nw, w);
        cftrec1(m, a + 3 * m, nw, w);
    }
    else if (m > 32)
    {
        cftexp1(n, a, nw, w);
    }
    else
    {
        cftfx41(n, a, nw, w);
    }
}

void cftx020(float* a)
{
    const Complex first = Load(a);
    const Complex second = Load(a + 2);
    Store(a, first + second);
    Store(a + 2, first - second);
}

// four elements, forwards or backwards
void cft040(float* a, bool backwards)
{
    const Complex x0 = Load(a) + Load(a + 4);
    const Complex x1 = Load(a) - Load(a + 4);
    const Complex x2 = Load(a + 2) + Load(a + 6);
    Complex x3 = TimesI(Load(a + 2) - Load(a + 6));
    if (backwards)
        x3 = Complex{} - x3;
    Store(a, x0 + x2);
    Store(a + 2, x1 + x3);
    Store(a + 4, x0 - x2);
    Store(a + 6, x1 - x3);
}

// 82af5218: the complex transform, forwards
void cftfsub(int n, float* a, int* ip, int nw, const float* w)
{
    if (n > 32)
    {
        cftf1st(n, a, w + nw - (n >> 2));
        cftpasses(n, a, nw, w);
        bitrv2(n, ip, a);
    }
    else if (n == 32)
    {
        cftf161(a, w + nw - 8);
        bitrv216(a);
    }
    else if (n > 8)
    {
        cftf081(a, w);
        bitrv208(a);
    }
    else if (n == 8)
    {
        cft040(a, false);
    }
    else if (n == 4)
    {
        cftx020(a);
    }
}

// 82af5560: backwards
void cftbsub(int n, float* a, int* ip, int nw, const float* w)
{
    if (n > 32)
    {
        cftb1st(n, a, w + nw - (n >> 2));
        cftpasses(n, a, nw, w);
        bitrv2conj(n, ip, a);
    }
    else if (n == 32)
    {
        cftf161(a, w + nw - 8);
        bitrv216neg(a);
    }
    else if (n > 8)
    {
        cftf081(a, w);
        bitrv208neg(a);
    }
    else if (n == 8)
    {
        cft040(a, true);
    }
    else if (n == 4)
    {
        cftx020(a);
    }
}
}  // namespace

void rdft(int n, int isgn, float* a, int* ip, float* w)
{
    int nw = ip[0];
    if (n > nw << 2)
    {
        nw = n >> 2;
        makewt(nw, ip, w);
    }
    int nc = ip[1];
    if (n > nc << 2)
    {
        nc = n >> 2;
        makect(nc, ip, w + nw);
    }
    if (isgn >= 0)
    {
        if (n > 4)
        {
            cftfsub(n, a, ip + 2, nw, w);
            rftfsub(n, a, nc, w + nw);
        }
        else if (n == 4)
        {
            cftfsub(n, a, ip + 2, nw, w);
        }
        const float xi = a[0] - a[1];
        a[0] += a[1];
        a[1] = xi;
        return;
    }
    a[1] = 0.5f * (a[0] - a[1]);
    a[0] -= a[1];
    if (n > 4)
    {
        rftbsub(n, a, nc, w + nw);
        cftbsub(n, a, ip + 2, nw, w);
    }
    else if (n == 4)
    {
        cftbsub(n, a, ip + 2, nw, w);
    }
}

void ddct(int n, int isgn, float* a, int* ip, float* w)
{
    int nw = ip[0];
    if (n > nw << 2)
    {
        nw = n >> 2;
        makewt(nw, ip, w);
    }
    int nc = ip[1];
    if (n > nc)
    {
        nc = n;
        makect(nc, ip, w + nw);
    }
    if (isgn < 0)
    {
        const float xr = a[n - 1];
        for (int j = n - 2; j >= 2; j -= 2)
        {
            a[j + 1] = a[j] - a[j - 1];
            a[j] += a[j - 1];
        }
        a[1] = a[0] - xr;
        a[0] += xr;
        if (n > 4)
        {
            rftbsub(n, a, nc, w + nw);
            cftbsub(n, a, ip + 2, nw, w);
        }
        else if (n == 4)
        {
            cftbsub(n, a, ip + 2, nw, w);
        }
    }
    dctsub(n, a, nc, w + nw);
    if (isgn >= 0)
    {
        if (n > 4)
        {
            cftfsub(n, a, ip + 2, nw, w);
            rftfsub(n, a, nc, w + nw);
        }
        else if (n == 4)
        {
            cftfsub(n, a, ip + 2, nw, w);
        }
        const float xr = a[0] - a[1];
        a[0] += a[1];
        for (int j = 2; j < n; j += 2)
        {
            a[j - 1] = a[j] - a[j + 1];
            a[j] += a[j + 1];
        }
        a[n - 1] = xr;
    }
}
