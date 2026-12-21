// FRAKTOR — (c) fiftONE3 — Hilbert.h
// IIR allpass-pair Hilbert transformer (Olli Niemitalo's 8th order design).
// Produces an analytic signal (re, im) with ~90 degree phase difference over
// roughly 20 Hz .. 0.47 fs. Used for frequency shifting and analytic-signal
// distortion.
#pragma once

#include "DspMath.h"

namespace fraktor
{

class Hilbert
{
public:
    struct Analytic { float re, im; };

    void reset() noexcept
    {
        for (auto& s : stA) s = {};
        for (auto& s : stB) s = {};
        prevB = 0.f;
    }

    Analytic process(float x) noexcept
    {
        static constexpr float ca[4] = { 0.6923878f, 0.9360654322959f, 0.9882295226860f, 0.9987488452737f };
        static constexpr float cb[4] = { 0.4021921162426f, 0.8561710882420f, 0.9722909545651f, 0.9952884791278f };
        float a = x, b = x;
        for (int i = 0; i < 4; ++i) a = section(stA[i], ca[i] * ca[i], a);
        for (int i = 0; i < 4; ++i) b = section(stB[i], cb[i] * cb[i], b);
        const Analytic out { a, prevB };
        prevB = b;                                 // path B is delayed by one sample
        return out;
    }

private:
    struct State { float x1 = 0, x2 = 0, y1 = 0, y2 = 0; };
    static float section(State& s, float c2, float x) noexcept
    {
        const float y = c2 * (x + s.y2) - s.x2;
        s.x2 = s.x1; s.x1 = x;
        s.y2 = s.y1; s.y1 = flushDenormal(y);
        return y;
    }
    State stA[4], stB[4];
    float prevB = 0.f;
};

/** Single-sideband frequency shifter built on the Hilbert pair. */
class FrequencyShifter
{
public:
    void prepare(double sr) noexcept { sampleRate = sr; reset(); }
    void reset() noexcept { hilbert.reset(); phase = 0.0; }
    float process(float x, float shiftHz) noexcept
    {
        const auto a = hilbert.process(x);
        phase += kTwoPi * shiftHz / sampleRate;
        if (phase > kTwoPi) phase -= kTwoPi;
        if (phase < 0.0)    phase += kTwoPi;
        const float c = static_cast<float>(std::cos(phase)), s = static_cast<float>(std::sin(phase));
        return a.re * c - a.im * s;
    }
private:
    Hilbert hilbert;
    double sampleRate = 48000.0, phase = 0.0;
};

} // namespace fraktor
