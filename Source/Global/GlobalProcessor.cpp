// FRAKTOR — (c) fiftONE3 — GlobalProcessor.cpp
#include "GlobalProcessor.h"

namespace fraktor
{

void GlobalProcessor::prepare(double sampleRate, int maxBlock)
{
    sr = sampleRate;
    for (auto& d : dryDelay) d.prepare(65536);
    dryNow.allocate(maxBlock);
    inS.prepare(sr, 0.02); outS.prepare(sr, 0.02); mixS.prepare(sr, 0.02);
    widthS.prepare(sr, 0.02); bypassS.prepare(sr, 0.02); agS.prepare(sr, 0.05);
    agS.setImmediate(1.f);
    dryRms.prepare(sr, 300.f); wetRms.prepare(sr, 300.f);
    limAtt = static_cast<float>(1.0 - std::exp(-1.0 / (0.0005 * sr)));
    limRel = static_cast<float>(1.0 - std::exp(-1.0 / (0.080 * sr)));
    lastTone = -999.f; lastLow = lastHigh = -1.f;
    reset();
}

void GlobalProcessor::reset() noexcept
{
    for (auto& d : dryDelay) d.reset();
    for (int c = 0; c < 2; ++c)
    {
        toneLow[c].reset(); toneHigh[c].reset();
        for (auto& b : lowCut[c]) b.reset();
        for (auto& b : highCut[c]) b.reset();
    }
    dryRms.reset(); wetRms.reset();
    limEnv = 0.f;
}

void GlobalProcessor::updateFilters(const ParamSnapshot& p) noexcept
{
    const float tone = p[PID::GlobalTone], lo = p[PID::GlobalLowCut], hi = p[PID::GlobalHighCut];
    if (tone != lastTone)
    {
        const double t = tone / 100.0 * 6.0;
        for (int c = 0; c < 2; ++c)
        {
            toneLow[c].set(Biquad::Type::LowShelf, sr, 700.0, 0.5, -t);
            toneHigh[c].set(Biquad::Type::HighShelf, sr, 700.0, 0.5, t);
        }
        lastTone = tone;
    }
    if (std::fabs(lo - lastLow) > 0.05f)
    {
        // 24 dB/oct Butterworth (Q 0.541 + 1.307)
        for (int c = 0; c < 2; ++c)
        {
            lowCut[c][0].set(Biquad::Type::Highpass, sr, lo, 0.5412);
            lowCut[c][1].set(Biquad::Type::Highpass, sr, lo, 1.3066);
        }
        lastLow = lo;
    }
    if (std::fabs(hi - lastHigh) > 1.f)
    {
        for (int c = 0; c < 2; ++c)
        {
            highCut[c][0].set(Biquad::Type::Lowpass, sr, hi, 0.5412);
            highCut[c][1].set(Biquad::Type::Lowpass, sr, hi, 1.3066);
        }
        lastHigh = hi;
    }
}

void GlobalProcessor::processInput(StereoView io, const ParamSnapshot& p) noexcept
{
    const int n = std::min(io.n, dryNow.size());
    dryNow.copyFrom({ io.l, io.r, n });
    inS.setTarget(dbToGain(p[PID::GlobalInput]));
    float peak = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float g = inS.next();
        io.l[i] *= g; io.r[i] *= g;
        peak = std::max(peak, std::max(std::fabs(io.l[i]), std::fabs(io.r[i])));
    }
    inPeak.store(peak, std::memory_order_relaxed);
}

void GlobalProcessor::processOutput(StereoView io, const ParamSnapshot& p, int latency) noexcept
{
    updateFilters(p);
    const int n = std::min(io.n, dryNow.size());
    const bool lowCutOn = p[PID::GlobalLowCut] > 10.5f;
    const bool highCutOn = p[PID::GlobalHighCut] < 21900.f;
    const bool autoGain = p.b(PID::GlobalAutoGain);
    const bool delta = p.b(PID::GlobalDelta);
    const bool limiter = p.b(PID::GlobalLimiter);
    const float ceiling = dbToGain(p[PID::GlobalCeiling]);

    outS.setTarget(dbToGain(p[PID::GlobalOutput]));
    mixS.setTarget(p.pct(PID::GlobalMix));
    widthS.setTarget(p.pct(PID::GlobalWidth));
    bypassS.setTarget(p.b(PID::GlobalBypass) ? 1.f : 0.f);

    float peak = 0.f, grMax = 0.f;
    float wet[2], dry[2];
    for (int i = 0; i < n; ++i)
    {
        dryDelay[0].push(dryNow.left()[i]);
        dryDelay[1].push(dryNow.right()[i]);
        dry[0] = dryDelay[0].readInt(latency);
        dry[1] = dryDelay[1].readInt(latency);
        wet[0] = io.l[i]; wet[1] = io.r[i];

        for (int c = 0; c < 2; ++c)
        {
            float x = toneHigh[c].process(toneLow[c].process(wet[c]));
            if (lowCutOn)  x = lowCut[c][1].process(lowCut[c][0].process(x));
            if (highCutOn) x = highCut[c][1].process(highCut[c][0].process(x));
            wet[c] = x;
        }
        // stereo width (M/S)
        const float w = widthS.next();
        const float m = 0.5f * (wet[0] + wet[1]), s = 0.5f * (wet[0] - wet[1]) * w;
        const float og = outS.next();
        wet[0] = (m + s) * og; wet[1] = (m - s) * og;

        // auto gain: match wet loudness to the dry input (+-24 dB)
        dryRms.process(0.5f * (dry[0] + dry[1]));
        wetRms.process(0.5f * (wet[0] + wet[1]));
        float agTarget = 1.f;
        if (autoGain && wetRms.rms() > 1.0e-5f && dryRms.rms() > 1.0e-5f)
            agTarget = clampv(dryRms.rms() / wetRms.rms(), dbToGain(-24.f), dbToGain(24.f));
        agS.setTarget(autoGain ? agTarget : 1.f);
        const float ag = agS.next();
        wet[0] *= ag; wet[1] *= ag;

        const float mix = mixS.next();
        float out[2];
        for (int c = 0; c < 2; ++c)
            out[c] = delta ? (wet[c] - dry[c]) : dry[c] + (wet[c] - dry[c]) * mix;

        // output limiter (peak, 0.5 ms attack / 80 ms release) at the ceiling
        if (limiter)
        {
            const float pk = std::max(std::fabs(out[0]), std::fabs(out[1]));
            limEnv += (pk - limEnv) * (pk > limEnv ? limAtt : limRel);
            const float g = limEnv > ceiling ? ceiling / limEnv : 1.f;
            out[0] *= g; out[1] *= g;
            grMax = std::max(grMax, -gainToDb(g));
        }
        // ceiling (always active safety)
        for (auto& o : out) o = clampv(sanitise(o), -ceiling, ceiling);

        // global bypass crossfade to the latency-aligned dry signal
        const float bp = bypassS.next();
        io.l[i] = out[0] + (dry[0] - out[0]) * bp;
        io.r[i] = out[1] + (dry[1] - out[1]) * bp;
        peak = std::max(peak, std::max(std::fabs(io.l[i]), std::fabs(io.r[i])));
    }
    outPeak.store(peak, std::memory_order_relaxed);
    limGr.store(grMax, std::memory_order_relaxed);
    agDb.store(gainToDb(agS.getCurrent()), std::memory_order_relaxed);
}

} // namespace fraktor
