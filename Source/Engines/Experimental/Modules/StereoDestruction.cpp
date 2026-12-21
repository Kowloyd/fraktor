// FRAKTOR — (c) fiftONE3 — StereoDestruction.cpp
#include "StereoDestruction.h"

namespace fraktor
{

void StereoDestruction::prepare(double sampleRate, int)
{
    sr = sampleRate;
    sideShift.prepare(sr);
    for (auto& d : crossDelay) d.prepare(static_cast<int>(sr * 0.02) + 4);
    for (auto& d : dc) d.prepare(sr, 8.f);
    reset();
}

void StereoDestruction::reset() noexcept
{
    sideShift.reset();
    for (auto& b : sidePhase) b.reset();
    for (auto& d : crossDelay) d.reset();
    for (auto& d : dc) d.reset();
    lfoPhase = 0.0; coeffCounter = 0;
}

void StereoDestruction::process(StereoView io, const ParamSnapshot& p, const ProcessContext&, const ModuleIO&) noexcept
{
    const float width = p.pct(PID::StWidth);              // 0..2
    const float offset = p.pct(PID::StOffset);            // -1..1
    const float drive = p.pct(PID::StDrive);
    const float ms = p.pct(PID::StMsDrive);               // -1 mid .. +1 side
    const float phase = p.pct(PID::StPhase);
    const float rate = p[PID::StRate];
    const float shift = p[PID::StShift];
    const float cross = p.pct(PID::StCross) * 0.6f;

    const float baseDb = drive * 24.f;
    const float gL = dbToGain(baseDb + offset * 9.f), gR = dbToGain(baseDb - offset * 9.f);
    // M/S balance: -1 drives only the mid, +1 only the side (6 dB minimum drive)
    const float msDb = 6.f + baseDb;
    const float gM = dbToGain(msDb * (1.f - ms)), gS = dbToGain(msDb * (1.f + ms));
    const float dL = static_cast<float>(sr * 0.007), dR = static_cast<float>(sr * 0.011);

    for (int i = 0; i < io.n; ++i)
    {
        // channel cross feedback
        float l = io.l[i] + cross * std::tanh(crossDelay[1].read(dR));
        float r = io.r[i] + cross * std::tanh(crossDelay[0].read(dL));

        // independent / asymmetric L/R saturation
        if (drive > 0.f || offset != 0.f)
        {
            l = std::tanh(l * gL) / std::sqrt(gL);
            r = std::tanh(r * gR) / std::sqrt(gR);
        }

        // mid / side distortion
        float m = 0.5f * (l + r), s = 0.5f * (l - r);
        if (ms != 0.f)
        {
            m = std::tanh(m * gM) / std::sqrt(gM);
            s = std::tanh(s * gS) / std::sqrt(gS);
        }

        // stereo frequency shift on the side signal
        if (shift > 0.f) s = sideShift.process(s, shift);

        // phase modulation of the side signal (swept 2nd order allpass)
        if (phase > 0.f)
        {
            lfoPhase += kTwoPi * rate / sr;
            if (lfoPhase > kTwoPi) lfoPhase -= kTwoPi;
            if (++coeffCounter >= 16)
            {
                coeffCounter = 0;
                const double f = 300.0 * std::pow(2.0, 3.0 * phase * (0.5 + 0.5 * std::sin(lfoPhase)));
                sidePhase[0].set(Biquad::Type::Allpass, sr, f, 0.7);
                sidePhase[1].set(Biquad::Type::Allpass, sr, f * 1.7, 0.7);
            }
            const float sp = sidePhase[1].process(sidePhase[0].process(s));
            s = lerp(s, sp, phase);
        }

        s *= width;
        l = m + s; r = m - s;
        crossDelay[0].push(l);
        crossDelay[1].push(r);
        io.l[i] = dc[0].process(sanitise(l, 4.f));
        io.r[i] = dc[1].process(sanitise(r, 4.f));
    }
}

} // namespace fraktor
