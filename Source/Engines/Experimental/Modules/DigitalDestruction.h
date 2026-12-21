// FRAKTOR — (c) fiftONE3 — DigitalDestruction.h
// MODULE 4 — DIGITAL DESTRUCTION (all stages active in series):
//   anti-alias pre-filter (Aliasing control) -> sample-rate reduction with
//   jitter (randomised hold periods) -> noise injection -> mu-law curved
//   quantisation / bit reduction -> digital (hard) clipping -> sample-hold
//   glitch (stuck buffer loops) -> digital failure (dropouts, bit flips).
#pragma once

#include "../ExperimentalModule.h"
#include "../../../Core/Filters.h"
#include "../../../Core/DspMath.h"
#include <vector>

namespace fraktor
{

class DigitalDestruction final : public ExperimentalModule
{
public:
    void prepare(double sampleRate, int maxBlock) override;
    void reset() noexcept override;
    void process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept override;

    static float quantise(float x, float bits, float muCurve) noexcept;   // exposed for tests

private:
    double sr = 48000.0;
    SVF aaFilter[2];
    float lastAaCut = -1.f;
    double holdPhase = 0.0, holdInc = 1.0;
    float held[2] {};
    // sample-hold glitch loop
    std::vector<float> loopBuf[2];
    int loopWrite = 0, loopLen = 0, loopPos = 0, loopRemaining = 0, loopStart = 0;
    // failure
    int dropRemaining = 0;
    Random rng { 0xD161 };
};

} // namespace fraktor
