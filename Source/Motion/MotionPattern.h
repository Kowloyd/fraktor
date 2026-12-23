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
    std::array<std::atomic<float>, kCurvePoints> curve;       // drawn curve for the Custom Curve shape, 0..1
    std::array<std::atomic<float>, kCurvePoints> envCurve;    // drawn curve for the Custom accel/decel envelope, 0..1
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
        {
            curve[static_cast<size_t>(i)] = static_cast<float>(i) / (kCurvePoints - 1);
            envCurve[static_cast<size_t>(i)] = static_cast<float>(i) / (kCurvePoints - 1);
        }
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
        for (int i = 0; i < kCurvePoints; ++i)
        {
            curve[static_cast<size_t>(i)] = o.curve[static_cast<size_t>(i)].load();
            envCurve[static_cast<size_t>(i)] = o.envCurve[static_cast<size_t>(i)].load();
        }
    }
};

/** Plain (non-atomic) copy of a pattern — used for undo / redo on the message thread. */
struct PatternSnapshot
{
    std::array<float, kMotionSteps> value {}, prob {}, velocity {}, length {};
    std::array<int,   kMotionSteps> repeat {};
    std::array<bool,  kMotionSteps> skip {}, accent {};
    std::array<float, kCurvePoints> curve {}, envCurve {};

    static PatternSnapshot capture(const MotionPattern& p) noexcept
    {
        PatternSnapshot d;
        for (size_t i = 0; i < static_cast<size_t>(kMotionSteps); ++i)
        {
            d.value[i] = p.value[i].load(); d.prob[i] = p.prob[i].load(); d.velocity[i] = p.velocity[i].load();
            d.length[i] = p.length[i].load(); d.repeat[i] = p.repeat[i].load();
            d.skip[i] = p.skip[i].load(); d.accent[i] = p.accent[i].load();
        }
        for (size_t i = 0; i < static_cast<size_t>(kCurvePoints); ++i) { d.curve[i] = p.curve[i].load(); d.envCurve[i] = p.envCurve[i].load(); }
        return d;
    }
    void applyTo(MotionPattern& p) const noexcept
    {
        for (size_t i = 0; i < static_cast<size_t>(kMotionSteps); ++i)
        {
            p.value[i] = value[i]; p.prob[i] = prob[i]; p.velocity[i] = velocity[i]; p.length[i] = length[i];
            p.repeat[i] = repeat[i]; p.skip[i] = skip[i]; p.accent[i] = accent[i];
        }
        for (size_t i = 0; i < static_cast<size_t>(kCurvePoints); ++i) { p.curve[i] = curve[i]; p.envCurve[i] = envCurve[i]; }
    }
    bool operator==(const PatternSnapshot& o) const noexcept
    {
        return value == o.value && prob == o.prob && velocity == o.velocity && length == o.length && repeat == o.repeat
            && skip == o.skip && accent == o.accent && curve == o.curve && envCurve == o.envCurve;
    }
    bool operator!=(const PatternSnapshot& o) const noexcept { return ! (*this == o); }
};

} // namespace fraktor
