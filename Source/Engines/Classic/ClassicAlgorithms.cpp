// FRAKTOR — (c) fiftONE3 — ClassicAlgorithms.cpp
#include "ClassicAlgorithms.h"

namespace fraktor::classic
{

// ---------------------------------------------------------------- Soft Clip
// y = x / (1 + |x|^n)^(1/n)    n = 1.5 (very soft) .. 7.5 (almost hard knee)
float softClip(ChannelState&, float x, const ShapeParams& p) noexcept
{
    const float n = 1.5f + 6.f * p.clipping;
    x += p.bias * 0.5f;
    const float g = x > 0.f ? 1.f + 0.6f * p.symmetry : 1.f - 0.6f * p.symmetry;
    const float u = x * g;
    const float y = u / std::pow(1.f + std::pow(std::fabs(u), n), 1.f / n);
    return y;
}

// ---------------------------------------------------------------- Hard Clip
// Asymmetric clamp with first-order ADAA (antiderivative anti-aliasing).
static inline float clampAD(float u, float lo, float hi) noexcept
{
    if (u < lo) return lo * u - 0.5f * lo * lo;
    if (u > hi) return hi * u - 0.5f * hi * hi;
    return 0.5f * u * u;
}

float hardClip(ChannelState& s, float x, const ShapeParams& p) noexcept
{
    const float threshold = dbToGain(-20.f * p.clipping);     // 0 .. -20 dB
    const float hi = 1.f;
    const float u = (x + p.bias * 0.4f) / threshold;
    const float lim = clampv(-(1.f - 0.6f * p.symmetry), -1.6f, -0.4f);   // negative rail moves with symmetry
    float y;
    const float d = u - s.adaaX1;
    if (std::fabs(d) < 1.0e-5f)
        y = clampv(0.5f * (u + s.adaaX1), lim, hi);
    else
        y = (clampAD(u, lim, hi) - clampAD(s.adaaX1, lim, hi)) / d;
    s.adaaX1 = u;
    return y;
}

// --------------------------------------------------------------- Diode Clip
// RC low-pass into an anti-parallel diode pair:
//   C dV/dt = (Vin - V)/R - Isp (e^{V/Vt} - 1) + Isn (e^{-V/Vt} - 1)
// Discretised with the trapezoidal rule, solved per sample with Newton.
float diodeClip(ChannelState& s, float xf, const ShapeParams& p) noexcept
{
    constexpr double R = 2200.0, C = 10.0e-9, Is = 2.52e-9;
    const double Vt = 0.02585 * 1.752 * (1.0 + 2.0 * (1.0 - p.clipping));   // 1..3 diodes in series
    const double Isp = Is * std::pow(10.0, 1.2 * p.symmetry);
    const double Isn = Is * std::pow(10.0, -1.2 * p.symmetry);
    const double T = 1.0 / s.sampleRate;
    const double x = static_cast<double>(xf) + p.bias * 0.3;

    auto f = [&](double V, double vin) noexcept
    {
        const double e = std::exp(clampv(V / Vt, -40.0, 40.0));
        const double ei = std::exp(clampv(-V / Vt, -40.0, 40.0));
        return (vin - V) / (R * C) - (Isp * (e - 1.0) - Isn * (ei - 1.0)) / C;
    };
    auto fd = [&](double V) noexcept
    {
        const double e = std::exp(clampv(V / Vt, -40.0, 40.0));
        const double ei = std::exp(clampv(-V / Vt, -40.0, 40.0));
        return -1.0 / (R * C) - (Isp * e + Isn * ei) / (C * Vt);
    };

    const double Vp = s.diodeV;
    const double fp = s.diodeFPrev;
    double V = Vp;
    for (int it = 0; it < 8; ++it)
    {
        const double g  = V - Vp - 0.5 * T * (f(V, x) + fp);
        const double gd = 1.0 - 0.5 * T * fd(V);
        double dV = g / gd;
        dV = clampv(dV, -0.2, 0.2);
        V -= dV;
        if (std::fabs(dV) < 1.0e-7) break;
    }
    if (! std::isfinite(V)) V = 0.0;
    s.diodeV = V;
    s.diodeFPrev = f(V, x);
    s.diodeXPrev = x;
    const double vf = Vt / 0.045;                               // forward voltage scale
    return static_cast<float>(V / (0.62 * vf));
}

// --------------------------------------------------------------- Transistor
// Single-ended exponential transfer with signal-dependent bias shift
// (coupling-cap charging) -> asymmetric, dynamic, even-order rich.
float transistor(ChannelState& s, float x, const ShapeParams& p) noexcept
{
    const float envCoeff = static_cast<float>(1.0 / (0.02 * s.sampleRate));
    s.trEnv = flushDenormal(s.trEnv + (std::fabs(x) - s.trEnv) * envCoeff);
    const float k = 1.f + 2.f * p.clipping;
    const float shift = -0.3f * s.trEnv * (1.f + p.symmetry);
    const float op = p.bias * 0.5f + shift;
    auto tf = [k](float v) noexcept
    {
        return v >= 0.f ? (1.f - std::exp(-k * v)) / k
                        : -(1.f - std::exp(1.8f * k * v)) / (1.8f * k);
    };
    const float y = tf(x + op) - tf(op);
    return y * k * 0.9f;
}

// ---------------------------------------------------------------- Overdrive
// Op-amp overdrive topology: unity clean path + diode-clipped, high-passed
// gain path (diodes in the feedback loop -> soft, mid-focused clipping).
float overdrive(ChannelState& s, float x, const ShapeParams& p) noexcept
{
    const float clean = x / std::max(1.f, p.driveGain);
    const float hp = s.odHighpass.highpass(x + p.bias * 0.2f);
    const float a = 1.f + 0.4f * p.symmetry;
    const float v = hp * (0.6f + 1.4f * p.clipping);
    const float clipped = v >= 0.f ? (1.f - std::exp(-v)) : -(1.f - std::exp(a * v)) / a;
    return s.odLowpass.lowpass(clean + clipped);
}

// --------------------------------------------------------------------- Fuzz
// Starved-bias two-transistor fuzz: very high gain, hard asymmetric knee,
// optional rectification (octave) and envelope gating (sputter).
float fuzz(ChannelState& s, float x, const ShapeParams& p) noexcept
{
    const float envCoeff = static_cast<float>(1.0 / (0.005 * s.sampleRate));
    s.fuzzEnv = flushDenormal(s.fuzzEnv + (std::fabs(x) - s.fuzzEnv) * envCoeff);
    const float starve = std::max(0.f, -p.bias);
    const float thr = 0.01f + 0.25f * starve;
    const float gate = smoothstep((s.fuzzEnv - thr) / (thr + 1.0e-4f));
    const float b = p.bias * 0.6f;
    float core = std::tanh(3.f * (x + b)) - std::tanh(3.f * b);
    const float ceilPos = 0.95f - 0.35f * p.clipping;
    if (core > ceilPos) core = ceilPos + (core - ceilPos) * 0.1f;
    const float oct = std::max(0.f, p.symmetry) * 0.7f;
    const float y = (1.f - oct) * core + oct * (std::fabs(core) * 2.f - 0.6f);
    return y * gate;
}

// -------------------------------------------------------------- Wave Shaper
void WaveShaperTable::update(float clipping, float symmetry, float bias) noexcept
{
    if (std::fabs(clipping - lastClip) < 1.0e-3f && std::fabs(symmetry - lastSym) < 1.0e-3f
        && std::fabs(bias - lastBias) < 1.0e-3f)
        return;
    lastClip = clipping; lastSym = symmetry; lastBias = bias;
    const float steep = 1.f + 3.f * clipping;
    for (int i = 0; i <= kSize; ++i)
    {
        const float u = (static_cast<float>(i) / kSize * 2.f - 1.f) * kRange + bias;
        const float a = std::atan(u * steep) / std::atan(kRange * steep);
        float y;
        if (symmetry >= 0.f)
        {
            const float sn = std::sin(u * (0.6f + 1.8f * clipping));
            y = lerp(a, sn, symmetry);
        }
        else
        {
            const float uc = clampv(u * 0.5f, -1.f, 1.f);
            const float poly = 1.5f * uc - 0.5f * uc * uc * uc + 0.35f * uc * uc;   // asymmetric polynomial
            y = lerp(a, poly, -symmetry);
        }
        table[i] = y;
    }
    // remove the static offset introduced by bias / asymmetry
    const float mid = table[kSize / 2];
    for (float& t : table) t -= mid;
}

float WaveShaperTable::process(float x) const noexcept
{
    const float pos = (clampv(x, -kRange, kRange) / kRange * 0.5f + 0.5f) * kSize;
    const int   i = std::min(static_cast<int>(pos), kSize - 1);
    const float f = pos - static_cast<float>(i);
    return table[i] + (table[i + 1] - table[i]) * f;
}

} // namespace fraktor::classic
