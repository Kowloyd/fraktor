// FRAKTOR — (c) fiftONE3 — EngineNode.h
// Wraps CLASSIC or TUBE in its own oversampler with click-free on/off.
// When the engine is off its input still passes through a delay equal to the
// oversampling latency, so the plugin latency does not jump when an engine
// is switched (only when the oversampling factor changes).
#pragma once

#include "../Core/Oversampler.h"
#include "../Core/DelayLine.h"
#include "../Core/Smoothing.h"
#include "../Parameters/ParamSnapshot.h"

#include <vector>

namespace fraktor
{

template <typename EngineType>
class EngineNode
{
public:
    void prepare(double sampleRate, int maxBlock)
    {
        baseRate = sampleRate;
        os.prepare(maxBlock);
        engine.prepare(maxBlock << Oversampler::kMaxLog2);
        for (int c = 0; c < 2; ++c)
        {
            bypassDelay[c].prepare(128);
            dry[c].assign(static_cast<size_t>(maxBlock), 0.f);
        }
        ramp.prepare(sampleRate, 0.02);
        ramp.setImmediate(0.f);
        osLog2 = -1;
        configure(1);
    }
    void reset() noexcept
    {
        os.reset(); engine.reset();
        for (auto& d : bypassDelay) d.reset();
    }
    /** Returns the node latency (base-rate samples). Allocation free. */
    int configure(int oversamplingLog2) noexcept
    {
        if (oversamplingLog2 != osLog2)
        {
            osLog2 = oversamplingLog2;
            os.setFactorLog2(osLog2);
            engine.setSampleRate(baseRate * (1 << osLog2));
            latency = static_cast<int>(std::lround(os.getLatency()));
        }
        return latency;
    }
    int getLatency() const noexcept { return latency; }

    void process(StereoView io, const ParamSnapshot& p, PID onParam) noexcept
    {
        const int n = std::min(io.n, static_cast<int>(dry[0].size()));
        ramp.setTarget(p.b(onParam) ? 1.f : 0.f);
        // delayed dry (= what the node outputs when off)
        for (int i = 0; i < n; ++i)
        {
            bypassDelay[0].push(io.l[i]); bypassDelay[1].push(io.r[i]);
            dry[0][static_cast<size_t>(i)] = bypassDelay[0].readInt(latency);
            dry[1][static_cast<size_t>(i)] = bypassDelay[1].readInt(latency);
        }
        if (! ramp.isSmoothing() && ramp.getCurrent() <= 0.f)
        {
            std::copy(dry[0].begin(), dry[0].begin() + n, io.l);
            std::copy(dry[1].begin(), dry[1].begin() + n, io.r);
            needsReset = true;
            return;
        }
        if (needsReset) { os.reset(); engine.reset(); needsReset = false; }
        StereoView v { io.l, io.r, n };
        StereoView up = os.upsample(v);
        engine.process(up, p);
        os.downsample(v);
        for (int i = 0; i < n; ++i)
        {
            const float r = ramp.next();
            io.l[i] = dry[0][static_cast<size_t>(i)] + (io.l[i] - dry[0][static_cast<size_t>(i)]) * r;
            io.r[i] = dry[1][static_cast<size_t>(i)] + (io.r[i] - dry[1][static_cast<size_t>(i)]) * r;
        }
    }

    EngineType& get() noexcept { return engine; }
    const EngineType& get() const noexcept { return engine; }

private:
    EngineType engine;
    Oversampler os;
    DelayLine bypassDelay[2];
    std::vector<float> dry[2];
    LinearSmoother ramp;
    double baseRate = 48000.0;
    int osLog2 = -1, latency = 0;
    bool needsReset = true;
};

} // namespace fraktor
