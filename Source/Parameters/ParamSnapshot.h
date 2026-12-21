// FRAKTOR — (c) fiftONE3 — ParamSnapshot.h
// Plain (denormalised) parameter values for one processing chunk.
// Filled on the audio thread from the host parameters, then modulated by the
// Motion Designer before it reaches the DSP. No allocation, trivially copyable.
#pragma once

#include "ParamTable.h"

namespace fraktor
{

struct ParamSnapshot
{
    std::array<float, kNumParams> v {};

    float operator[](PID p) const noexcept { return v[static_cast<size_t>(idx(p))]; }
    float& at(PID p) noexcept              { return v[static_cast<size_t>(idx(p))]; }

    bool  b(PID p) const noexcept   { return (*this)[p] >= 0.5f; }
    int   i(PID p) const noexcept   { return static_cast<int>((*this)[p] + 0.5f); }
    float pct(PID p) const noexcept { return (*this)[p] * 0.01f; }   // 0..100 -> 0..1

    void setDefaults() noexcept
    {
        for (int k = 0; k < kNumParams; ++k)
            v[static_cast<size_t>(k)] = allSpecs()[k].def;
    }
};

} // namespace fraktor
