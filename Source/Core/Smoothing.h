// FRAKTOR — (c) fiftONE3 — Smoothing.h
// Click-free parameter transitions.
#pragma once

#include "DspMath.h"

namespace fraktor
{

/** Linear ramp to a target over a fixed time. */
class LinearSmoother
{
public:
    void prepare(double sampleRate, double rampSeconds) noexcept
    {
        rampLength = std::max(1, static_cast<int>(sampleRate * rampSeconds));
        countdown = 0; current = target;
    }
    void setImmediate(float v) noexcept { current = target = v; countdown = 0; }
    void setTarget(float v) noexcept
    {
        if (v == target) return;
        target = v;
        countdown = rampLength;
        step = (target - current) / static_cast<float>(rampLength);
    }
    float next() noexcept
    {
        if (countdown <= 0) return target;
        --countdown;
        current = countdown == 0 ? target : current + step;
        return current;
    }
    float getCurrent() const noexcept { return current; }
    float getTarget() const noexcept  { return target; }
    bool  isSmoothing() const noexcept { return countdown > 0; }
private:
    float current = 0.f, target = 0.f, step = 0.f;
    int   rampLength = 1, countdown = 0;
};

/** One-pole exponential smoother (for continuous control signals). */
class OnePoleSmoother
{
public:
    void prepare(double sampleRate, double timeSeconds) noexcept
    {
        coeff = timeSeconds <= 0.0 ? 0.f : static_cast<float>(std::exp(-1.0 / (sampleRate * timeSeconds)));
    }
    void setImmediate(float v) noexcept { y = v; }
    float process(float x) noexcept { y = x + coeff * (y - x); y = flushDenormal(y); return y; }
    float get() const noexcept { return y; }
private:
    float coeff = 0.f, y = 0.f;
};

} // namespace fraktor
