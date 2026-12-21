// FRAKTOR — (c) fiftONE3 — MotionChannel.h
// One MOTION channel: 32-step sequencer + shape generator + acceleration /
// deceleration envelope + evolution. Output is unipolar 0..1; destination
// depth (+-100 %) makes it positive or negative modulation.
//
// Timing: host-synced (ppq) while the transport runs, otherwise free-running
// at the host tempo (Sync on) or at the Free Rate in steps/second (Sync off).
// Probability / humanize / random decisions use a hash of (seed, absolute
// step), so a synced pattern is identical on every playback.
#pragma once

#include "MotionPattern.h"
#include "../Core/AudioTypes.h"
#include "../Core/DspMath.h"
#include "../Parameters/ParamSnapshot.h"

#include <atomic>
#include <limits>

namespace fraktor
{

class MotionChannel
{
public:
    enum class Shape { Step = 0, Sine, Triangle, Square, Saw, Exponential, Logarithmic, Pulse,
                       Random, SampleHold, SmoothRandom, CustomCurve, StepEnvelope, Count };
    enum class EnvMode { Off = 0, LinearRise, ExpRise, SmoothRise, RiseHoldFall, FallHoldRise, Custom, Count };

    void prepare(double sampleRate) noexcept { sr = sampleRate; reset(); }
    void reset() noexcept;

    /** Advances by n samples and returns the channel value (0..1). */
    float process(int n, const ProcessContext& ctx, const ParamSnapshot& p, MotionPattern& pat, int channel) noexcept;

    static double beatsPerStep(int division) noexcept;
    static float  shapeValue(Shape s, float phase) noexcept;   // deterministic shapes (tests)
    static float  envelopeValue(EnvMode m, double bars, double rise, double hold, double fall,
                                float curve, bool loop, float startV, float endV,
                                const MotionPattern* pat) noexcept;

    int   currentStep() const noexcept { return publishedStep.load(std::memory_order_relaxed); }
    float currentValue() const noexcept { return publishedValue.load(std::memory_order_relaxed); }

private:
    double sr = 48000.0;
    double freePos = 0.0, freeBars = 0.0;
    int64_t lastAbsStep = std::numeric_limits<int64_t>::min(), lastCycle = std::numeric_limits<int64_t>::min();
    bool  stepPass = true;
    float stepDelay = 0.f, stepJitter = 0.f;
    float evolved[kMotionSteps] {};
    float variation[kMotionSteps] {};
    float smoothed = 0.f;
    Random rng;
    std::atomic<int> publishedStep { 0 };
    std::atomic<float> publishedValue { 0.f };
};

} // namespace fraktor
