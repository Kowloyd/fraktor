// FRAKTOR — (c) fiftONE3 — Oversampler.h
// Cascaded polyphase half-band FIR oversampler (1x .. 16x), linear phase.
// Pure C++ so that nonlinear stages oversample identically on every platform.
//
//  * prepare() allocates for the maximum factor — switching factor at run
//    time is allocation free (only a reset of the filter histories).
//  * Latency is reported in base-rate samples (may be fractional; the routing
//    code rounds it for alignment, residual error < 0.5 sample).
#pragma once

#include "AudioTypes.h"
#include <vector>

namespace fraktor
{

class HalfbandStage
{
public:
    void design(int numTaps);           // numTaps = 4k+3 (odd centre index)
    void prepare(int maxInputSamples);  // per channel histories / buffers
    void reset() noexcept;

    /** in[n] -> out[2n] (out must hold 2n). */
    void upsample(int ch, const float* in, float* out, int n) noexcept;
    /** in[2n] -> out[n]. */
    void downsample(int ch, const float* in, float* out, int n) noexcept;

    int centre() const noexcept { return c; }

private:
    std::vector<float> coeffs;          // non-zero even-index taps (k even)
    std::vector<int>   offsets;         // their k/2 offsets
    int c = 0, numTaps = 0;
    // up: history of input; down: history of high-rate input
    std::vector<float> upHist[2], downHist[2];
    int upPos[2] {}, downPos[2] {}, upMask = 0, downMask = 0;
};

class Oversampler
{
public:
    static constexpr int kMaxLog2 = 4;

    void prepare(int maxBlockSize);
    void reset() noexcept;
    void setFactorLog2(int log2) noexcept;      // 0..4, resets state if changed
    int  getFactorLog2() const noexcept { return factorLog2; }
    int  getFactor() const noexcept { return 1 << factorLog2; }
    float getLatency() const noexcept;          // base-rate samples
    static float latencyFor(int log2) noexcept;

    /** Upsamples `in` into the internal buffer and returns a view of it. */
    StereoView upsample(const StereoView& in) noexcept;
    /** Downsamples the internal buffer back into `out` (n base samples). */
    void downsample(StereoView& out) noexcept;

private:
    HalfbandStage stages[kMaxLog2];
    std::vector<float> bufA[2], bufB[2];
    int factorLog2 = 0, maxBlock = 0, lastN = 0;
    float* result[2] { nullptr, nullptr };
};

} // namespace fraktor
