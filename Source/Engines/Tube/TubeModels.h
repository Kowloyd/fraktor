// FRAKTOR — (c) fiftONE3 — TubeModels.h
// ENGINE 2 — TUBE nonlinear models. These are stateful models, not static
// curves:
//   Triode       - Child-law plate current, grid conduction, cathode-bias
//                  memory (RC) -> dynamic operating point shift.
//   Pentode      - class-AB push-pull pair of pentode halves with plate
//                  knee, imbalance-controlled even harmonics.
//   Transformer  - core flux integration, hysteretic saturation of the flux,
//                  differentiation back to voltage (LF saturates first),
//                  leakage-inductance HF loss.
//   TubeComp     - variable-mu compressor: RMS sidechain drives both grid
//                  level and bias (gain reduction + harmonic change).
// Power-supply sag is shared by all models (see TubeEngine).
#pragma once

#include "../../Core/DspMath.h"
#include "../../Core/Filters.h"

namespace fraktor::tube
{

enum class Model { Triode = 0, Pentode, Transformer, TubeCompression, Count };

struct ModelParams
{
    float bias = 0.f;        // -1..1
    float harmonics = 0.5f;  // 0..1
    float drive = 0.3f;      // 0..1 (for compressor threshold)
};

struct ModelState
{
    double sampleRate = 48000.0;
    float vk = 0.f;                         // triode cathode memory
    float cathodeCoeff = 0.f;
    double phi = 0.0, phiSPrev = 0.0, phiPrev = 0.0; // transformer flux
    float dir = 0.f;
    float compMs = 0.f, compCoeffA = 0.f, compCoeffR = 0.f, grSmoothed = 1.f;
    OnePole leakage;

    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        cathodeCoeff = static_cast<float>(1.0 / (0.015 * sr));
        compCoeffA = static_cast<float>(std::exp(-1.0 / (0.010 * sr)));
        compCoeffR = static_cast<float>(std::exp(-1.0 / (0.200 * sr)));
        leakage.setCutoff(16000.f, sr);
        reset();
    }
    void reset() noexcept
    {
        vk = 0.f; phi = phiSPrev = phiPrev = 0.0; dir = 0.f; compMs = 0.f; grSmoothed = 1.f; leakage.reset();
    }
};

float triode(ModelState& s, float x, const ModelParams& p) noexcept;
float pentode(ModelState& s, float x, const ModelParams& p) noexcept;
float transformer(ModelState& s, float x, const ModelParams& p) noexcept;
float tubeCompressor(ModelState& s, float x, const ModelParams& p, float& gainReductionDb) noexcept;

} // namespace fraktor::tube
