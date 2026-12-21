// FRAKTOR — (c) fiftONE3 — TubeEngine.h
// ENGINE 2 — TUBE. Signal flow per channel:
//   input -> LF/HF split (pre-emphasis, Low/High Freq Saturation)
//         -> drive * supply-sag headroom -> tube/transformer model
//         -> complementary de-emphasis -> Warmth -> DC block -> output -> mix
#pragma once

#include "TubeModels.h"
#include "../../Core/AudioTypes.h"
#include "../../Core/Smoothing.h"
#include "../../Parameters/ParamSnapshot.h"

#include <atomic>
#include <vector>

namespace fraktor
{

class TubeEngine
{
public:
    void prepare(int maxBlockSamples);
    void setSampleRate(double sr) noexcept;
    void reset() noexcept;
    void process(StereoView io, const ParamSnapshot& p) noexcept;

    float getOutputLevel() const noexcept   { return outLevel.load(std::memory_order_relaxed); }
    float getGainReduction() const noexcept { return grLevel.load(std::memory_order_relaxed); }

private:
    void updateFilters(const ParamSnapshot& p) noexcept;

    struct Channel
    {
        tube::ModelState model;
        OnePole split;
        Biquad deLow, deHigh, warmLow, warmHigh;
        DCBlocker dc;
        float sag = 0.f;
    };

    double sampleRate = 48000.0;
    Channel ch[2];
    LinearSmoother inputS, driveS, outputS, mixS;
    std::vector<float> dry[2];
    float sagAtk = 0.f, sagRel = 0.f;
    float lastLow = -1.f, lastHigh = -1.f, lastWarm = -1.f;
    int lastModel = -1;
    std::atomic<float> outLevel { 0.f }, grLevel { 0.f };
};

} // namespace fraktor
