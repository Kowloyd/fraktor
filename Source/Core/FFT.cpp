// FRAKTOR — (c) fiftONE3 — FFT.cpp
#include "FFT.h"
#include "DspMath.h"

#include <utility>

namespace fraktor
{

void FFT::prepare(int order)
{
    n = 1 << order;
    bitrev.assign(static_cast<size_t>(n), 0);
    for (int i = 0; i < n; ++i)
    {
        int r = 0;
        for (int b = 0; b < order; ++b)
            if (i & (1 << b)) r |= 1 << (order - 1 - b);
        bitrev[static_cast<size_t>(i)] = r;
    }
    twiddle.resize(static_cast<size_t>(n / 2));
    for (int k = 0; k < n / 2; ++k)
    {
        const double a = -kTwoPi * k / n;
        twiddle[static_cast<size_t>(k)] = { static_cast<float>(std::cos(a)), static_cast<float>(std::sin(a)) };
    }
}

void FFT::perform(std::complex<float>* x, bool inverse) const noexcept
{
    for (int i = 0; i < n; ++i)
    {
        const int j = bitrev[static_cast<size_t>(i)];
        if (j > i) std::swap(x[i], x[j]);
    }
    for (int len = 2; len <= n; len <<= 1)
    {
        const int half = len >> 1;
        const int step = n / len;
        for (int start = 0; start < n; start += len)
        {
            for (int k = 0; k < half; ++k)
            {
                std::complex<float> w = twiddle[static_cast<size_t>(k * step)];
                if (inverse) w = std::conj(w);
                const std::complex<float> u = x[start + k];
                const std::complex<float> t = w * x[start + k + half];
                x[start + k]        = u + t;
                x[start + k + half] = u - t;
            }
        }
    }
}

} // namespace fraktor
