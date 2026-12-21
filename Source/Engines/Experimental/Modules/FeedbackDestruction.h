// FRAKTOR — (c) fiftONE3 — FeedbackDestruction.h
// MODULE 7 — FEEDBACK DESTRUCTION
// Internal, filtered, frequency-dependent, stereo (cross-channel), modulated
// and cross-engine feedback (plugin output of the previous chunk re-injected).
//
// Stability protection (all always active):
//   * soft saturator (tanh) inside the loop        -> bounded loop amplitude
//   * DC blocker inside the loop                    -> no DC accumulation
//   * loop gain capped at 0.98 (amount 100%)        -> no linear runaway
//   * resonance gain normalised by Q
//   * NaN / Inf detection resets the loop state
//   * output hard safety clamp at +-4 (+12 dBFS)
#pragma once

#include "../ExperimentalModule.h"
#include "../../../Core/DelayLine.h"
#include "../../../Core/Filters.h"
#include "../../../Core/Smoothing.h"

namespace fraktor
{

class FeedbackDestruction final : public ExperimentalModule
{
public:
    void prepare(double sampleRate, int maxBlock) override;
    void reset() noexcept override;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept override;

    int resetCount() const noexcept { return safetyResets; }

private:
    struct Channel
    {
        DelayLine delay;
        OnePole lp, hp, damp;
        SVF reson;
        DCBlocker dc;
        float loop = 0.f;
    };
    double sr = 48000.0;
    Channel ch[2];
    LinearSmoother delayS;
    double lfoPhase = 0.0;
    float lastTone = -999.f, lastDamp = -1.f, lastRes = -1.f, lastDelay = -1.f;
    int safetyResets = 0;
};

} // namespace fraktor
