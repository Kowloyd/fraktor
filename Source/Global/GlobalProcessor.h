// FRAKTOR — (c) fiftONE3 — GlobalProcessor.h
// GLOBAL SECTION (base sample rate):
//   pre : Input Gain
//   post: Global Tone (tilt) -> Low Cut -> High Cut -> Stereo Width ->
//         Output Gain -> Auto Gain -> Dry/Wet (latency-aligned dry) or Delta
//         -> Output Limiter -> Output Ceiling -> Global Bypass crossfade
#pragma once

#include "../Core/AudioTypes.h"
#include "../Core/DelayLine.h"
#include "../Core/Envelope.h"
#include "../Core/Filters.h"
#include "../Core/Smoothing.h"
#include "../Parameters/ParamSnapshot.h"

#include <atomic>

namespace fraktor
{

class GlobalProcessor
{
public:
    void prepare(double sampleRate, int maxBlock);
    void reset() noexcept;

    /** Stores the dry input and applies the input gain in place. */
    void processInput(StereoView io, const ParamSnapshot& p) noexcept;
    /** Finishes the wet signal and mixes it with the dry input delayed by `latency`. */
    void processOutput(StereoView io, const ParamSnapshot& p, int latency) noexcept;

    float inputPeak() const noexcept  { return inPeak.load(std::memory_order_relaxed); }
    float outputPeak() const noexcept { return outPeak.load(std::memory_order_relaxed); }
    float limiterGainReductionDb() const noexcept { return limGr.load(std::memory_order_relaxed); }
    float autoGainDb() const noexcept { return agDb.load(std::memory_order_relaxed); }

private:
    void updateFilters(const ParamSnapshot& p) noexcept;

    double sr = 48000.0;
    DelayLine dryDelay[2];
    StereoBuffer dryNow;
    Biquad toneLow[2], toneHigh[2], lowCut[2][2], highCut[2][2];
    float lastTone = -999.f, lastLow = -1.f, lastHigh = -1.f;
    LinearSmoother inS, outS, mixS, widthS, bypassS, agS;
    RmsFollower dryRms, wetRms;
    float limEnv = 0.f, limAtt = 0.f, limRel = 0.f;
    std::atomic<float> inPeak { 0.f }, outPeak { 0.f }, limGr { 0.f }, agDb { 0.f };
};

} // namespace fraktor
