// FRAKTOR — (c) fiftONE3 — GranularDestruction.h
// MODULE 3 — GRANULAR DESTRUCTION
// 4 s circular capture buffer, fixed pool of 64 grains (no allocation while
// playing), Hann-windowed grains with random position, pitch, pitch scatter
// (octave / fifth jumps), reverse probability, repetition (re-use of the last
// grain start), stereo spread, feedback into the buffer, Freeze (stop
// writing) and Texture Freeze (freeze + slowly drifting read region).
#pragma once

#include "../ExperimentalModule.h"
#include "../../../Core/DspMath.h"
#include "../../../Core/Filters.h"

#include <vector>

namespace fraktor
{

class GranularDestruction final : public ExperimentalModule
{
public:
    static constexpr int kMaxGrains = 64;
    static constexpr int kEcoGrains = 16;

    void prepare(double sampleRate, int maxBlock) override;
    void reset() noexcept override;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept override;

    int activeGrainCount() const noexcept;
    int bufferSize() const noexcept { return size; }

private:
    struct Grain
    {
        bool   active = false;
        double pos = 0.0;      // read position in buffer (samples, fractional)
        double inc = 1.0;      // read increment (pitch, negative = reverse)
        int    length = 0, age = 0;
        float  gainL = 0.7f, gainR = 0.7f;
    };

    void spawnGrain(const ParamSnapshot& p, bool eco) noexcept;
    float readBuffer(const std::vector<float>& b, double pos) const noexcept;

    double sr = 48000.0;
    std::vector<float> bufL, bufR;
    int size = 0, mask = 0, writePos = 0;
    Grain grains[kMaxGrains];
    std::vector<float> window;           // 1024-point Hann table
    double spawnAccumulator = 0.0;
    double lastStart = 0.0;
    double textureDrift = 0.0;
    float fbL = 0.f, fbR = 0.f;
    Random rng { 0x5EED };
    DCBlocker dc[2];
};

} // namespace fraktor
