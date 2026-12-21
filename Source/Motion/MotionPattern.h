// FRAKTOR — (c) fiftONE3 — MotionPattern.h
// Step data of one motion channel, shared lock-free between the GUI (writer)
// and the audio thread (reader): every field is an independent atomic.
// Not automatable (stored in the plugin state, not as host parameters).
#pragma once

#include <array>
#include <atomic>
#include <cstddef>

namespace fraktor
{

constexpr int kMotionSteps = 32;
constexpr int kCurvePoints = 128;

struct MotionPattern
{
    std::array<std::atomic<float>, kMotionSteps> value, prob, velocity, length;
    std::array<std::atomic<int>,   kMotionSteps> repeat;      // 1..4 ratchets
    std::array<std::atomic<bool>,  kMotionSteps> skip, accent;
    std::array<std::atomic<float>, kCurvePoints> curve;       // custom drawn curve 0..1
    std::atomic<bool> resetRequest { false };

    MotionPattern() { clear(); }

    void clear() noexcept
    {
        for (int i = 0; i < kMotionSteps; ++i)
        {
            value[static_cast<size_t>(i)] = 0.f; prob[static_cast<size_t>(i)] = 1.f;
            velocity[static_cast<size_t>(i)] = 1.f; length[static_cast<size_t>(i)] = 1.f;
            repeat[static_cast<size_t>(i)] = 1; skip[static_cast<size_t>(i)] = false; accent[static_cast<size_t>(i)] = false;
        }
        for (int i = 0; i < kCurvePoints; ++i)
            curve[static_cast<size_t>(i)] = static_cast<float>(i) / (kCurvePoints - 1);
    }

    void copyFrom(const MotionPattern& o) noexcept
    {
        for (int i = 0; i < kMotionSteps; ++i)
        {
            const auto k = static_cast<size_t>(i);
            value[k] = o.value[k].load(); prob[k] = o.prob[k].load(); velocity[k] = o.velocity[k].load();
            length[k] = o.length[k].load(); repeat[k] = o.repeat[k].load(); skip[k] = o.skip[k].load();
            accent[k] = o.accent[k].load();
        }
        for (int i = 0; i < kCurvePoints; ++i) curve[static_cast<size_t>(i)] = o.curve[static_cast<size_t>(i)].load();
    }
};

} // namespace fraktor
