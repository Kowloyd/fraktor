// FRAKTOR — (c) fiftONE3 — MotionChannel.cpp
#include "MotionChannel.h"

namespace fraktor
{

namespace
{
    // per-channel parameter helper
    struct CP
    {
        const ParamSnapshot& p; int ch;
        float operator()(PID a) const noexcept { return p[motionParam(ch, a)]; }
        bool  b(PID a) const noexcept { return p.b(motionParam(ch, a)); }
        int   i(PID a) const noexcept { return p.i(motionParam(ch, a)); }
        float pct(PID a) const noexcept { return p.pct(motionParam(ch, a)); }
    };

    inline float warp(float u, float curve) noexcept       // curve -1..1
    {
        u = clampv(u, 0.f, 1.f);
        return std::pow(u, std::pow(2.f, -2.f * curve));
    }
}

void MotionChannel::reset() noexcept
{
    freePos = 0.0; freeBars = 0.0;
    lastAbsStep = std::numeric_limits<int64_t>::min();
    lastCycle = std::numeric_limits<int64_t>::min();
    for (auto& e : evolved) e = 0.f;
    for (auto& v : variation) v = 0.f;
    smoothed = 0.f;
}

double MotionChannel::beatsPerStep(int d) noexcept
{
    static constexpr double table[15] = {
        4.0, 2.0, 3.0, 4.0 / 3.0,            // 1/1 1/2 1/2D 1/2T
        1.0, 1.5, 2.0 / 3.0,                 // 1/4 1/4D 1/4T
        0.5, 0.75, 1.0 / 3.0,                // 1/8 1/8D 1/8T
        0.25, 0.375, 1.0 / 6.0,              // 1/16 1/16D 1/16T
        0.125, 1.0 / 12.0                    // 1/32 1/32T
    };
    return table[clampv(d, 0, 14)];
}

float MotionChannel::shapeValue(Shape s, float ph) noexcept
{
    ph = clampv(ph, 0.f, 1.f);
    switch (s)
    {
        case Shape::Sine:         return 0.5f - 0.5f * std::cos(kTwoPiF * ph);
        case Shape::Triangle:     return 1.f - std::fabs(2.f * ph - 1.f);
        case Shape::Square:       return ph < 0.5f ? 1.f : 0.f;
        case Shape::Saw:          return 1.f - ph;
        case Shape::Exponential:  return (std::exp(4.f * ph) - 1.f) / (std::exp(4.f) - 1.f);
        case Shape::Logarithmic:  return std::log1p((std::exp(4.f) - 1.f) * ph) / 4.f;
        case Shape::Pulse:        return ph < 0.15f ? 1.f : 0.f;
        case Shape::StepEnvelope: return ph < 0.05f ? ph / 0.05f : std::exp(-(ph - 0.05f) * 5.f);
        default:                  return 1.f;
    }
}

float MotionChannel::envelopeValue(EnvMode m, double t, double R, double H, double F, float curve,
                                   bool loop, float a, float b, const MotionPattern* pat) noexcept
{
    R = std::max(R, 1.0e-3); F = std::max(F, 1.0e-3); H = std::max(H, 0.0);
    auto shaped = [&](float u) noexcept
    {
        u = warp(u, curve);
        switch (m)
        {
            case EnvMode::ExpRise:    return (std::exp(3.f * u) - 1.f) / (std::exp(3.f) - 1.f);
            case EnvMode::SmoothRise: return smoothstep(u);
            default:                  return u;
        }
    };
    switch (m)
    {
        case EnvMode::Off: return 1.f;
        case EnvMode::LinearRise:
        case EnvMode::ExpRise:
        case EnvMode::SmoothRise:
        {
            const double total = R + H;
            const double tt = loop ? std::fmod(t, total) : std::min(t, total);
            return lerp(a, b, shaped(static_cast<float>(std::min(1.0, tt / R))));
        }
        case EnvMode::RiseHoldFall:
        {
            const double total = R + H + F;
            const double tt = loop ? std::fmod(t, total) : std::min(t, total);
            if (tt < R) return lerp(a, b, shaped(static_cast<float>(tt / R)));
            if (tt < R + H) return b;
            return lerp(a, b, shaped(static_cast<float>(1.0 - std::min(1.0, (tt - R - H) / F))));
        }
        case EnvMode::FallHoldRise:
        {
            const double total = F + H + R;
            const double tt = loop ? std::fmod(t, total) : std::min(t, total);
            if (tt < F) return lerp(a, b, shaped(static_cast<float>(1.0 - tt / F)));
            if (tt < F + H) return a;
            return lerp(a, b, shaped(static_cast<float>(std::min(1.0, (tt - F - H) / R))));
        }
        case EnvMode::Custom:
        {
            const double total = R + H;
            const double tt = loop ? std::fmod(t, total) : std::min(t, total);
            const float u = static_cast<float>(std::min(1.0, tt / R)) * (kCurvePoints - 1);
            const int i0 = static_cast<int>(u);
            const int i1 = std::min(i0 + 1, kCurvePoints - 1);
            const float c = pat ? lerp(pat->envCurve[static_cast<size_t>(i0)].load(std::memory_order_relaxed),
                                        pat->envCurve[static_cast<size_t>(i1)].load(std::memory_order_relaxed), u - static_cast<float>(i0))
                                : u / (kCurvePoints - 1);
            return lerp(a, b, c);
        }
        default: return 1.f;
    }
}

float MotionChannel::process(int n, const ProcessContext& ctx, const ParamSnapshot& p, MotionPattern& pat, int ch) noexcept
{
    const CP c { p, ch };
    if (pat.resetRequest.exchange(false)) reset();

    const int steps = clampv(c.i(PID::MotionASteps), 1, kMotionSteps);
    const double bps = beatsPerStep(c.i(PID::MotionARate));
    const bool hostSync = c.b(PID::MotionASync);
    const bool locked = hostSync && ctx.hasTempo && ctx.isPlaying;
    const double bpm = ctx.hasTempo ? std::max(20.0, ctx.bpm) : 120.0;
    const double beatsPerBar = ctx.timeSigNum * 4.0 / std::max(1, ctx.timeSigDen);
    const double secs = n / sr;

    // ---------------------------------------------------------- position
    double stepPos, bars;
    if (locked)
    {
        stepPos = ctx.ppq / bps;
        bars = ctx.ppq / beatsPerBar;
    }
    else
    {
        const double stepsPerSec = hostSync ? (bpm / 60.0) / bps : static_cast<double>(c(PID::MotionAHz));
        stepPos = freePos;
        freePos += secs * stepsPerSec;
        bars = freeBars;
        freeBars += secs * (bpm / 60.0) / beatsPerBar;
    }
    stepPos += c.pct(PID::MotionAPhase) * steps;

    // active (non-skipped) steps
    int active[kMotionSteps]; int L = 0;
    for (int k = 0; k < steps; ++k)
        if (! pat.skip[static_cast<size_t>(k)].load(std::memory_order_relaxed)) active[L++] = k;
    if (L == 0) { publishedValue.store(0.f); return 0.f; }

    // swing: the second step of each pair starts late
    const double sw = c.pct(PID::MotionASwing) * 0.375;
    const double pair = std::floor(stepPos / 2.0);
    const double within = stepPos - 2.0 * pair;
    const double bnd = 1.0 + sw;
    int64_t absStep; double phase;
    if (within < bnd) { absStep = static_cast<int64_t>(pair) * 2;     phase = within / bnd; }
    else              { absStep = static_cast<int64_t>(pair) * 2 + 1; phase = (within - bnd) / (2.0 - bnd); }

    int64_t idx64 = absStep % L; if (idx64 < 0) idx64 += L;
    const int idx = static_cast<int>(idx64);
    const int64_t cycle = (absStep - idx64) / L;
    const int step = active[idx];
    const auto sk = static_cast<size_t>(step);

    const bool lockRepeat = c.b(PID::MotionALock);
    const uint64_t seed = static_cast<uint64_t>(c.i(PID::MotionASeed)) * 131u + static_cast<uint64_t>(ch) * 7u + 1u;

    // ---------------------------------------------------------- evolution (per cycle)
    if (cycle != lastCycle)
    {
        lastCycle = cycle;
        const float evolve = c.pct(PID::MotionAEvolve), mutation = c.pct(PID::MotionAMutation);
        const float var = c.pct(PID::MotionAVariation);
        for (int k = 0; k < kMotionSteps; ++k)
        {
            if (! lockRepeat && evolve > 0.f && rng.nextFloat() < evolve)
                evolved[k] += (rng.nextFloat() - 0.5f) * mutation * 0.6f;
            evolved[k] *= 0.97f;                               // pull back -> musical coherence
            const float base = pat.value[static_cast<size_t>(k)].load(std::memory_order_relaxed);
            evolved[k] = clampv(evolved[k], -base, 1.f - base);
            const uint64_t vc = lockRepeat ? 0u : static_cast<uint64_t>(cycle);
            variation[k] = (hash01(seed + vc * 977u, static_cast<uint64_t>(k)) - 0.5f) * var * 0.5f;
        }
    }

    // ---------------------------------------------------------- per-step decisions
    if (absStep != lastAbsStep)
    {
        lastAbsStep = absStep;
        const uint64_t key = lockRepeat ? static_cast<uint64_t>(idx) : static_cast<uint64_t>(absStep);
        const float prob = pat.prob[sk].load(std::memory_order_relaxed) * c.pct(PID::MotionAProb);
        stepPass = hash01(seed, key * 3u) < prob;
        const float hum = c.pct(PID::MotionAHumanize);
        stepDelay = hash01(seed, key * 3u + 1u) * hum * 0.15f;
        stepJitter = (hash01(seed, key * 3u + 2u) - 0.5f) * hum * 0.3f;
    }

    // ---------------------------------------------------------- shape
    const auto shape = static_cast<Shape>(clampv(c.i(PID::MotionAShape), 0, static_cast<int>(Shape::Count) - 1));
    const float base = pat.value[sk].load(std::memory_order_relaxed);
    float v = clampv(base + evolved[step] + variation[step] + stepJitter, 0.f, 1.f);
    v *= pat.velocity[sk].load(std::memory_order_relaxed);
    if (pat.accent[sk].load(std::memory_order_relaxed)) v = std::min(1.f, v + 0.25f);

    const float len = std::max(0.05f, pat.length[sk].load(std::memory_order_relaxed));
    const int rep = clampv(pat.repeat[sk].load(std::memory_order_relaxed), 1, 4);
    const float ph = static_cast<float>(phase);
    const bool gate = stepPass && ph >= stepDelay && ph < len;
    const float sub = ph * rep - std::floor(ph * rep);
    const int subIdx = static_cast<int>(ph * rep);
    const float randDepth = c.pct(PID::MotionARandDepth);

    float out = 0.f;
    switch (shape)
    {
        case Shape::Step: out = gate ? v : 0.f; break;
        case Shape::Random:
        {
            const float r = hash01(seed ^ 0xABCDu, static_cast<uint64_t>(absStep));
            out = gate ? v * lerp(1.f, r, randDepth) : 0.f; break;
        }
        case Shape::SampleHold:
        {
            const float r = hash01(seed ^ 0x5151u, static_cast<uint64_t>(absStep) * 4u + static_cast<uint64_t>(subIdx));
            out = gate ? v * lerp(1.f, r, randDepth) : 0.f; break;
        }
        case Shape::SmoothRandom:
        {
            const float r0 = hash01(seed ^ 0x7777u, static_cast<uint64_t>(absStep));
            const float r1 = hash01(seed ^ 0x7777u, static_cast<uint64_t>(absStep + 1));
            const float r = lerp(r0, r1, 0.5f - 0.5f * std::cos(kPiF * ph));
            out = stepPass ? v * lerp(1.f, r, randDepth) : 0.f; break;
        }
        case Shape::CustomCurve:
        {
            const float u = (static_cast<float>(idx) + ph) / static_cast<float>(L) * (kCurvePoints - 1);
            const int i0 = clampv(static_cast<int>(u), 0, kCurvePoints - 1);
            const int i1 = std::min(i0 + 1, kCurvePoints - 1);
            const float cv = lerp(pat.curve[static_cast<size_t>(i0)].load(std::memory_order_relaxed),
                                  pat.curve[static_cast<size_t>(i1)].load(std::memory_order_relaxed), u - static_cast<float>(i0));
            out = stepPass ? cv * pat.velocity[sk].load(std::memory_order_relaxed) : 0.f; break;
        }
        default: out = gate ? v * shapeValue(shape, sub) : 0.f; break;
    }

    // ---------------------------------------------------------- acceleration / deceleration
    const auto env = static_cast<EnvMode>(clampv(c.i(PID::MotionAEnv), 0, static_cast<int>(EnvMode::Count) - 1));
    if (env != EnvMode::Off)
        out *= envelopeValue(env, bars, c(PID::MotionARise), c(PID::MotionAHold), c(PID::MotionAFall),
                             c.pct(PID::MotionACurve), c.b(PID::MotionALoop),
                             c.pct(PID::MotionAEnvStart), c.pct(PID::MotionAEnvEnd), &pat);

    // ---------------------------------------------------------- smoothing (glide)
    const double stepSec = locked || hostSync ? bps * 60.0 / bpm : 1.0 / std::max(0.05, static_cast<double>(c(PID::MotionAHz)));
    const double tau = c.pct(PID::MotionASmooth) * stepSec * 0.5;
    const float coeff = tau > 1.0e-5 ? static_cast<float>(std::exp(-secs / tau)) : 0.f;
    smoothed = out + coeff * (smoothed - out);
    smoothed = flushDenormal(smoothed);

    publishedStep.store(step, std::memory_order_relaxed);
    publishedValue.store(smoothed, std::memory_order_relaxed);
    return smoothed;
}

} // namespace fraktor
