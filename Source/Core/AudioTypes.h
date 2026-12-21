// FRAKTOR — (c) fiftONE3 — AudioTypes.h
#pragma once

#include <cstdint>
#include <vector>
#include <algorithm>

namespace fraktor
{

/** Host transport / timing information for one chunk. */
struct ProcessContext
{
    double  sampleRate   = 48000.0;
    double  bpm          = 120.0;
    double  ppq          = 0.0;      // quarter notes since song start, at chunk start
    bool    isPlaying    = false;
    bool    hasTempo     = false;
    int     timeSigNum   = 4;
    int     timeSigDen   = 4;
    int64_t samplePos    = 0;        // free-running sample counter
    bool    transportJustStarted = false;
    bool    ecoMode      = false;
    int     oversamplingLog2 = 1;    // 0..4 (global setting)
};

/** Non-owning stereo view. Mono material is processed as dual mono. */
struct StereoView
{
    float* l = nullptr;
    float* r = nullptr;
    int    n = 0;
};

/** Owning, pre-allocated stereo scratch buffer. */
class StereoBuffer
{
public:
    void allocate(int maxSamples)
    {
        capacity = maxSamples;
        L.assign(static_cast<size_t>(maxSamples), 0.f);
        R.assign(static_cast<size_t>(maxSamples), 0.f);
    }
    StereoView view(int n) noexcept { return { L.data(), R.data(), std::min(n, capacity) }; }
    void copyFrom(const StereoView& v) noexcept
    {
        std::copy(v.l, v.l + v.n, L.begin());
        std::copy(v.r, v.r + v.n, R.begin());
    }
    void clear() noexcept { std::fill(L.begin(), L.end(), 0.f); std::fill(R.begin(), R.end(), 0.f); }
    float* left() noexcept  { return L.data(); }
    float* right() noexcept { return R.data(); }
    int size() const noexcept { return capacity; }
private:
    std::vector<float> L, R;
    int capacity = 0;
};

} // namespace fraktor
