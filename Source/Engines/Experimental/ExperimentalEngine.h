// FRAKTOR — (c) fiftONE3 — ExperimentalEngine.h
// ENGINE 3 — EXPERIMENTAL: a user-ordered chain of the ten modules.
//   * Up to kMaxActiveModules (6) process simultaneously; further enabled
//     modules are held (flagged to the GUI) until a slot frees up.
//   * Every module fades in/out over 20 ms (click-free activation), inactive
//     modules cost no CPU.
//   * Latent modules (Spectral, internally oversampled Wave) get a delayed dry
//     path inside their slot so their Mix is phase-aligned; the engine reports
//     the summed latency of its active chain.
#pragma once

#include "ExperimentalModule.h"
#include "../../Core/DelayLine.h"
#include "../../Core/Smoothing.h"

#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace fraktor
{

class ExperimentalEngine
{
public:
    ExperimentalEngine();
    ~ExperimentalEngine();

    void prepare(double sampleRate, int maxBlock);
    void reset() noexcept;

    /** Processing order (permutation of module indices). */
    void setOrder(const std::array<int, kNumModules>& order) noexcept;

    /** Applies structural settings and returns the latency the chain will have. */
    int  configure(const ParamSnapshot& p, const ProcessContext& ctx) noexcept;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept;
    int  getLatencySamples() const noexcept { return latency; }

    uint32_t activeMask() const noexcept  { return activeBits.load(std::memory_order_relaxed); }
    uint32_t limitedMask() const noexcept { return limitedBits.load(std::memory_order_relaxed); }
    ExperimentalModule* module(ModuleId id) noexcept { return modules[static_cast<size_t>(id)].get(); }
    float getOutputLevel() const noexcept { return outLevel.load(std::memory_order_relaxed); }

private:
    struct Slot
    {
        LinearSmoother ramp, mix, out;
        DelayLine dryDelay[2];
        std::vector<float> dry[2];
        bool needsReset = true;
        bool allowed = false;
        int  latency = 0;
    };

    std::array<std::unique_ptr<ExperimentalModule>, kNumModules> modules;
    std::array<Slot, kNumModules> slots;
    std::array<int, kNumModules> order {};
    LinearSmoother inS, driveS, outS, mixS;
    DelayLine engineDry[2];
    std::vector<float> engineDryBuf[2];
    int latency = 0;
    double sr = 48000.0;
    std::atomic<uint32_t> activeBits { 0 }, limitedBits { 0 };
    std::atomic<float> outLevel { 0.f };
};

} // namespace fraktor
