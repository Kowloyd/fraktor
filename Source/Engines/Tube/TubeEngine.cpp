// FRAKTOR — (c) fiftONE3 — TubeEngine.cpp
#include "TubeEngine.h"

namespace fraktor
{

using tube::Model;

void TubeEngine::prepare(int maxBlockSamples)
{
    for (auto& d : dry) d.assign(static_cast<size_t>(maxBlockSamples), 0.f);
}

void TubeEngine::setSampleRate(double sr) noexcept
{
    sampleRate = sr;
    for (auto& c : ch)
    {
        c.model.prepare(sr);
        c.split.setCutoff(250.f, sr);
        c.dc.prepare(sr, 6.f);
    }
    sagAtk = static_cast<float>(1.0 - std::exp(-1.0 / (0.004 * sr)));
    sagRel = static_cast<float>(1.0 - std::exp(-1.0 / (0.180 * sr)));
    inputS.prepare(sr, 0.02); driveS.prepare(sr, 0.03); outputS.prepare(sr, 0.02); mixS.prepare(sr, 0.02);
    lastLow = lastHigh = lastWarm = -1.f;
    reset();
}

void TubeEngine::reset() noexcept
{
    for (auto& c : ch)
    {
        c.model.reset(); c.split.reset(); c.deLow.reset(); c.deHigh.reset();
        c.warmLow.reset(); c.warmHigh.reset(); c.dc.reset(); c.sag = 0.f;
    }
}

void TubeEngine::updateFilters(const ParamSnapshot& p) noexcept
{
    const float lo = p[PID::TubeLowSat], hi = p[PID::TubeHighSat], warm = p[PID::TubeWarmth];
    if (std::fabs(lo - lastLow) > 1.0e-3f || std::fabs(hi - lastHigh) > 1.0e-3f)
    {
        const double loDb = (lo - 50.0) / 50.0 * 9.0, hiDb = (hi - 50.0) / 50.0 * 9.0;
        for (auto& c : ch)
        {
            c.deLow.set(Biquad::Type::LowShelf, sampleRate, 250.0, 0.6, -loDb);
            c.deHigh.set(Biquad::Type::HighShelf, sampleRate, 250.0, 0.6, -hiDb);
        }
        lastLow = lo; lastHigh = hi;
    }
    if (std::fabs(warm - lastWarm) > 1.0e-3f)
    {
        const double w = (warm - 50.0) / 50.0;
        for (auto& c : ch)
        {
            c.warmLow.set(Biquad::Type::LowShelf, sampleRate, 180.0, 0.7, 4.0 * w);
            c.warmHigh.set(Biquad::Type::HighShelf, sampleRate, 6500.0, 0.7, -5.0 * w);
        }
        lastWarm = warm;
    }
}

void TubeEngine::process(StereoView io, const ParamSnapshot& p) noexcept
{
    updateFilters(p);
    const int model = clampv(p.i(PID::TubeAlgo), 0, static_cast<int>(Model::Count) - 1);
    if (model != lastModel) { for (auto& c : ch) c.model.reset(); lastModel = model; }

    tube::ModelParams mp;
    mp.bias = p.pct(PID::TubeBias);
    mp.harmonics = p.pct(PID::TubeHarmonics);
    mp.drive = p.pct(PID::TubeDrive);
    const float sagAmt = p.pct(PID::TubeSag);
    const float loGain = dbToGain((p[PID::TubeLowSat] - 50.f) / 50.f * 9.f);
    const float hiGain = dbToGain((p[PID::TubeHighSat] - 50.f) / 50.f * 9.f);

    inputS.setTarget(dbToGain(p[PID::TubeInput]));
    driveS.setTarget(dbToGain(p[PID::TubeDrive] * 0.36f));        // 0..+36 dB
    outputS.setTarget(dbToGain(p[PID::TubeOutput]));
    mixS.setTarget(p.pct(PID::TubeMix));

    float* chans[2] = { io.l, io.r };
    const int n = std::min(io.n, static_cast<int>(dry[0].size()));
    for (int c = 0; c < 2; ++c) std::copy(chans[c], chans[c] + n, dry[c].begin());

    float peak = 0.f, grMax = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float inG = inputS.next(), drv = driveS.next(), outG = outputS.next(), mix = mixS.next();
        for (int c = 0; c < 2; ++c)
        {
            Channel& C = ch[c];
            const float x = chans[c][i] * inG;
            const float low = C.split.lowpass(x);
            const float emph = low * loGain + (x - low) * hiGain;

            // power-supply sag: recent output level steals headroom
            const float headroom = 1.f / (1.f + 3.f * sagAmt * C.sag);
            const float xd = emph * drv * headroom;

            float y = 0.f, gr = 0.f;
            switch (static_cast<Model>(model))
            {
                case Model::Triode:          y = tube::triode(C.model, xd, mp); break;
                case Model::Pentode:         y = tube::pentode(C.model, xd, mp); break;
                case Model::Transformer:     y = tube::transformer(C.model, xd, mp); break;
                case Model::TubeCompression: y = tube::tubeCompressor(C.model, xd, mp, gr); break;
                default: break;
            }
            y = sanitise(y);
            const float ay = std::fabs(y);
            C.sag += (ay - C.sag) * (ay > C.sag ? sagAtk : sagRel);
            // sag also compresses the output a little (supply droop)
            y *= (1.f - 0.25f * sagAmt * std::min(C.sag, 1.f));
            // gain staging: bring the driven level back near unity
            y /= std::max(1.f, std::sqrt(drv));

            y = C.deHigh.process(C.deLow.process(y));
            y = C.warmHigh.process(C.warmLow.process(y));
            y = C.dc.process(y) * outG;
            const float d = dry[c][static_cast<size_t>(i)];
            const float o = d + (y - d) * mix;
            chans[c][i] = o;
            peak = std::max(peak, std::fabs(o));
            grMax = std::max(grMax, gr);
        }
    }
    outLevel.store(peak, std::memory_order_relaxed);
    grLevel.store(grMax, std::memory_order_relaxed);
}

} // namespace fraktor
