// FRAKTOR — (c) fiftONE3 — FeedbackDestruction.cpp
#include "FeedbackDestruction.h"

namespace fraktor
{

void FeedbackDestruction::prepare(double sampleRate, int)
{
    sr = sampleRate;
    for (auto& c : ch)
    {
        c.delay.prepare(static_cast<int>(sr * 1.25) + 16);       // 1 s + modulation headroom
        c.dc.prepare(sr, 10.f);
    }
    delayS.prepare(sr, 0.08);                                     // smooth delay changes (tape-like)
    reset();
}

void FeedbackDestruction::reset() noexcept
{
    for (auto& c : ch)
    {
        c.delay.reset(); c.lp.reset(); c.hp.reset(); c.damp.reset(); c.reson.reset(); c.dc.reset(); c.loop = 0.f;
    }
    lfoPhase = 0.0;
    lastTone = -999.f; lastDamp = lastRes = lastDelay = -1.f;
}

void FeedbackDestruction::process(StereoView io, const ParamSnapshot& p, const ProcessContext&, const ModuleIO& extra) noexcept
{
    const float amount = p.pct(PID::FbAmount) * 0.98f;
    const float tone = p.pct(PID::FbTone);
    const float damping = p.pct(PID::FbDamping);
    const float res = p.pct(PID::FbResonance);
    const float stereo = p.pct(PID::FbStereo);
    const float modAmt = p.pct(PID::FbModulation);
    const float cross = p.pct(PID::FbCross) * 0.7f;
    const float delayMs = p[PID::FbDelay];

    if (tone != lastTone)
    {
        // frequency-dependent feedback: tilt the loop towards lows or highs
        const float lpHz = tone < 0.f ? 18000.f * std::pow(0.02f, -tone) : 18000.f;
        const float hpHz = tone > 0.f ? 20.f + 2000.f * tone * tone : 20.f;
        for (auto& c : ch) { c.lp.setCutoff(lpHz, sr); c.hp.setCutoff(hpHz, sr); }
        lastTone = tone;
    }
    if (damping != lastDamp)
    {
        const float dHz = 20000.f * std::pow(0.03f, damping);
        for (auto& c : ch) c.damp.setCutoff(dHz, sr);
        lastDamp = damping;
    }
    if (res != lastRes || delayMs != lastDelay)
    {
        // resonant band-pass tuned to the loop's fundamental (x4), filtered feedback
        const float f0 = clampv(4000.f / std::max(delayMs, 0.25f), 60.f, 8000.f);
        for (auto& c : ch) c.reson.set(f0, 0.7f + 14.f * res, sr);
        lastRes = res; lastDelay = delayMs;
    }
    delayS.setTarget(static_cast<float>(delayMs * 0.001 * sr));
    const float resQ = 0.7f + 14.f * res;

    float* chans[2] = { io.l, io.r };
    for (int i = 0; i < io.n; ++i)
    {
        lfoPhase += kTwoPi * 0.37 / sr;
        if (lfoPhase > kTwoPi) lfoPhase -= kTwoPi;
        const float lfo = static_cast<float>(std::sin(lfoPhase));
        const float baseDelay = std::max(1.f, delayS.next());

        float taps[2];
        for (int c = 0; c < 2; ++c)
        {
            const float mod = 1.f + modAmt * 0.25f * (c == 0 ? lfo : -lfo);
            taps[c] = ch[c].delay.read(std::max(1.f, baseDelay * mod));
        }
        for (int c = 0; c < 2; ++c)
        {
            Channel& C = ch[c];
            // stereo feedback: blend own tap with the other channel's tap
            float fbSig = lerp(taps[c], taps[1 - c], stereo * 0.5f);
            fbSig = C.hp.highpass(C.lp.lowpass(fbSig));
            fbSig = C.damp.lowpass(fbSig);
            if (res > 0.f)
            {
                // TPT band-pass peaks at Q; normalise to unity so resonance
                // colours the loop without pushing its gain above 1.
                const float bp = C.reson.process(fbSig).bp / resQ;
                fbSig = lerp(fbSig, bp, res);
            }
            fbSig = C.dc.process(fbSig);
            fbSig = std::tanh(fbSig * amount * 1.2f) / 1.2f;     // bounded loop

            float in = chans[c][i] + fbSig;
            if (extra.crossFeedbackL != nullptr && cross > 0.f)
                in += cross * std::tanh(c == 0 ? extra.crossFeedbackL[i] : extra.crossFeedbackR[i]);

            if (! std::isfinite(in)) { reset(); ++safetyResets; in = 0.f; fbSig = 0.f; }
            C.delay.push(in);
            C.loop = fbSig;
            chans[c][i] = clampv(in, -4.f, 4.f);
        }
    }
}

} // namespace fraktor
