// FRAKTOR — (c) fiftONE3 — TestHelpers.h
#pragma once

#include "TestFramework.h"
#include "Core/AudioTypes.h"
#include "Core/DspMath.h"
#include "Parameters/ParamSnapshot.h"

#include <vector>

namespace fth
{
using namespace fraktor;

inline ParamSnapshot defaults() { ParamSnapshot p; p.setDefaults(); return p; }

inline std::vector<float> sine(int n, double freq, double sr, float amp = 0.5f)
{
    std::vector<float> v(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) v[static_cast<size_t>(i)] = amp * static_cast<float>(std::sin(kTwoPi * freq * i / sr));
    return v;
}

inline bool allFinite(const std::vector<float>& v, float limit = 100.f)
{
    for (float x : v) if (! std::isfinite(x) || std::fabs(x) > limit) return false;
    return true;
}

inline float rms(const std::vector<float>& v, size_t from = 0)
{
    double s = 0.0; size_t n = 0;
    for (size_t i = from; i < v.size(); ++i) { s += double(v[i]) * v[i]; ++n; }
    return n ? static_cast<float>(std::sqrt(s / n)) : 0.f;
}

/** Runs a processor over a long signal in host-sized blocks. */
template <typename Fn>
void runBlocks(std::vector<float>& L, std::vector<float>& R, int block, Fn&& fn)
{
    for (size_t off = 0; off < L.size(); off += static_cast<size_t>(block))
    {
        const int n = static_cast<int>(std::min(L.size() - off, static_cast<size_t>(block)));
        fn(StereoView { L.data() + off, R.data() + off, n });
    }
}
} // namespace fth
