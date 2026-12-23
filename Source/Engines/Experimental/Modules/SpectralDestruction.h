// FRAKTOR — (c) fiftONE3 — SpectralDestruction.h
// MODULE 5 — SPECTRAL DESTRUCTION
// STFT phase vocoder: Hann analysis/synthesis windows, 4x overlap-add,
// FFT 256..4096 (Eco caps at 1024). Latency = FFT size, reported to the host.
// Changing the FFT size while running is click-free: the output fades to
// silence (8 ms), the new size is applied, then it fades back in.
//   Freeze     - captures magnitudes + true bin frequencies, resynthesises
//   Smear      - temporal magnitude smoothing
//   Blur       - magnitude smoothing across frequency
//   Shift      - bin remapping with phase-vocoder frequency scaling
//   Density    - spectral gate (keeps only the strongest bins)
//   Random     - magnitude jitter + phase randomisation
//   Feedback   - previous output spectrum fed back into the next frame
// With all controls neutral the original phases are used, so the module is
// transparent (apart from latency).
#pragma once

#include "../ExperimentalModule.h"
#include "../../../Core/FFT.h"
#include "../../../Core/DspMath.h"

#include <complex>
#include <vector>

namespace fraktor
{

class SpectralDestruction final : public ExperimentalModule
{
public:
    static constexpr int kMinOrder = 8, kMaxOrder = 12;
    static constexpr int kMaxSize = 1 << kMaxOrder;
    static constexpr int kOverlap = 4;

    void prepare(double sampleRate, int maxBlock) override;
    void reset() noexcept override;
    void configure(const ParamSnapshot& p, const ProcessContext& ctx) noexcept override;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept override;
    int  getLatencySamples() const noexcept override { return size; }

private:
    void setOrder(int order) noexcept;
    void processFrame(int ch, const ParamSnapshot& p) noexcept;

    struct Channel
    {
        std::vector<float> inFrame, outAccum;
        std::vector<float> lastPhase, sumPhase, smearMag, frozenMag, frozenBin, fbMag;
        bool frozenValid = false;
    };

    double sr = 48000.0;
    FFT ffts[kMaxOrder - kMinOrder + 1];
    int order = 11, size = 2048, hop = 512, hopPos = 0;
    int wantedOrder = 11;
    bool started = false;               // false until the first processed sample after a reset
    float fadeGain = 1.f, fadeStep = 1.f / 384.f;
    int holdSamples = 0;                // silence kept after a size change until the new latency has passed
    std::vector<float> window;
    std::vector<std::complex<float>> spectrum;
    std::vector<float> mag, bin, outMag, outBin, phaseIn, prefix;
    Channel ch[2];
    Random rng { 0x5BEC };
};

} // namespace fraktor
