// FRAKTOR — (c) fiftONE3 — ClassicEngine.cpp
#include "ClassicEngine.h"

namespace fraktor
{

using classic::Algo;

void ClassicEngine::prepare(int maxBlockSamples)
{
    for (auto& d : dry) d.assign(static_cast<size_t>(maxBlockSamples), 0.f);
}

void ClassicEngine::setSampleRate(double sr) noexcept
{
    sampleRate = sr;
    for (auto& c : ch) { c.st.prepare(sr); c.dc.prepare(sr, 6.f); }
    inputS.prepare(sr, 0.02); driveS.prepare(sr, 0.03); outputS.prepare(sr, 0.02); mixS.prepare(sr, 0.02);
    lastPre = lastPost = 99.f; lastTone = lastPresence = -1.f;
    reset();
}

void ClassicEngine::reset() noexcept
{
    for (auto& c : ch)
    {
        c.st.reset(); c.pre.reset(); c.post.reset(); c.toneLow.reset(); c.toneHigh.reset();
        c.presence.reset(); c.dc.reset();
    }
}

void ClassicEngine::updateFilters(const ParamSnapshot& p) noexcept
{
    const float pre = p[PID::ClassicPreEmph], post = p[PID::ClassicPostEmph];
    const float tone = p[PID::ClassicTone], pres = p[PID::ClassicPresence];
    if (std::fabs(pre - lastPre) > 1.0e-3f)
    {
        for (auto& c : ch) c.pre.set(Biquad::Type::HighShelf, sampleRate, 1500.0, 0.6, pre);
        lastPre = pre;
    }
    if (std::fabs(post - lastPost) > 1.0e-3f)
    {
        for (auto& c : ch) c.post.set(Biquad::Type::HighShelf, sampleRate, 1500.0, 0.6, post);
        lastPost = post;
    }
    if (std::fabs(tone - lastTone) > 1.0e-3f)
    {
        const double tilt = (tone - 50.0) / 50.0 * 6.0;          // +-6 dB tilt around 800 Hz
        for (auto& c : ch)
        {
            c.toneLow.set(Biquad::Type::LowShelf, sampleRate, 800.0, 0.5, -tilt);
            c.toneHigh.set(Biquad::Type::HighShelf, sampleRate, 800.0, 0.5, tilt);
        }
        lastTone = tone;
    }
    if (std::fabs(pres - lastPresence) > 1.0e-3f)
    {
        const double g = (pres - 50.0) / 50.0 * 8.0;              // +-8 dB at 4.5 kHz
        for (auto& c : ch) c.presence.set(Biquad::Type::Peak, sampleRate, 4500.0, 0.8, g);
        lastPresence = pres;
    }
}

void ClassicEngine::process(StereoView io, const ParamSnapshot& p) noexcept
{
    updateFilters(p);
    const int algo = clampv(p.i(PID::ClassicAlgo), 0, static_cast<int>(Algo::Count) - 1);
    if (algo != lastAlgo) { for (auto& c : ch) c.st.reset(); lastAlgo = algo; }

    classic::ShapeParams sp;
    sp.bias = p.pct(PID::ClassicBias);
    sp.symmetry = p.pct(PID::ClassicSymmetry);
    sp.clipping = p.pct(PID::ClassicClipping);
    if (algo == static_cast<int>(Algo::WaveShaper))
        shaper.update(sp.clipping, sp.symmetry, sp.bias);

    inputS.setTarget(dbToGain(p[PID::ClassicInput]));
    driveS.setTarget(dbToGain(p[PID::ClassicDrive] * 0.48f));    // 0..+48 dB
    outputS.setTarget(dbToGain(p[PID::ClassicOutput]));
    mixS.setTarget(p.pct(PID::ClassicMix));

    float* chans[2] = { io.l, io.r };
    const int n = std::min(io.n, static_cast<int>(dry[0].size()));
    for (int c = 0; c < 2; ++c) std::copy(chans[c], chans[c] + n, dry[c].begin());

    float peak = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float inG = inputS.next(), drv = driveS.next(), outG = outputS.next(), mix = mixS.next();
        sp.driveGain = drv;
        for (int c = 0; c < 2; ++c)
        {
            Channel& C = ch[c];
            float x = C.pre.process(chans[c][i] * inG) * drv;
            float y = 0.f;
            switch (static_cast<Algo>(algo))
            {
                case Algo::SoftClip:   y = classic::softClip(C.st, x, sp); break;
                case Algo::HardClip:   y = classic::hardClip(C.st, x, sp); break;
                case Algo::DiodeClip:  y = classic::diodeClip(C.st, x, sp); break;
                case Algo::Transistor: y = classic::transistor(C.st, x, sp); break;
                case Algo::Overdrive:  y = classic::overdrive(C.st, x, sp); break;
                case Algo::Fuzz:       y = classic::fuzz(C.st, x, sp); break;
                case Algo::WaveShaper: y = shaper.process(x); break;
                default: break;
            }
            y = C.dc.process(sanitise(y));
            y = C.presence.process(C.toneHigh.process(C.toneLow.process(C.post.process(y))));
            y *= outG;
            const float o = dry[c][static_cast<size_t>(i)] + (y - dry[c][static_cast<size_t>(i)]) * mix;
            chans[c][i] = o;
            peak = std::max(peak, std::fabs(o));
        }
    }
    outLevel.store(peak, std::memory_order_relaxed);
}

} // namespace fraktor
