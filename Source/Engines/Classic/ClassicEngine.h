// FRAKTOR — (c) fiftONE3 — ClassicEngine.h
// ENGINE 1 — CLASSIC. Runs inside the oversampled domain set up by the
// routing node; all filters are designed for the actual (oversampled) rate.
#pragma once

#include "ClassicAlgorithms.h"
#include "../../Core/AudioTypes.h"
#include "../../Core/Smoothing.h"
#include "../../Parameters/ParamSnapshot.h"

#include <atomic>
#include <vector>

namespace fraktor
{

class ClassicEngine
{
public:
    void prepare(int maxBlockSamples);            // allocation (dry buffer)
    void setSampleRate(double sr) noexcept;       // no allocation
    void reset() noexcept;
    void process(StereoView io, const ParamSnapshot& p) noexcept;

    float getOutputLevel() const noexcept { return outLevel.load(std::memory_order_relaxed); }

private:
    void updateFilters(const ParamSnapshot& p) noexcept;

    struct Channel
    {
        classic::ChannelState st;
        Biquad pre, post, toneLow, toneHigh, presence;
        DCBlocker dc;
    };

    double sampleRate = 48000.0;
    Channel ch[2];
    classic::WaveShaperTable shaper;
    LinearSmoother inputS, driveS, outputS, mixS;
    std::vector<float> dry[2];
    float lastPre = 99.f, lastPost = 99.f, lastTone = -1.f, lastPresence = -1.f;
    int   lastAlgo = -1;
    std::atomic<float> outLevel { 0.f };
};

} // namespace fraktor
