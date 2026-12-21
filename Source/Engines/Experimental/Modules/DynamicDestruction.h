// FRAKTOR — (c) fiftONE3 — DynamicDestruction.h
// MODULE 6 — DYNAMIC DESTRUCTION
// Envelope follower + transient detector (fast - slow envelope) drive one of
// four signal-dependent processors: Dynamic Drive, Dynamic Bias, Dynamic
// Fold, Dynamic Bit Reduction.
#pragma once

#include "../ExperimentalModule.h"
#include "../../../Core/Envelope.h"
#include "../../../Core/Filters.h"

#include <atomic>

namespace fraktor
{

class DynamicDestruction final : public ExperimentalModule
{
public:
    enum class Mode { Drive = 0, Bias, Fold, Bits, Count };

    void prepare(double sampleRate, int maxBlock) override;
    void reset() noexcept override;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept override;

    float getModulation() const noexcept { return lastMod.load(std::memory_order_relaxed); }

private:
    double sr = 48000.0;
    EnvelopeFollower env, fastEnv, slowEnv;
    DCBlocker dc[2];
    float lastA = -1.f, lastR = -1.f;
    std::atomic<float> lastMod { 0.f };
};

} // namespace fraktor
