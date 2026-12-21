// FRAKTOR — (c) fiftONE3 — Filters.h
// Basic filter building blocks: one-pole, DC blocker, RBJ biquad, TPT SVF,
// Linkwitz-Riley 4th order sections. All coefficient setters are allocation
// free and may be called from the audio thread.
#pragma once

#include "DspMath.h"

namespace fraktor
{

class OnePole
{
public:
    void setCutoff(float hz, double sr) noexcept
    {
        hz = clampv(hz, 1.f, static_cast<float>(sr * 0.49));
        a = static_cast<float>(std::exp(-kTwoPi * hz / sr));
    }
    float lowpass(float x) noexcept  { z = flushDenormal(x + a * (z - x)); return z; }
    float highpass(float x) noexcept { return x - lowpass(x); }
    void  reset(float v = 0.f) noexcept { z = v; }
    float state() const noexcept { return z; }
private:
    float a = 0.f, z = 0.f;
};

class DCBlocker
{
public:
    void prepare(double sr, float cutoffHz = 8.f) noexcept { r = static_cast<float>(1.0 - kTwoPi * cutoffHz / sr); r = clampv(r, 0.9f, 0.99999f); }
    float process(float x) noexcept { const float y = x - x1 + r * y1; x1 = x; y1 = flushDenormal(y); return y1; }
    void reset() noexcept { x1 = y1 = 0.f; }
private:
    float r = 0.995f, x1 = 0.f, y1 = 0.f;
};

/** RBJ cookbook biquad, transposed direct form II with double state. */
class Biquad
{
public:
    enum class Type { Lowpass, Highpass, Bandpass, Notch, Peak, LowShelf, HighShelf, Allpass };

    void set(Type t, double sr, double f, double q, double gainDb = 0.0) noexcept
    {
        f = clampv(f, 5.0, sr * 0.49);
        q = std::max(q, 0.05);
        const double A  = std::pow(10.0, gainDb / 40.0);
        const double w0 = kTwoPi * f / sr;
        const double cw = std::cos(w0), sw = std::sin(w0);
        const double alpha = sw / (2.0 * q);
        double b0 = 1, b1 = 0, b2 = 0, a0 = 1, a1 = 0, a2 = 0;
        switch (t)
        {
            case Type::Lowpass:  b0 = (1 - cw) / 2; b1 = 1 - cw; b2 = (1 - cw) / 2; a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case Type::Highpass: b0 = (1 + cw) / 2; b1 = -(1 + cw); b2 = (1 + cw) / 2; a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case Type::Bandpass: b0 = alpha; b1 = 0; b2 = -alpha; a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case Type::Notch:    b0 = 1; b1 = -2 * cw; b2 = 1; a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case Type::Allpass:  b0 = 1 - alpha; b1 = -2 * cw; b2 = 1 + alpha; a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha; break;
            case Type::Peak:     b0 = 1 + alpha * A; b1 = -2 * cw; b2 = 1 - alpha * A; a0 = 1 + alpha / A; a1 = -2 * cw; a2 = 1 - alpha / A; break;
            case Type::LowShelf:
            {
                const double sq = 2 * std::sqrt(A) * alpha;
                b0 = A * ((A + 1) - (A - 1) * cw + sq); b1 = 2 * A * ((A - 1) - (A + 1) * cw); b2 = A * ((A + 1) - (A - 1) * cw - sq);
                a0 = (A + 1) + (A - 1) * cw + sq;      a1 = -2 * ((A - 1) + (A + 1) * cw);    a2 = (A + 1) + (A - 1) * cw - sq;
                break;
            }
            case Type::HighShelf:
            {
                const double sq = 2 * std::sqrt(A) * alpha;
                b0 = A * ((A + 1) + (A - 1) * cw + sq); b1 = -2 * A * ((A - 1) + (A + 1) * cw); b2 = A * ((A + 1) + (A - 1) * cw - sq);
                a0 = (A + 1) - (A - 1) * cw + sq;      a1 = 2 * ((A - 1) - (A + 1) * cw);      a2 = (A + 1) - (A - 1) * cw - sq;
                break;
            }
        }
        B0 = b0 / a0; B1 = b1 / a0; B2 = b2 / a0; A1 = a1 / a0; A2 = a2 / a0;
    }

    float process(float xf) noexcept
    {
        const double x = xf;
        const double y = B0 * x + s1;
        s1 = flushDenormal(B1 * x - A1 * y + s2);
        s2 = flushDenormal(B2 * x - A2 * y);
        return static_cast<float>(y);
    }
    void reset() noexcept { s1 = s2 = 0.0; }

private:
    double B0 = 1, B1 = 0, B2 = 0, A1 = 0, A2 = 0;
    double s1 = 0, s2 = 0;
};

/** Topology-preserving-transform state variable filter (Zavalishin). */
class SVF
{
public:
    struct Out { float lp, bp, hp; };
    void set(float hz, float q, double sr) noexcept
    {
        hz = clampv(hz, 10.f, static_cast<float>(sr * 0.48));
        g = static_cast<float>(std::tan(kPi * hz / sr));
        k = 1.f / std::max(q, 0.05f);
        a1 = 1.f / (1.f + g * (g + k));
        a2 = g * a1; a3 = g * a2;
    }
    Out process(float x) noexcept
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = flushDenormal(2.f * v1 - ic1);
        ic2 = flushDenormal(2.f * v2 - ic2);
        return { v2, v1, x - k * v1 - v2 };
    }
    void reset() noexcept { ic1 = ic2 = 0.f; }
private:
    float g = 0.f, k = 1.f, a1 = 0.f, a2 = 0.f, a3 = 0.f, ic1 = 0.f, ic2 = 0.f;
};

/** Linkwitz-Riley 4th order low/high pair (two cascaded Butterworth biquads). */
class LR4
{
public:
    void set(double sr, double f) noexcept
    {
        constexpr double q = 0.70710678118654752;
        for (auto& b : lp) b.set(Biquad::Type::Lowpass, sr, f, q);
        for (auto& b : hp) b.set(Biquad::Type::Highpass, sr, f, q);
    }
    float low(float x) noexcept  { return lp[1].process(lp[0].process(x)); }
    float high(float x) noexcept { return hp[1].process(hp[0].process(x)); }
    void reset() noexcept { for (auto& b : lp) b.reset(); for (auto& b : hp) b.reset(); }
private:
    Biquad lp[2], hp[2];
};

/** First-order allpass (used for dispersion / phase modulation). */
class Allpass1
{
public:
    void setCoeff(float c) noexcept { a = clampv(c, -0.999f, 0.999f); }
    float process(float x) noexcept { const float y = a * x + z; z = flushDenormal(x - a * y); return y; }
    void reset() noexcept { z = 0.f; }
private:
    float a = 0.f, z = 0.f;
};

} // namespace fraktor
