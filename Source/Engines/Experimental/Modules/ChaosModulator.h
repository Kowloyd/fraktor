// FRAKTOR — (c) fiftONE3 — ChaosModulator.h
// MODULE 10 — CHAOS MODULATOR
// Generators: Random (glide), Sample & Hold, Chaotic (Roessler attractor),
// Lorenz attractor, Logistic map. The generator modulates the audio through
// the selected target: resonant filter cutoff, amplitude, pan or drive.
// Seed + Chaos Lock = deterministic: with Lock on the generator is re-seeded
// on every transport start, so the same song position yields the same motion.
#pragma once

#include "../ExperimentalModule.h"
#include "../../../Core/Filters.h"
#include "../../../Core/DspMath.h"

#include <atomic>

namespace fraktor
{

class ChaosModulator final : public ExperimentalModule
{
public:
    enum class Type { Random = 0, SampleHold, Chaotic, Lorenz, Logistic, Count };
    enum class Target { Filter = 0, Amplitude, Pan, Drive, Count };

    void prepare(double sampleRate, int maxBlock) override;
    void reset() noexcept override;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept override;

    float getValue() const noexcept { return published.load(std::memory_order_relaxed); }

    /** Advance the generator by one control step. Exposed for determinism tests. */
    float step(Type t, float speedHz, float complexity, float prob, float smooth, double controlRate) noexcept;
    void  reseed(uint64_t seed) noexcept;

private:
    double sr = 48000.0;
    Random rng;
    float value = 0.f, target = 0.f, start = 0.f, smoothOut = 0.f;
    double phase = 0.0;
    double lx = 0.1, ly = 0.0, lz = 0.0;          // attractor state
    double logX = 0.5;
    uint64_t lastSeed = ~0ull;
    SVF filter[2];
    int counter = 0;
    std::atomic<float> published { 0.f };
};

} // namespace fraktor
