// FRAKTOR — (c) fiftONE3 — Envelope.h
#pragma once

#include "DspMath.h"

namespace fraktor
{

/** Peak envelope follower with independent attack and release. */
class EnvelopeFollower
{
public:
    void prepare(double sr) noexcept { sampleRate = sr; setTimes(attackMs, releaseMs); }
    void setTimes(float aMs, float rMs) noexcept
    {
        attackMs = aMs; releaseMs = rMs;
        att = static_cast<float>(std::exp(-1.0 / (sampleRate * std::max(0.01f, aMs) * 0.001)));
        rel = static_cast<float>(std::exp(-1.0 / (sampleRate * std::max(0.01f, rMs) * 0.001)));
    }
    float process(float x) noexcept
    {
        const float r = std::fabs(x);
        const float c = r > env ? att : rel;
        env = flushDenormal(r + c * (env - r));
        return env;
    }
    float get() const noexcept { return env; }
    void reset() noexcept { env = 0.f; }
private:
    double sampleRate = 48000.0;
    float attackMs = 5.f, releaseMs = 100.f, att = 0.f, rel = 0.f, env = 0.f;
};

/** Mean-square follower (RMS when square-rooted). */
class RmsFollower
{
public:
    void prepare(double sr, float timeMs) noexcept
    {
        c = static_cast<float>(std::exp(-1.0 / (sr * timeMs * 0.001)));
    }
    float process(float x) noexcept { ms = flushDenormal(x * x + c * (ms - x * x)); return ms; }
    float rms() const noexcept { return std::sqrt(ms); }
    void reset() noexcept { ms = 0.f; }
private:
    float c = 0.999f, ms = 0.f;
};

} // namespace fraktor
