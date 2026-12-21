// FRAKTOR — (c) fiftONE3 — FrequencyDestruction.cpp
#include "FrequencyDestruction.h"

namespace fraktor
{

void FrequencyDestruction::prepare(double sampleRate, int)
{
    sr = sampleRate;
    for (auto& c : ch)
    {
        c.shifter.prepare(sr);
        c.fmDelay.prepare(static_cast<int>(sr * 0.02) + 8);
        c.dc.prepare(sr, 8.f);
    }
    freqS.prepare(sr, 0.03); shiftS.prepare(sr, 0.03);
    reset();
}

void FrequencyDestruction::reset() noexcept
{
    for (auto& c : ch)
    {
        c.shifter.reset(); c.analytic.reset(); c.fmDelay.reset(); c.resonator.reset(); c.dc.reset();
        for (auto& a : c.stretch) a.reset();
        c.fb = 0.f;
    }
    carrierPhase = lfoPhase = 0.0;
    lastResFreq = lastResQ = -1.f;
}

void FrequencyDestruction::process(StereoView io, const ParamSnapshot& p, const ProcessContext&, const ModuleIO&) noexcept
{
    const auto algo = static_cast<Algo>(clampv(p.i(PID::FreqAlgo), 0, static_cast<int>(Algo::Count) - 1));
    const float depth = p.pct(PID::FreqDepth);
    const float fbAmt = p.pct(PID::FreqFeedback) * 0.92f;
    const float res = p.pct(PID::FreqResonance);
    const float rate = p[PID::FreqRate];
    freqS.setTarget(p[PID::FreqFrequency]);
    shiftS.setTarget(p[PID::FreqShift]);

    const float resQ = 0.7f + res * 18.f;
    const float resF = p[PID::FreqFrequency];
    if (res > 0.f && (std::fabs(resF - lastResFreq) > 0.5f || std::fabs(resQ - lastResQ) > 0.01f))
    {
        for (auto& c : ch) c.resonator.set(resF, resQ, sr);
        lastResFreq = resF; lastResQ = resQ;
    }
    // dispersion amount for Harmonic Stretch
    const float apCoeff = -0.15f - 0.8f * depth;
    if (algo == Algo::Stretch)
        for (auto& c : ch) for (auto& a : c.stretch) a.setCoeff(apCoeff);

    const int mult = 1 + static_cast<int>(depth * 3.f + 0.5f);      // phase multiplier 1..4

    float* chans[2] = { io.l, io.r };
    for (int i = 0; i < io.n; ++i)
    {
        lfoPhase += kTwoPi * rate / sr;
        if (lfoPhase > kTwoPi) lfoPhase -= kTwoPi;
        const float lfo = static_cast<float>(std::sin(lfoPhase));
        const float f = std::max(0.1f, freqS.next() * (1.f + 0.5f * depth * lfo));
        const float shift = shiftS.next() * (1.f + 0.5f * depth * lfo);
        carrierPhase += kTwoPi * f / sr;
        if (carrierPhase > kTwoPi) carrierPhase -= kTwoPi;
        const float car = static_cast<float>(std::sin(carrierPhase));

        for (int c = 0; c < 2; ++c)
        {
            Channel& C = ch[c];
            const float in = chans[c][i] + fbAmt * C.fb;
            float y = in;
            switch (algo)
            {
                case Algo::Shift:  y = C.shifter.process(in, c == 0 ? shift : shift * 1.003f); break;
                case Algo::Ring:   y = in * car; break;
                case Algo::AM:     y = in * (1.f - 0.5f * depth + 0.5f * depth * car); break;
                case Algo::FM:
                {
                    C.fmDelay.push(in);
                    const float base = static_cast<float>(sr * 0.004);
                    const float dev = static_cast<float>(sr * 0.0035) * depth;
                    y = C.fmDelay.read(base + dev * car);
                    break;
                }
                case Algo::Stretch:
                {
                    for (auto& a : C.stretch) y = a.process(y);
                    break;
                }
                case Algo::SpectralDist:
                {
                    const auto a = C.analytic.process(in);
                    const float mag = std::sqrt(a.re * a.re + a.im * a.im);
                    if (mag < 1.0e-9f) { y = 0.f; break; }
                    // cos(m * phi) via Chebyshev polynomial of cos(phi)
                    const float cphi = a.re / mag;
                    float t0 = 1.f, t1 = cphi;
                    for (int k = 2; k <= mult; ++k) { const float t2 = 2.f * cphi * t1 - t0; t0 = t1; t1 = t2; }
                    const float shaped = std::pow(mag, 1.f - 0.7f * depth);
                    y = shaped * t1;
                    break;
                }
                default: break;
            }
            if (res > 0.f)
                y = lerp(y, C.resonator.process(y).bp * (1.f + res * 2.f), res);
            y = C.dc.process(sanitise(y, 4.f));
            C.fb = std::tanh(y);
            chans[c][i] = y;
        }
    }
}

} // namespace fraktor
