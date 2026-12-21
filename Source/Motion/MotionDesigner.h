// FRAKTOR — (c) fiftONE3 — MotionDesigner.h
// MOTION RHYTHMIC DESIGNER — four independent channels (A..D), each with its
// own 32-step pattern, rate (polyrhythmic divisions), phase, swing, shape,
// acceleration/deceleration envelope and evolution.
#pragma once

#include "MotionChannel.h"

namespace fraktor
{

class MotionDesigner
{
public:
    void prepare(double sampleRate) noexcept
    {
        for (auto& c : channels) c.prepare(sampleRate);
    }
    void reset() noexcept { for (auto& c : channels) c.reset(); }

    void process(int n, const ProcessContext& ctx, const ParamSnapshot& p) noexcept
    {
        for (int c = 0; c < kNumMotionChannels; ++c)
        {
            if (ctx.transportJustStarted) channels[c].reset();
            values[c] = p.b(motionParam(c, PID::MotionAOn))
                          ? channels[c].process(n, ctx, p, patterns[c], c) : 0.f;
        }
    }

    float value(int c) const noexcept { return values[c]; }
    const float* valuesPtr() const noexcept { return values; }
    MotionPattern& pattern(int c) noexcept { return patterns[c]; }
    const MotionChannel& channel(int c) const noexcept { return channels[c]; }

private:
    MotionChannel channels[kNumMotionChannels];
    MotionPattern patterns[kNumMotionChannels];
    float values[kNumMotionChannels] {};
};

} // namespace fraktor
