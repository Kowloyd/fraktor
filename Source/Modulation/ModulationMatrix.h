// FRAKTOR — (c) fiftONE3 — ModulationMatrix.h
// Sums motion-channel contributions per destination (in normalised parameter
// space, so +-100 % depth always spans the whole range) and writes the
// modulated plain values into the snapshot the DSP uses. New destinations are
// added by marking a parameter modulatable in ParamTable.h — nothing else.
#pragma once

#include "../Parameters/ParamSnapshot.h"

#include <array>
#include <atomic>
#include <vector>

namespace fraktor
{

class ModulationMatrix
{
public:
    ModulationMatrix() : offsets(static_cast<size_t>(numModTargets()), 0.f) {}

    void apply(const ParamSnapshot& base, const float* channelValues, ParamSnapshot& out) noexcept
    {
        out = base;
        std::fill(offsets.begin(), offsets.end(), 0.f);
        const int nt = static_cast<int>(offsets.size());
        for (int c = 0; c < kNumMotionChannels; ++c)
        {
            if (! base.b(motionParam(c, PID::MotionAOn))) continue;
            const float v = channelValues[c];
            for (int s = 0; s < kNumMotionDest; ++s)
            {
                const int t = base.i(motionDestTarget(c, s));
                if (t <= 0 || t >= nt) continue;
                offsets[static_cast<size_t>(t)] += v * base[motionDestDepth(c, s)] * 0.01f;
            }
        }
        const auto& targets = modTargets();
        for (int t = 1; t < nt; ++t)
        {
            const PID pid = targets[static_cast<size_t>(t)];
            const float off = offsets[static_cast<size_t>(t)];
            display[static_cast<size_t>(idx(pid))].store(off, std::memory_order_relaxed);
            if (off == 0.f) continue;
            const ParamSpec& s = spec(pid);
            out.at(pid) = denormalise(s, normalise(s, base[pid]) + off);
        }
    }

    /** Current modulation offset (normalised) of a parameter — for the GUI. */
    float displayOffset(PID p) const noexcept { return display[static_cast<size_t>(idx(p))].load(std::memory_order_relaxed); }

private:
    std::vector<float> offsets;
    std::array<std::atomic<float>, kNumParams> display {};
};

} // namespace fraktor
