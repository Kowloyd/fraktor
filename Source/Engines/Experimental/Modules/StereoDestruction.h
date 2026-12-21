// FRAKTOR — (c) fiftONE3 — StereoDestruction.h
// MODULE 9 — STEREO DESTRUCTION
//   Independent / asymmetric L/R drive (L/R Offset), Mid/Side distortion
//   (M/S drive balance), stereo frequency shift (+f on side via SSB),
//   phase modulation (LFO-swept allpass on the side signal), channel cross
//   feedback (7 ms / 11 ms delays), width.
// Mono compatibility: frequency shift and phase modulation act on the SIDE
// component only, so the mono sum (L+R) is untouched by them; cross feedback
// is energy-limited by tanh.
#pragma once

#include "../ExperimentalModule.h"
#include "../../../Core/Hilbert.h"
#include "../../../Core/DelayLine.h"
#include "../../../Core/Filters.h"

namespace fraktor
{

class StereoDestruction final : public ExperimentalModule
{
public:
    void prepare(double sampleRate, int maxBlock) override;
    void reset() noexcept override;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept override;

private:
    double sr = 48000.0;
    FrequencyShifter sideShift;
    Biquad sidePhase[2];
    DelayLine crossDelay[2];
    DCBlocker dc[2];
    double lfoPhase = 0.0;
    int coeffCounter = 0;
};

} // namespace fraktor
