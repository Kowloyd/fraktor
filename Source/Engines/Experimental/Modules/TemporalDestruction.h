// FRAKTOR — (c) fiftONE3 — TemporalDestruction.h
// MODULE 8 — TEMPORAL DESTRUCTION
// Slice-based buffer manipulation, host-tempo synced (or free in ms).
// At every slice boundary a decision is taken (Repeat Rate = trigger
// probability) according to the mode:
//   Micro Stutter, Buffer Repeat, Reverse, Time Freeze, Retrigger,
//   Time Scrambling, Random Slice, Rhythmic Glitch (random mix of actions).
// Decisions use a transport-locked hash when the host is playing, so a
// glitch pattern repeats identically on every playback of the same bar.
#pragma once

#include "../ExperimentalModule.h"
#include "../../../Core/DspMath.h"
#include "../../../Core/Smoothing.h"
#include <vector>

namespace fraktor
{

class TemporalDestruction final : public ExperimentalModule
{
public:
    enum class Mode { MicroStutter = 0, BufferRepeat, Reverse, TimeFreeze, Retrigger, Scramble, RandomSlice, RhythmicGlitch, Count };

    void prepare(double sampleRate, int maxBlock) override;
    void reset() noexcept override;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept override;

    static double sliceBeats(int sliceChoice, int timeSigNum, int timeSigDen) noexcept;

private:
    enum class Action { Live, Stutter, Repeat, Reverse, Freeze, Retrigger, Scramble, RandomSlice, Gate };
    void startSlice(const ParamSnapshot& p, int64_t sliceId) noexcept;
    float rand01() noexcept;

    double sr = 48000.0;
    std::vector<float> buf[2];
    int size = 0, mask = 0;
    int64_t written = 0;                  // absolute number of samples written
    static constexpr int kHistory = 8;
    int64_t sliceStarts[kHistory] {};
    int     historyCount = 0;
    int64_t currentSliceId = -1;
    int64_t sliceStart = 0;
    int     sliceLen = 4800, elapsed = 0;

    Action  action = Action::Live;
    int64_t srcStart = 0;
    int     segLen = 0, segPos = 0, dir = 1;
    bool    fromLive = false;
    float   gate = 1.f;

    LinearSmoother liveMix;
    double freePos = 0.0;
    uint64_t hashSeed = 0;
    bool useHash = false;
    Random rng { 0x7E37 };
};

} // namespace fraktor
