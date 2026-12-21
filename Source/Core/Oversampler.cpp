// FRAKTOR — (c) fiftONE3 — Oversampler.cpp
#include "Oversampler.h"
#include "DspMath.h"

namespace fraktor
{

static double besselI0(double x) noexcept
{
    double sum = 1.0, term = 1.0;
    for (int k = 1; k < 40; ++k)
    {
        term *= (x / (2.0 * k)) * (x / (2.0 * k));
        sum += term;
        if (term < 1.0e-12 * sum) break;
    }
    return sum;
}

static constexpr int kStageTaps[Oversampler::kMaxLog2] = { 63, 31, 19, 19 };

// --------------------------------------------------------------------------
void HalfbandStage::design(int taps)
{
    numTaps = taps;
    c = (taps - 1) / 2;                     // odd by construction (taps = 4k+3)
    coeffs.clear(); offsets.clear();
    const double beta = 8.0;
    const double i0b = besselI0(beta);
    for (int k = 0; k < taps; k += 2)       // even k <=> (k - c) odd -> non-zero taps
    {
        const double m = static_cast<double>(k - c);
        const double x = m * 0.5;
        const double sinc = std::sin(kPi * x) / (kPi * x);
        const double r = 2.0 * k / (taps - 1) - 1.0;
        const double w = besselI0(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / i0b;
        coeffs.push_back(static_cast<float>(0.5 * sinc * w));
        offsets.push_back(k);
    }
    // Normalise so that the even branch sums to exactly 0.5 (unity DC gain).
    double s = 0.0;
    for (float v : coeffs) s += v;
    for (float& v : coeffs) v = static_cast<float>(v * 0.5 / s);
}

void HalfbandStage::prepare(int)
{
    int upCap = 1;   while (upCap < c + 4) upCap <<= 1;
    int downCap = 1; while (downCap < 2 * c + 4) downCap <<= 1;
    for (int ch = 0; ch < 2; ++ch)
    {
        upHist[ch].assign(static_cast<size_t>(upCap), 0.f);
        downHist[ch].assign(static_cast<size_t>(downCap), 0.f);
    }
    upMask = upCap - 1; downMask = downCap - 1;
    reset();
}

void HalfbandStage::reset() noexcept
{
    for (int ch = 0; ch < 2; ++ch)
    {
        std::fill(upHist[ch].begin(), upHist[ch].end(), 0.f);
        std::fill(downHist[ch].begin(), downHist[ch].end(), 0.f);
        upPos[ch] = downPos[ch] = 0;
    }
}

void HalfbandStage::upsample(int ch, const float* in, float* out, int n) noexcept
{
    float* h = upHist[ch].data();
    int pos = upPos[ch];
    const int oddDelay = (c - 1) / 2;
    const size_t nc = coeffs.size();
    for (int i = 0; i < n; ++i)
    {
        h[pos] = in[i];
        float even = 0.f;
        for (size_t j = 0; j < nc; ++j)
            even += coeffs[j] * h[(pos - offsets[j] / 2) & upMask];
        out[2 * i]     = 2.f * even;
        out[2 * i + 1] = h[(pos - oddDelay) & upMask];
        pos = (pos + 1) & upMask;
    }
    upPos[ch] = pos;
}

void HalfbandStage::downsample(int ch, const float* in, float* out, int n) noexcept
{
    float* h = downHist[ch].data();
    int pos = downPos[ch];
    const size_t nc = coeffs.size();
    for (int i = 0; i < n; ++i)
    {
        h[pos] = in[2 * i];
        float acc = 0.5f * h[(pos - c) & downMask];
        for (size_t j = 0; j < nc; ++j)
            acc += coeffs[j] * h[(pos - offsets[j]) & downMask];
        out[i] = flushDenormal(acc);
        pos = (pos + 1) & downMask;
        h[pos] = in[2 * i + 1];
        pos = (pos + 1) & downMask;
    }
    downPos[ch] = pos;
}

// --------------------------------------------------------------------------
void Oversampler::prepare(int maxBlockSize)
{
    maxBlock = maxBlockSize;
    for (int s = 0; s < kMaxLog2; ++s)
    {
        stages[s].design(kStageTaps[s]);
        stages[s].prepare(maxBlockSize << s);
    }
    for (int ch = 0; ch < 2; ++ch)
    {
        bufA[ch].assign(static_cast<size_t>(maxBlockSize << kMaxLog2), 0.f);
        bufB[ch].assign(static_cast<size_t>(maxBlockSize << kMaxLog2), 0.f);
    }
}

void Oversampler::reset() noexcept
{
    for (auto& s : stages) s.reset();
}

void Oversampler::setFactorLog2(int log2) noexcept
{
    log2 = clampv(log2, 0, kMaxLog2);
    if (log2 != factorLog2) { factorLog2 = log2; reset(); }
}

float Oversampler::latencyFor(int log2) noexcept
{
    float lat = 0.f;
    for (int s = 0; s < log2; ++s)
        lat += static_cast<float>((kStageTaps[s] - 1) / 2) / static_cast<float>(1 << s);
    return lat;
}

float Oversampler::getLatency() const noexcept { return latencyFor(factorLog2); }

StereoView Oversampler::upsample(const StereoView& in) noexcept
{
    lastN = std::min(in.n, maxBlock);
    const float* src[2] = { in.l, in.r };
    if (factorLog2 == 0)
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            std::copy(src[ch], src[ch] + lastN, bufA[ch].begin());
            result[ch] = bufA[ch].data();
        }
        return { result[0], result[1], lastN };
    }
    for (int ch = 0; ch < 2; ++ch)
    {
        const float* s = src[ch];
        int len = lastN;
        for (int st = 0; st < factorLog2; ++st)
        {
            float* d = (st % 2 == 0) ? bufA[ch].data() : bufB[ch].data();
            stages[st].upsample(ch, s, d, len);
            s = d; len *= 2;
        }
        result[ch] = const_cast<float*>(s);
    }
    return { result[0], result[1], lastN << factorLog2 };
}

void Oversampler::downsample(StereoView& out) noexcept
{
    float* dst[2] = { out.l, out.r };
    const int n = std::min(out.n, lastN);
    if (factorLog2 == 0)
    {
        for (int ch = 0; ch < 2; ++ch)
            std::copy(result[ch], result[ch] + n, dst[ch]);
        return;
    }
    for (int ch = 0; ch < 2; ++ch)
    {
        const float* s = result[ch];
        int len = n << (factorLog2 - 1);              // output length of the top stage
        for (int st = factorLog2 - 1; st >= 0; --st)
        {
            float* d;
            if (st == 0) d = dst[ch];
            else d = (s == bufA[ch].data()) ? bufB[ch].data() : bufA[ch].data();
            stages[st].downsample(ch, s, d, len);
            s = d; len /= 2;
        }
    }
}

} // namespace fraktor
