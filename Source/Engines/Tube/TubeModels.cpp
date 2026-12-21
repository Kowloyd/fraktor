// FRAKTOR — (c) fiftONE3 — TubeModels.cpp
#include "TubeModels.h"

namespace fraktor::tube
{

namespace
{
    constexpr float kKnee = 3.f;       // softness of plate-current cutoff
    constexpr float kCutoff = 1.5f;    // grid voltage (normalised) at cutoff

    inline float sigmoid(float x) noexcept { return 1.f / (1.f + std::exp(-x)); }

    /** Child-law plate current with soft cutoff: Ip = (softplus(k (vg + Vc)) / k)^1.5 */
    inline float plateCurrent(float vg) noexcept
    {
        const float e = softplus(kKnee * (vg + kCutoff)) / kKnee;
        return e * std::sqrt(e);
    }
    inline float plateSlope(float vg) noexcept
    {
        const float e = softplus(kKnee * (vg + kCutoff)) / kKnee;
        return 1.5f * std::sqrt(std::max(e, 1.0e-6f)) * sigmoid(kKnee * (vg + kCutoff));
    }
}

// ------------------------------------------------------------------- Triode
float triode(ModelState& s, float x, const ModelParams& p) noexcept
{
    const float op = p.bias * 0.8f - p.harmonics * 0.5f;        // colder bias -> more 2nd harmonic
    float vg = x + op - s.vk;
    // grid conduction: positive grid swings are loaded by the grid current
    const float gridK = 0.4f + 1.6f * p.harmonics;
    if (vg > 0.f) vg = vg / (1.f + gridK * vg);

    const float ip0 = plateCurrent(op);
    const float gm  = plateSlope(op);
    float ip = plateCurrent(vg);
    const float ipMax = ip0 * 6.f + 0.5f;
    ip = ip / (1.f + ip / ipMax);                                // plate saturation
    const float ipRel = ip - ip0 / (1.f + ip0 / ipMax);

    // cathode resistor + bypass cap: slow memory of the plate current
    s.vk = flushDenormal(s.vk + (ipRel * 0.12f - s.vk) * s.cathodeCoeff);
    return ipRel / std::max(gm, 0.05f);
}

// ------------------------------------------------------------------ Pentode
float pentode(ModelState&, float x, const ModelParams& p) noexcept
{
    const float idle = 0.6f + 0.5f * p.bias;                    // class AB idle point
    const float imb = 0.35f * p.harmonics;                       // half imbalance -> even order
    auto half = [idle](float v) noexcept
    {
        const float e = softplus(kKnee * (v + idle)) / kKnee;
        float ip = e * std::sqrt(e);
        // pentode plate knee: current flattens hard above the knee
        const float knee = 1.4f;
        ip = ip / std::pow(1.f + std::pow(ip / knee, 4.f), 0.25f);
        return ip;
    };
    const float y = half(x * (1.f + imb)) - half(-x * (1.f - imb));
    const float slope = 2.f * plateSlope(idle - kCutoff);         // small signal gain at x=0
    return y / std::max(slope, 0.05f);
}

// -------------------------------------------------------------- Transformer
float transformer(ModelState& s, float x, const ModelParams& p) noexcept
{
    // Core flux is the integral of the applied voltage: low frequencies build
    // more flux and therefore saturate first (frequency-dependent saturation).
    const double fRef = 80.0;
    const double w = kTwoPi * fRef / s.sampleRate;
    const double leak = 1.0 - kTwoPi * 4.0 / s.sampleRate;       // ~4 Hz LF corner
    s.phi = s.phi * leak + static_cast<double>(x) * w;

    // hysteresis: the saturation curve is offset in the direction of travel
    const double dphi = s.phi - s.phiPrev;
    s.phiPrev = s.phi;
    const float target = dphi > 0.0 ? 1.f : (dphi < 0.0 ? -1.f : s.dir);
    s.dir += (target - s.dir) * 0.02f;
    const double h = 0.25 * p.harmonics * s.dir;
    const double psat = 1.0 + 0.5 * p.bias;
    const double phiS = psat * std::tanh((s.phi + h) / psat) - psat * std::tanh(h / psat);

    const double y = (phiS - s.phiSPrev) / w;
    s.phiSPrev = phiS;
    return s.leakage.lowpass(static_cast<float>(y));
}

// --------------------------------------------------------- Tube Compression
float tubeCompressor(ModelState& s, float x, const ModelParams& p, float& gainReductionDb) noexcept
{
    const float thrDb = -6.f - 30.f * p.drive;
    const float ratio = 2.f + 8.f * p.harmonics;
    const float sq = x * x;
    const float c = sq > s.compMs ? s.compCoeffA : s.compCoeffR;
    s.compMs = flushDenormal(sq + c * (s.compMs - sq));
    const float envDb = gainToDb(std::sqrt(s.compMs) + 1.0e-9f);
    const float over = std::max(0.f, envDb - thrDb);
    const float grDb = over * (1.f - 1.f / ratio);
    const float gr = dbToGain(-grDb);
    s.grSmoothed += (gr - s.grSmoothed) * 0.05f;
    gainReductionDb = grDb;

    // variable-mu: gain reduction moves the bias towards cutoff as well
    ModelParams tp = p;
    tp.bias = clampv(p.bias - (1.f - s.grSmoothed) * 0.6f, -1.f, 1.f);
    const float y = triode(s, x * s.grSmoothed, tp);
    const float makeup = dbToGain(-thrDb * 0.35f);
    return y * makeup;
}

} // namespace fraktor::tube
