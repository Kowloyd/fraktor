// FRAKTOR — (c) fiftONE3 — FrequencyDestruction.h
// MODULE 2 — FREQUENCY DESTRUCTION
//   Frequency Shift     - SSB shifter (Hilbert) with barber-pole feedback
//   Ring Mod            - multiplication with a sine carrier
//   Amplitude Mod       - unipolar carrier, depth-controlled
//   Audio-Rate FM       - carrier-modulated delay line (phase modulation)
//   Harmonic Stretch    - 24-stage dispersive allpass chain (inharmonic stretch)
//   Spectral Distortion - analytic signal: magnitude compression + phase multiply
// Rate = slow LFO on the carrier / shift, Resonance = band-pass in the loop.
#pragma once

#include "../ExperimentalModule.h"
#include "../../../Core/Hilbert.h"
#include "../../../Core/DelayLine.h"
#include "../../../Core/Filters.h"
#include "../../../Core/Smoothing.h"

namespace fraktor
{

class FrequencyDestruction final : public ExperimentalModule
{
public:
    enum class Algo { Shift = 0, Ring, AM, FM, Stretch, SpectralDist, Count };

    void prepare(double sampleRate, int maxBlock) override;
    void reset() noexcept override;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept override;

private:
    static constexpr int kStretchStages = 24;
    struct Channel
    {
        FrequencyShifter shifter;
        Hilbert analytic;
        DelayLine fmDelay;
        Allpass1 stretch[kStretchStages];
        SVF resonator;
        DCBlocker dc;
        float fb = 0.f;
    };
    double sr = 48000.0;
    Channel ch[2];
    double carrierPhase = 0.0, lfoPhase = 0.0;
    LinearSmoother freqS, shiftS;
    float lastResFreq = -1.f, lastResQ = -1.f;
};

} // namespace fraktor
