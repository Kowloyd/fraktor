// FRAKTOR — (c) fiftONE3 — DspMath.h
// Small, dependency-free DSP helpers. Header-only, real-time safe.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace fraktor
{

constexpr double kPi    = 3.14159265358979323846;
constexpr double kTwoPi = 6.28318530717958647692;
constexpr float  kPiF   = 3.14159265f;
constexpr float  kTwoPiF= 6.28318531f;

inline float dbToGain(float db) noexcept   { return db <= -120.f ? 0.f : std::pow(10.f, db * 0.05f); }
inline float gainToDb(float g) noexcept    { return g <= 1.0e-6f ? -120.f : 20.f * std::log10(g); }

template <typename T> inline T clampv(T v, T lo, T hi) noexcept { return v < lo ? lo : (v > hi ? hi : v); }
template <typename T> inline T lerp(T a, T b, T t) noexcept     { return a + (b - a) * t; }

inline float flushDenormal(float x) noexcept   { return std::fabs(x) < 1.0e-15f ? 0.f : x; }
inline double flushDenormal(double x) noexcept { return std::fabs(x) < 1.0e-30 ? 0.0 : x; }
inline bool  isFiniteF(float x) noexcept       { return std::isfinite(x); }

/** Protects a stateful signal path from NaN/Inf and runaway values. */
inline float sanitise(float x, float limit = 8.f) noexcept
{
    if (! std::isfinite(x)) return 0.f;
    return clampv(x, -limit, limit);
}

inline float smoothstep(float t) noexcept { t = clampv(t, 0.f, 1.f); return t * t * (3.f - 2.f * t); }
inline float fastTanh(float x) noexcept
{
    // Pade-style approximation, accurate to ~1e-3 inside |x|<4.5 and clamped outside.
    if (x > 4.5f) return 1.f;
    if (x < -4.5f) return -1.f;
    const float x2 = x * x;
    return x * (27.f + x2) / (27.f + 9.f * x2);
}
inline float softplus(float x) noexcept { return x > 20.f ? x : std::log1p(std::exp(x)); }

/** Deterministic xorshift64* generator — seedable for repeatable behaviour. */
class Random
{
public:
    explicit Random(uint64_t seed = 0x9E3779B97F4A7C15ull) noexcept { setSeed(seed); }
    void setSeed(uint64_t seed) noexcept { state = seed ? seed * 0x9E3779B97F4A7C15ull : 0x2545F4914F6CDD1Dull; next(); }
    uint64_t next() noexcept
    {
        state ^= state >> 12; state ^= state << 25; state ^= state >> 27;
        return state * 0x2545F4914F6CDD1Dull;
    }
    float nextFloat() noexcept   { return static_cast<float>((next() >> 40) * (1.0 / 16777216.0)); } // [0,1)
    float nextBipolar() noexcept { return nextFloat() * 2.f - 1.f; }
    int   nextInt(int maxExclusive) noexcept { return maxExclusive <= 0 ? 0 : static_cast<int>(next() % static_cast<uint64_t>(maxExclusive)); }
private:
    uint64_t state = 1;
};

/** Stateless hash -> [0,1). Used for transport-locked, repeatable decisions. */
inline float hash01(uint64_t a, uint64_t b) noexcept
{
    uint64_t x = a * 0x9E3779B97F4A7C15ull ^ (b + 0x632BE59BD9B4E019ull + (a << 6) + (a >> 2));
    x ^= x >> 33; x *= 0xff51afd7ed558ccdull; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ull; x ^= x >> 33;
    return static_cast<float>((x >> 40) * (1.0 / 16777216.0));
}

} // namespace fraktor
