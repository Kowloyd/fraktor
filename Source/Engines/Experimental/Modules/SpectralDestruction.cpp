// FRAKTOR — (c) fiftONE3 — SpectralDestruction.cpp
#include "SpectralDestruction.h"

namespace fraktor
{

namespace
{
    inline float wrapPi(float x) noexcept
    {
        x = std::fmod(x + kPiF, kTwoPiF);
        if (x < 0.f) x += kTwoPiF;
        return x - kPiF;
    }
}

void SpectralDestruction::prepare(double sampleRate, int)
{
    sr = sampleRate;
    for (int o = kMinOrder; o <= kMaxOrder; ++o) ffts[o - kMinOrder].prepare(o);
    const size_t bins = kMaxSize / 2 + 1;
    window.assign(kMaxSize, 0.f);
    spectrum.assign(kMaxSize, {});
    for (auto* v : { &mag, &bin, &outMag, &outBin, &phaseIn }) v->assign(bins, 0.f);
    prefix.assign(bins + 1, 0.f);
    for (auto& c : ch)
    {
        c.inFrame.assign(kMaxSize, 0.f);
        c.outAccum.assign(kMaxSize, 0.f);
        for (auto* v : { &c.lastPhase, &c.sumPhase, &c.smearMag, &c.frozenMag, &c.frozenBin, &c.fbMag })
            v->assign(bins, 0.f);
    }
    fadeStep = static_cast<float>(1.0 / std::max(1.0, 0.008 * sr));
    fadeGain = 1.f;
    order = -1;
    wantedOrder = 11;
    setOrder(11);
}

void SpectralDestruction::setOrder(int newOrder) noexcept
{
    newOrder = clampv(newOrder, kMinOrder, kMaxOrder);
    if (newOrder == order) return;
    order = newOrder;
    size = 1 << order;
    hop = size / kOverlap;
    for (int n = 0; n < size; ++n)
        window[static_cast<size_t>(n)] = 0.5f - 0.5f * static_cast<float>(std::cos(kTwoPi * n / size));   // periodic Hann
    reset();
}

void SpectralDestruction::reset() noexcept
{
    hopPos = 0;
    started = false;
    for (auto& c : ch)
    {
        std::fill(c.inFrame.begin(), c.inFrame.end(), 0.f);
        std::fill(c.outAccum.begin(), c.outAccum.end(), 0.f);
        for (auto* v : { &c.lastPhase, &c.sumPhase, &c.smearMag, &c.frozenMag, &c.frozenBin, &c.fbMag })
            std::fill(v->begin(), v->end(), 0.f);
        c.frozenValid = false;
    }
}

void SpectralDestruction::configure(const ParamSnapshot& p, const ProcessContext& ctx) noexcept
{
    int o = kMinOrder + clampv(p.i(PID::SpecFftSize), 0, kMaxOrder - kMinOrder);
    if (ctx.ecoMode) o = std::min(o, 10);
    wantedOrder = o;
    if (! started) setOrder(o);          // nothing audible yet: apply immediately
}

void SpectralDestruction::processFrame(int c, const ParamSnapshot& p) noexcept
{
    Channel& C = ch[c];
    const FFT& fft = ffts[order - kMinOrder];
    const int N = size, half = N / 2;
    const float expect = kTwoPiF * static_cast<float>(hop) / static_cast<float>(N);

    for (int n = 0; n < N; ++n)
        spectrum[static_cast<size_t>(n)] = { C.inFrame[static_cast<size_t>(n)] * window[static_cast<size_t>(n)], 0.f };
    fft.perform(spectrum.data(), false);

    const bool freeze = p.b(PID::SpecFreeze);
    const float smear = p.pct(PID::SpecSmear) * 0.97f;
    const float blur = p.pct(PID::SpecBlur);
    const float density = p.pct(PID::SpecDensity);
    const float random = p.pct(PID::SpecRandom);
    const float fb = p.pct(PID::SpecFeedback) * 0.8f;
    const float ratio = std::pow(2.f, p[PID::SpecShift] / 12.f);
    const bool shifting = std::fabs(ratio - 1.f) > 1.0e-4f;

    // ---- analysis
    float inEnergy = 0.f;
    for (int k = 0; k <= half; ++k)
    {
        const auto z = spectrum[static_cast<size_t>(k)];
        const float m = std::abs(z);
        const float ph = std::arg(z);
        const float delta = wrapPi(ph - C.lastPhase[static_cast<size_t>(k)] - expect * static_cast<float>(k));
        C.lastPhase[static_cast<size_t>(k)] = ph;
        mag[static_cast<size_t>(k)] = m;
        phaseIn[static_cast<size_t>(k)] = ph;
        bin[static_cast<size_t>(k)] = static_cast<float>(k) + delta / expect;
        inEnergy += m * m;
    }

    // ---- freeze
    if (freeze)
    {
        if (! C.frozenValid)
        {
            std::copy(mag.begin(), mag.begin() + half + 1, C.frozenMag.begin());
            std::copy(bin.begin(), bin.begin() + half + 1, C.frozenBin.begin());
            C.frozenValid = true;
        }
        std::copy(C.frozenMag.begin(), C.frozenMag.begin() + half + 1, mag.begin());
        std::copy(C.frozenBin.begin(), C.frozenBin.begin() + half + 1, bin.begin());
    }
    else C.frozenValid = false;

    // ---- smear (temporal)
    if (smear > 0.f)
        for (int k = 0; k <= half; ++k)
        {
            float& s = C.smearMag[static_cast<size_t>(k)];
            s = smear * s + (1.f - smear) * mag[static_cast<size_t>(k)];
            mag[static_cast<size_t>(k)] = std::max(mag[static_cast<size_t>(k)] * (1.f - smear), s);
        }

    // ---- feedback
    if (fb > 0.f)
        for (int k = 0; k <= half; ++k) mag[static_cast<size_t>(k)] += fb * C.fbMag[static_cast<size_t>(k)];

    // ---- blur (frequency)
    const int radius = static_cast<int>(blur * 24.f);
    if (radius > 0)
    {
        prefix[0] = 0.f;
        for (int k = 0; k <= half; ++k) prefix[static_cast<size_t>(k + 1)] = prefix[static_cast<size_t>(k)] + mag[static_cast<size_t>(k)];
        for (int k = 0; k <= half; ++k)
        {
            const int a = std::max(0, k - radius), b = std::min(half, k + radius);
            const float avg = (prefix[static_cast<size_t>(b + 1)] - prefix[static_cast<size_t>(a)]) / static_cast<float>(b - a + 1);
            mag[static_cast<size_t>(k)] = lerp(mag[static_cast<size_t>(k)], avg, blur);
        }
    }

    // ---- density gate
    if (density < 0.999f)
    {
        float mx = 0.f;
        for (int k = 0; k <= half; ++k) mx = std::max(mx, mag[static_cast<size_t>(k)]);
        const float thr = mx * (1.f - density) * (1.f - density) * 0.5f;
        for (int k = 0; k <= half; ++k) if (mag[static_cast<size_t>(k)] < thr) mag[static_cast<size_t>(k)] = 0.f;
    }

    // ---- random magnitude jitter
    if (random > 0.f)
        for (int k = 0; k <= half; ++k) mag[static_cast<size_t>(k)] *= std::max(0.f, 1.f + random * rng.nextBipolar());

    // ---- shift (bin remap)
    if (shifting)
    {
        std::fill(outMag.begin(), outMag.begin() + half + 1, 0.f);
        std::fill(outBin.begin(), outBin.begin() + half + 1, 0.f);
        for (int k = 0; k <= half; ++k)
        {
            const int nk = static_cast<int>(std::lround(k * ratio));
            if (nk < 0 || nk > half) continue;
            outMag[static_cast<size_t>(nk)] += mag[static_cast<size_t>(k)];
            outBin[static_cast<size_t>(nk)] = bin[static_cast<size_t>(k)] * ratio;
        }
    }
    else
    {
        std::copy(mag.begin(), mag.begin() + half + 1, outMag.begin());
        std::copy(bin.begin(), bin.begin() + half + 1, outBin.begin());
    }

    // ---- energy guard for feedback / smear accumulation
    float outEnergy = 0.f;
    for (int k = 0; k <= half; ++k) outEnergy += outMag[static_cast<size_t>(k)] * outMag[static_cast<size_t>(k)];
    const float maxEnergy = std::max(inEnergy, 1.0e-6f) * 4.f + (freeze ? outEnergy : 0.f);
    if (outEnergy > maxEnergy && outEnergy > 0.f)
    {
        const float g = std::sqrt(maxEnergy / outEnergy);
        for (int k = 0; k <= half; ++k) outMag[static_cast<size_t>(k)] *= g;
    }
    std::copy(outMag.begin(), outMag.begin() + half + 1, C.fbMag.begin());

    // ---- synthesis
    const bool vocoder = shifting || freeze || random > 0.f;
    for (int k = 0; k <= half; ++k)
    {
        float ph;
        float& acc = C.sumPhase[static_cast<size_t>(k)];
        if (vocoder)
        {
            acc = wrapPi(acc + expect * outBin[static_cast<size_t>(k)]);
            ph = acc + random * kPiF * rng.nextBipolar();
        }
        else
        {
            ph = phaseIn[static_cast<size_t>(k)];
            acc = ph;                                   // keeps the vocoder phase continuous
        }
        spectrum[static_cast<size_t>(k)] = std::polar(outMag[static_cast<size_t>(k)], ph);
    }
    spectrum[0] = { spectrum[0].real(), 0.f };
    spectrum[static_cast<size_t>(half)] = { spectrum[static_cast<size_t>(half)].real(), 0.f };
    for (int k = 1; k < half; ++k) spectrum[static_cast<size_t>(N - k)] = std::conj(spectrum[static_cast<size_t>(k)]);
    fft.perform(spectrum.data(), true);

    // overlap-add: shift accumulator by one hop, then add the new frame
    std::copy(C.outAccum.begin() + hop, C.outAccum.begin() + N, C.outAccum.begin());
    std::fill(C.outAccum.begin() + (N - hop), C.outAccum.begin() + N, 0.f);
    const float scale = 1.f / (static_cast<float>(N) * 1.5f);   // sum of Hann^2 at 75% overlap = 1.5
    for (int n = 0; n < N; ++n)
        C.outAccum[static_cast<size_t>(n)] += spectrum[static_cast<size_t>(n)].real() * window[static_cast<size_t>(n)] * scale;
    // slide the input frame by one hop
    std::copy(C.inFrame.begin() + hop, C.inFrame.begin() + N, C.inFrame.begin());
}

void SpectralDestruction::process(StereoView io, const ParamSnapshot& p, const ProcessContext&, const ModuleIO&) noexcept
{
    float* chans[2] = { io.l, io.r };
    for (int i = 0; i < io.n; ++i)
    {
        for (int c = 0; c < 2; ++c)
        {
            ch[c].inFrame[static_cast<size_t>(size - hop + hopPos)] = chans[c][i];
            chans[c][i] = ch[c].outAccum[static_cast<size_t>(hopPos)] * fadeGain;
        }
        started = true;
        if (++hopPos == hop)
        {
            processFrame(0, p);
            processFrame(1, p);
            hopPos = 0;
        }
        // click-free FFT size change: fade out, switch at silence, fade in
        // (the new size delivers audio only after its latency: stay silent until then,
        //  otherwise the restarted signal would appear abruptly under the fade-in)
        if (wantedOrder != order)
        {
            fadeGain -= fadeStep;
            if (fadeGain <= 0.f) { fadeGain = 0.f; setOrder(wantedOrder); holdSamples = size; }
        }
        else if (holdSamples > 0) { --holdSamples; fadeGain = 0.f; }
        else if (fadeGain < 1.f) fadeGain = std::min(1.f, fadeGain + fadeStep);
    }
}

} // namespace fraktor
