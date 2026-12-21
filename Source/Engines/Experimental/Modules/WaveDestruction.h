// FRAKTOR — (c) fiftONE3 — WaveDestruction.h
// MODULE 1 — WAVE DESTRUCTION
// Wavefolding, Multi-Fold, Wave Wrap, Asymmetric Folding, Dynamic
// Waveshaping, Polynomial Distortion, Chebyshev Harmonic Generation.
// Folding creates very high harmonics, so this module runs internally
// oversampled (follows the global setting, capped at 4x / 2x in Eco mode).
#pragma once

#include "../ExperimentalModule.h"
#include "../../../Core/Oversampler.h"
#include "../../../Core/Envelope.h"
#include "../../../Core/Filters.h"
#include "../../../Core/Smoothing.h"

namespace fraktor
{

class WaveDestruction final : public ExperimentalModule
{
public:
    enum class Algo { Fold = 0, MultiFold, Wrap, AsymFold, Dynamic, Polynomial, Chebyshev, Count };

    void prepare(double sampleRate, int maxBlock) override;
    void reset() noexcept override;
    void configure(const ParamSnapshot& p, const ProcessContext& ctx) noexcept override;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept override;
    int  getLatencySamples() const noexcept override;

    struct Shape { float fold, sym, shape, density, envelope; };
    static float shapeSample(Algo a, float x, const Shape& s) noexcept;   // exposed for tests

private:
    double baseRate = 48000.0;
    Oversampler os;
    int osLog2 = -1;
    EnvelopeFollower env[2];
    DCBlocker dc[2];
    float fbState[2] {};
    LinearSmoother driveS;
};

} // namespace fraktor
