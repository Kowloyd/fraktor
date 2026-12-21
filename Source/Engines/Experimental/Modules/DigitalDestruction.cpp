// FRAKTOR — (c) fiftONE3 — DigitalDestruction.cpp
#include "DigitalDestruction.h"

namespace fraktor
{

void DigitalDestruction::prepare(double sampleRate, int)
{
    sr = sampleRate;
    const int cap = static_cast<int>(sr * 0.1) + 1;               // 100 ms glitch memory
    for (auto& b : loopBuf) b.assign(static_cast<size_t>(cap), 0.f);
    reset();
}

void DigitalDestruction::reset() noexcept
{
    for (auto& f : aaFilter) f.reset();
    holdPhase = 1.0; holdInc = 1.0; held[0] = held[1] = 0.f;
    for (auto& b : loopBuf) std::fill(b.begin(), b.end(), 0.f);
    loopWrite = loopLen = loopPos = loopRemaining = loopStart = 0;
    dropRemaining = 0;
    lastAaCut = -1.f;
}

float DigitalDestruction::quantise(float x, float bits, float muCurve) noexcept
{
    // mu-law companding before uniform quantisation = non-uniform (curved) steps
    const float mu = 1.f + muCurve * 254.f;
    const float ax = std::min(std::fabs(x), 1.f);
    const float comp = muCurve > 0.f ? std::log1p(mu * ax) / std::log1p(mu) : ax;
    const float levels = std::pow(2.f, bits - 1.f);
    const float q = std::round(comp * levels) / levels;
    const float expd = muCurve > 0.f ? (std::pow(1.f + mu, q) - 1.f) / mu : q;
    return x < 0.f ? -expd : expd;
}

void DigitalDestruction::process(StereoView io, const ParamSnapshot& p, const ProcessContext&, const ModuleIO&) noexcept
{
    const float bits = p[PID::DigiBits];
    const float targetRate = std::min(p[PID::DigiRate], static_cast<float>(sr));
    const float quant = p.pct(PID::DigiQuant);
    const float jitter = p.pct(PID::DigiJitter);
    const float noise = p.pct(PID::DigiNoise);
    const float alias = p.pct(PID::DigiAlias);
    const float clip = p.pct(PID::DigiClip);
    const float hold = p.pct(PID::DigiHold);
    const float failure = p.pct(PID::DigiFailure);

    const float aaCut = targetRate * 0.45f;
    if (std::fabs(aaCut - lastAaCut) > 1.f)
    {
        for (auto& f : aaFilter) f.set(aaCut, 0.707f, sr);
        lastAaCut = aaCut;
    }
    const double baseInc = targetRate / sr;
    const float clipGain = 1.f + clip * 15.f;
    const float noiseAmp = noise * noise * 0.25f;
    const int loopCap = static_cast<int>(loopBuf[0].size());

    float* chans[2] = { io.l, io.r };
    for (int i = 0; i < io.n; ++i)
    {
        // 1) aliasing control + sample-rate reduction with jitter
        float x[2];
        for (int c = 0; c < 2; ++c)
        {
            const float filtered = aaFilter[c].process(chans[c][i]).lp;
            x[c] = lerp(filtered, chans[c][i], alias);
        }
        holdPhase += holdInc;
        if (holdPhase >= 1.0)
        {
            holdPhase -= std::floor(holdPhase);
            holdInc = baseInc * (1.0 + jitter * 0.9 * rng.nextBipolar());
            holdInc = std::max(holdInc, 1.0e-4);
            held[0] = x[0]; held[1] = x[1];
        }

        for (int c = 0; c < 2; ++c)
        {
            float y = held[c];
            // 2) noise injection (TPDF) before quantisation
            if (noiseAmp > 0.f) y += noiseAmp * (rng.nextFloat() - rng.nextFloat());
            // 3) quantisation / bit reduction
            if (bits < 23.5f || quant > 0.f) y = quantise(y, bits, quant);
            // 4) digital clipping (hard, no anti-aliasing on purpose)
            if (clip > 0.f) y = clampv(y * clipGain, -1.f, 1.f) / std::sqrt(clipGain);
            x[c] = y;
        }

        // 5) sample-hold glitch: occasionally loop a short stuck fragment
        for (int c = 0; c < 2; ++c) loopBuf[c][static_cast<size_t>(loopWrite)] = x[c];
        if (loopRemaining <= 0 && hold > 0.f && rng.nextFloat() < hold * hold * 4.f / static_cast<float>(sr))
        {
            loopLen = std::max(32, static_cast<int>(sr * (0.005 + 0.04 * rng.nextFloat())));
            loopLen = std::min(loopLen, loopCap - 1);
            loopStart = (loopWrite - loopLen + loopCap) % loopCap;
            loopPos = 0;
            loopRemaining = static_cast<int>(sr * (0.05 + 0.4 * hold * rng.nextFloat()));
        }
        if (loopRemaining > 0)
        {
            const int idxL = (loopStart + loopPos) % loopCap;
            const float edge = std::min(1.f, std::min(loopPos, loopLen - loopPos) / 16.f);
            for (int c = 0; c < 2; ++c) x[c] = loopBuf[c][static_cast<size_t>(idxL)] * (0.3f + 0.7f * edge);
            if (++loopPos >= loopLen) loopPos = 0;
            --loopRemaining;
        }
        loopWrite = (loopWrite + 1) % loopCap;

        // 6) digital failure: dropouts and bit flips
        if (failure > 0.f)
        {
            if (dropRemaining <= 0 && rng.nextFloat() < failure * failure * 8.f / static_cast<float>(sr))
                dropRemaining = static_cast<int>(sr * (0.002 + 0.06 * rng.nextFloat()));
            if (dropRemaining > 0) { x[0] = x[1] = 0.f; --dropRemaining; }
            else if (rng.nextFloat() < failure * 0.002f)
            {
                const int bit = 1 + rng.nextInt(std::max(1, static_cast<int>(bits) - 1));
                const float step = std::pow(2.f, -static_cast<float>(bit));
                for (auto& v : x) v = clampv(v + (v >= 0.f ? -step : step) * 2.f, -1.f, 1.f);
            }
        }
        chans[0][i] = x[0];
        chans[1][i] = x[1];
    }
}

} // namespace fraktor
