// FRAKTOR — (c) fiftONE3 — GranularDestruction.cpp
#include "GranularDestruction.h"

namespace fraktor
{

void GranularDestruction::prepare(double sampleRate, int)
{
    sr = sampleRate;
    int cap = 1;
    while (cap < static_cast<int>(sr * 4.0)) cap <<= 1;
    size = cap; mask = cap - 1;
    bufL.assign(static_cast<size_t>(size), 0.f);
    bufR.assign(static_cast<size_t>(size), 0.f);
    window.resize(1025);
    for (int i = 0; i <= 1024; ++i)
        window[static_cast<size_t>(i)] = 0.5f - 0.5f * static_cast<float>(std::cos(kTwoPi * i / 1024.0));
    for (auto& d : dc) d.prepare(sr, 8.f);
    reset();
}

void GranularDestruction::reset() noexcept
{
    std::fill(bufL.begin(), bufL.end(), 0.f);
    std::fill(bufR.begin(), bufR.end(), 0.f);
    for (auto& g : grains) g.active = false;
    writePos = 0; spawnAccumulator = 0.0; lastStart = 0.0; textureDrift = 0.0; fbL = fbR = 0.f;
    for (auto& d : dc) d.reset();
}

int GranularDestruction::activeGrainCount() const noexcept
{
    int n = 0;
    for (const auto& g : grains) n += g.active ? 1 : 0;
    return n;
}

float GranularDestruction::readBuffer(const std::vector<float>& b, double pos) const noexcept
{
    const double fl = std::floor(pos);
    const int i0 = static_cast<int>(static_cast<int64_t>(fl) & mask);
    const int i1 = (i0 + 1) & mask;
    const float f = static_cast<float>(pos - fl);
    return b[static_cast<size_t>(i0)] + (b[static_cast<size_t>(i1)] - b[static_cast<size_t>(i0)]) * f;
}

void GranularDestruction::spawnGrain(const ParamSnapshot& p, bool eco) noexcept
{
    const int limit = eco ? kEcoGrains : kMaxGrains;
    int active = 0, freeIdx = -1;
    for (int k = 0; k < kMaxGrains; ++k)
    {
        if (grains[k].active) ++active;
        else if (freeIdx < 0) freeIdx = k;
    }
    if (freeIdx < 0 || active >= limit) return;

    Grain& g = grains[freeIdx];
    const int length = std::max(16, static_cast<int>(p[PID::GranSize] * 0.001 * sr));

    // pitch: continuous randomisation + musical scatter jumps
    float semis = p.pct(PID::GranPitchRand) * 12.f * rng.nextBipolar();
    if (rng.nextFloat() < p.pct(PID::GranScatter))
    {
        static constexpr float jumps[4] = { -12.f, 12.f, 7.f, -5.f };
        semis += jumps[rng.nextInt(4)];
    }
    const double ratio = std::pow(2.0, semis / 12.0);
    const bool reverse = rng.nextFloat() < p.pct(PID::GranReverse);

    const bool texture = p.b(PID::GranTexture);
    double delay = (p.pct(PID::GranPosition) * 2.0 + (texture ? textureDrift : 0.0)) * sr
                 + p.pct(PID::GranPosRand) * 2.0 * sr * rng.nextFloat();

    double start = static_cast<double>(writePos) - delay;
    if (rng.nextFloat() < p.pct(PID::GranRepeat))
    {
        double d = static_cast<double>(writePos) - lastStart;
        while (d < 0.0) d += size;
        delay = d; start = lastStart;
    }

    // Buffer safety: a forward grain faster than 1x must not overtake the
    // write head, a reverse grain must not run into overwritten material.
    const double margin = 64.0;
    // When frozen the write head stands still, so a forward grain must end
    // before reaching it (the buffer seam).
    const bool frozen = p.b(PID::GranFreeze) || texture;
    const double minDelay = ((frozen || reverse) ? ratio : std::max(0.0, ratio - 1.0)) * length + margin;
    const double maxDelay = static_cast<double>(size) - (ratio + 1.0) * length - margin;
    if (maxDelay <= minDelay) return;
    delay = clampv(delay, minDelay, maxDelay);
    start = static_cast<double>(writePos) - delay;
    while (start < 0.0) start += size;

    lastStart = start;
    g.active = true;
    g.pos = reverse ? start + ratio * length : start;
    g.inc = reverse ? -ratio : ratio;
    g.length = length;
    g.age = 0;
    const float pan = p.pct(PID::GranSpread) * rng.nextBipolar();
    const float a = (pan + 1.f) * kPiF * 0.25f;
    g.gainL = std::cos(a); g.gainR = std::sin(a);
}

void GranularDestruction::process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO&) noexcept
{
    const bool texture = p.b(PID::GranTexture);
    const bool frozen = p.b(PID::GranFreeze) || texture;
    const float fb = p.pct(PID::GranFeedback) * 0.85f;
    const float density = p.pct(PID::GranDensity);
    const double grainsPerSecond = 1.0 + density * density * 199.0;
    const double sizeSec = p[PID::GranSize] * 0.001;
    const float norm = 1.f / std::sqrt(static_cast<float>(std::max(1.0, grainsPerSecond * sizeSec)));

    for (int i = 0; i < io.n; ++i)
    {
        if (! frozen)
        {
            bufL[static_cast<size_t>(writePos)] = io.l[i] + fb * std::tanh(fbL);
            bufR[static_cast<size_t>(writePos)] = io.r[i] + fb * std::tanh(fbR);
            writePos = (writePos + 1) & mask;
        }
        if (texture)
        {
            textureDrift += 0.05 / sr;                 // slow evolution through the frozen buffer
            if (textureDrift > 1.0) textureDrift -= 1.0;
        }

        spawnAccumulator += grainsPerSecond / sr;
        while (spawnAccumulator >= 1.0) { spawnGrain(p, ctx.ecoMode); spawnAccumulator -= 1.0; }

        float sl = 0.f, sr2 = 0.f;
        for (auto& g : grains)
        {
            if (! g.active) continue;
            const int wi = std::min(1024, static_cast<int>(static_cast<int64_t>(g.age) * 1024 / g.length));
            const float w = window[static_cast<size_t>(wi)];
            sl  += readBuffer(bufL, g.pos) * w * g.gainL;
            sr2 += readBuffer(bufR, g.pos) * w * g.gainR;
            g.pos += g.inc;
            if (g.pos >= size) g.pos -= size;
            if (g.pos < 0.0)   g.pos += size;
            if (++g.age >= g.length) g.active = false;
        }
        fbL = sl * norm; fbR = sr2 * norm;
        io.l[i] = dc[0].process(sanitise(fbL * 1.41f, 4.f));
        io.r[i] = dc[1].process(sanitise(fbR * 1.41f, 4.f));
    }
}

} // namespace fraktor
