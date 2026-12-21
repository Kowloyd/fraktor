// FRAKTOR — (c) fiftONE3 — ChaosModulator.cpp
#include "ChaosModulator.h"

namespace fraktor
{

static constexpr int kControlInterval = 32;

void ChaosModulator::prepare(double sampleRate, int)
{
    sr = sampleRate;
    reset();
}

void ChaosModulator::reset() noexcept
{
    for (auto& f : filter) f.reset();
    lastSeed = ~0ull;
    counter = 0;
    reseed(1);
}

void ChaosModulator::reseed(uint64_t seed) noexcept
{
    rng.setSeed(seed + 1);
    value = target = start = smoothOut = 0.f;
    phase = 0.0;
    lx = 0.1 + 0.01 * static_cast<double>(seed % 97); ly = 0.0; lz = 0.0;
    logX = 0.2 + 0.6 * hash01(seed, 3);
}

float ChaosModulator::step(Type t, float speedHz, float complexity, float prob, float smooth, double controlRate) noexcept
{
    const double dPhase = speedHz / controlRate;
    switch (t)
    {
        case Type::Random:
        {
            phase += dPhase;
            if (phase >= 1.0)
            {
                phase -= std::floor(phase);
                start = value;
                if (rng.nextFloat() < prob)
                    target = lerp(target, rng.nextBipolar(), 0.3f + 0.7f * complexity);
            }
            const float g = smooth > 0.001f ? smoothstep(static_cast<float>(phase) / std::max(0.01f, smooth)) : 1.f;
            value = lerp(start, target, g);
            break;
        }
        case Type::SampleHold:
        {
            phase += dPhase;
            if (phase >= 1.0)
            {
                phase -= std::floor(phase);
                if (rng.nextFloat() < prob)
                {
                    const float steps = 2.f + complexity * 30.f;           // quantised levels
                    value = std::round(rng.nextBipolar() * steps) / steps;
                }
            }
            break;
        }
        case Type::Chaotic:   // Roessler attractor
        {
            const double a = 0.2, b = 0.2, c = 5.7 * (0.5 + complexity);
            const double dt = dPhase * 6.0 / 4.0;
            for (int k = 0; k < 4; ++k)
            {
                const double dx = -ly - lz, dy = lx + a * ly, dz = b + lz * (lx - c);
                lx += dx * dt; ly += dy * dt; lz += dz * dt;
            }
            if (! std::isfinite(lx) || std::fabs(lx) > 1.0e3) { lx = 0.1; ly = lz = 0.0; }
            value = clampv(static_cast<float>(lx / 12.0), -1.f, 1.f);
            break;
        }
        case Type::Lorenz:
        {
            const double sigma = 10.0, rho = 28.0 * (0.6 + 0.8 * complexity), beta = 8.0 / 3.0;
            const double dt = dPhase * 1.4 / 4.0;
            for (int k = 0; k < 4; ++k)
            {
                const double dx = sigma * (ly - lx), dy = lx * (rho - lz) - ly, dz = lx * ly - beta * lz;
                lx += dx * dt; ly += dy * dt; lz += dz * dt;
            }
            if (! std::isfinite(lx) || std::fabs(lx) > 1.0e3) { lx = 0.1; ly = lz = 0.0; }
            value = clampv(static_cast<float>(lx / 20.0), -1.f, 1.f);
            break;
        }
        case Type::Logistic:
        {
            phase += dPhase;
            if (phase >= 1.0)
            {
                phase -= std::floor(phase);
                start = value;
                if (rng.nextFloat() < prob)
                {
                    const double r = 3.4 + 0.6 * complexity;
                    logX = r * logX * (1.0 - logX);
                    if (logX <= 0.0 || logX >= 1.0 || ! std::isfinite(logX)) logX = 0.5;
                    target = static_cast<float>(logX * 2.0 - 1.0);
                }
            }
            const float g = smooth > 0.001f ? smoothstep(static_cast<float>(phase) / std::max(0.01f, smooth)) : 1.f;
            value = lerp(start, target, g);
            break;
        }
        default: break;
    }
    // output smoothing (Smoothness)
    const float coeff = std::exp(-1.f / static_cast<float>(controlRate * (0.001 + smooth * 0.15)));
    smoothOut = value + coeff * (smoothOut - value);
    return smoothOut;
}

void ChaosModulator::process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO&) noexcept
{
    const auto type = static_cast<Type>(clampv(p.i(PID::ChaosType), 0, static_cast<int>(Type::Count) - 1));
    const auto tgt = static_cast<Target>(clampv(p.i(PID::ChaosTarget), 0, static_cast<int>(Target::Count) - 1));
    const uint64_t seed = static_cast<uint64_t>(p.i(PID::ChaosSeed));
    if (seed != lastSeed || (p.b(PID::ChaosLock) && ctx.transportJustStarted))
    {
        reseed(seed);
        lastSeed = seed;
    }
    const float amount = p.pct(PID::ChaosAmount);
    const float depth = p.pct(PID::ChaosDepth);
    const float speed = p[PID::ChaosSpeed];
    const float complexity = p.pct(PID::ChaosComplexity);
    const float prob = p.pct(PID::ChaosProb);
    const float smooth = p.pct(PID::ChaosSmooth);
    const double controlRate = sr / kControlInterval;

    float mod = smoothOut;
    for (int i = 0; i < io.n; ++i)
    {
        if (counter-- <= 0)
        {
            counter = kControlInterval - 1;
            mod = step(type, speed, complexity, prob, smooth, controlRate);
            if (tgt == Target::Filter)
            {
                const float cutoff = 1000.f * std::pow(2.f, mod * amount * 4.f);
                for (auto& f : filter) f.set(cutoff, 0.7f + depth * 8.f, sr);
            }
        }
        float& l = io.l[i];
        float& r = io.r[i];
        switch (tgt)
        {
            case Target::Filter:
                l = filter[0].process(l).lp; r = filter[1].process(r).lp; break;
            case Target::Amplitude:
            {
                const float g = std::pow(clampv(1.f - amount * (0.5f + 0.5f * mod), 0.f, 1.f), 1.f + depth * 3.f);
                l *= g; r *= g; break;
            }
            case Target::Pan:
            {
                const float a = (clampv(mod * amount, -1.f, 1.f) + 1.f) * kPiF * 0.25f;
                const float gl = std::cos(a) * 1.41421356f, gr = std::sin(a) * 1.41421356f;
                l *= gl; r *= gr; break;
            }
            case Target::Drive:
            {
                const float g = dbToGain(depth * 24.f * clampv(0.5f + 0.5f * mod * amount, 0.f, 1.f));
                l = std::tanh(l * g) / std::sqrt(g); r = std::tanh(r * g) / std::sqrt(g); break;
            }
            default: break;
        }
    }
    published.store(mod, std::memory_order_relaxed);
}

} // namespace fraktor
