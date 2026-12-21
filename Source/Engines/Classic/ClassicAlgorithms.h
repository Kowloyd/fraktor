// FRAKTOR — (c) fiftONE3 — ClassicAlgorithms.h
// Seven independent CLASSIC distortion algorithms. Each one has its own DSP
// structure (not a re-parameterised common waveshaper):
//
//   SoftClip    - algebraic n-th order sigmoid with variable knee
//   HardClip    - asymmetric hard limiter with 1st-order antiderivative AA
//   DiodeClip   - RC + anti-parallel diode ODE, trapezoidal + Newton solver
//   Transistor  - single-ended BJT style exponential stage with bias shift
//   Overdrive   - op-amp style: clean path + high-passed, diode-clipped path
//   Fuzz        - starved-bias, gated, rectifying fuzz
//   WaveShaper  - user-curve lookup table (atan / sine / polynomial morph)
#pragma once

#include "../../Core/DspMath.h"
#include "../../Core/Filters.h"

namespace fraktor::classic
{

enum class Algo { SoftClip = 0, HardClip, DiodeClip, Transistor, Overdrive, Fuzz, WaveShaper, Count };

struct ShapeParams
{
    float bias = 0.f;       // -1..1
    float symmetry = 0.f;   // -1..1
    float clipping = 0.5f;  // 0..1
    float driveGain = 1.f;  // linear drive already applied to the input
};

/** Per-channel state shared by the stateful algorithms. */
struct ChannelState
{
    double sampleRate = 48000.0;
    // HardClip ADAA
    float adaaX1 = 0.f;
    // DiodeClip ODE
    double diodeV = 0.0, diodeXPrev = 0.0, diodeFPrev = 0.0;
    // Transistor
    float trEnv = 0.f;
    // Overdrive
    OnePole odHighpass, odLowpass;
    // Fuzz
    float fuzzEnv = 0.f;

    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        odHighpass.setCutoff(720.f, sr);
        odLowpass.setCutoff(7200.f, sr);
        reset();
    }
    void reset() noexcept
    {
        adaaX1 = 0.f; diodeV = diodeXPrev = diodeFPrev = 0.0; trEnv = 0.f; fuzzEnv = 0.f;
        odHighpass.reset(); odLowpass.reset();
    }
};

float softClip  (ChannelState& s, float x, const ShapeParams& p) noexcept;
float hardClip  (ChannelState& s, float x, const ShapeParams& p) noexcept;
float diodeClip (ChannelState& s, float x, const ShapeParams& p) noexcept;
float transistor(ChannelState& s, float x, const ShapeParams& p) noexcept;
float overdrive (ChannelState& s, float x, const ShapeParams& p) noexcept;
float fuzz      (ChannelState& s, float x, const ShapeParams& p) noexcept;

/** Lookup-table waveshaper. Table is rebuilt (no allocation) when the curve changes. */
class WaveShaperTable
{
public:
    static constexpr int kSize = 2048;
    void update(float clipping, float symmetry, float bias) noexcept;
    float process(float x) const noexcept;
private:
    float table[kSize + 1] {};
    float lastClip = -1.f, lastSym = -9.f, lastBias = -9.f;
    static constexpr float kRange = 4.f;
};

} // namespace fraktor::classic
