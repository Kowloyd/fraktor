// FRAKTOR — (c) fiftONE3 — MultibandProcessor.cpp
#include "MultibandProcessor.h"

namespace fraktor
{

void MultibandProcessor::prepare(double sampleRate, int maxBlock)
{
    sr = sampleRate;
    full.prepare(sampleRate, maxBlock);
    for (auto& b : bands) b.prepare(sampleRate, maxBlock);
    for (int b = 0; b < 3; ++b)
    {
        bandBuf[b].allocate(maxBlock);
        dryBand[b].allocate(maxBlock);
        for (int c = 0; c < 2; ++c) { bandAlign[b][c].prepare(32768); bandDry[b][c].prepare(32768); }
        bandGain[b].prepare(sr, 0.015); bandGain[b].setImmediate(1.f);
        bandMix[b].prepare(sr, 0.02);
    }
    fullBuf.allocate(maxBlock);
    mbRamp.prepare(sr, 0.025);
    mbRamp.setImmediate(0.f);
    lastF1 = lastF2 = -1.f;
}

void MultibandProcessor::reset() noexcept
{
    full.reset();
    for (auto& b : bands) b.reset();
    for (int c = 0; c < 2; ++c) { xLow[c].reset(); xHigh[c].reset(); apLowAtHigh[c].reset(); }
    for (auto& a : bandAlign) for (auto& d : a) d.reset();
    for (auto& a : bandDry) for (auto& d : a) d.reset();
}

void MultibandProcessor::setModuleOrder(const std::array<int, kNumModules>& order) noexcept
{
    full.setModuleOrder(order);
    for (auto& b : bands) b.setModuleOrder(order);
}

void MultibandProcessor::updateCrossovers(const ParamSnapshot& p) noexcept
{
    float f1 = p[PID::MbXLow], f2 = p[PID::MbXHigh];
    f2 = std::max(f2, f1 * 1.5f);                         // keep the bands ordered
    if (std::fabs(f1 - lastF1) > 0.5f || std::fabs(f2 - lastF2) > 0.5f)
    {
        for (int c = 0; c < 2; ++c)
        {
            xLow[c].set(sr, f1);
            xHigh[c].set(sr, f2);
            apLowAtHigh[c].set(sr, f2);
        }
        lastF1 = f1; lastF2 = f2;
    }
}

int MultibandProcessor::configure(const ParamSnapshot& p, const ProcessContext& ctx) noexcept
{
    const bool mbOn = p.b(PID::MbOn);
    mbRamp.setTarget(mbOn ? 1.f : 0.f);
    runBands = mbOn || mbRamp.isSmoothing() || mbRamp.getCurrent() > 0.f;
    runFull  = ! mbOn || mbRamp.isSmoothing() || mbRamp.getCurrent() < 1.f;

    fullLatency = full.configure(p, ctx, EngineSelect::FullChain);
    bandsLatency = 0;
    for (int b = 0; b < 3; ++b)
    {
        const bool bypass = p.b(bandParam(b, PID::BandLowBypass));
        const auto sel = bypass ? EngineSelect::Clean
                                : static_cast<EngineSelect>(clampv(p.i(bandParam(b, PID::BandLowEngine)), 0, 4));
        bandLatency[static_cast<size_t>(b)] = bands[static_cast<size_t>(b)].configure(p, ctx, sel);
        bandsLatency = std::max(bandsLatency, bandLatency[static_cast<size_t>(b)]);
    }
    latency = mbOn ? bandsLatency : fullLatency;
    return latency;
}

void MultibandProcessor::process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept
{
    const int n = std::min(io.n, fullBuf.size());
    if (runFull)
    {
        fullBuf.copyFrom({ io.l, io.r, n });
        full.process(fullBuf.view(n), p, ctx, extra, EngineSelect::FullChain);
    }
    if (! runBands)
    {
        std::copy(fullBuf.left(), fullBuf.left() + n, io.l);
        std::copy(fullBuf.right(), fullBuf.right() + n, io.r);
        return;
    }

    updateCrossovers(p);
    // ---- split
    float* in[2] = { io.l, io.r };
    for (int c = 0; c < 2; ++c)
    {
        float* lo = c == 0 ? bandBuf[0].left() : bandBuf[0].right();
        float* mi = c == 0 ? bandBuf[1].left() : bandBuf[1].right();
        float* hi = c == 0 ? bandBuf[2].left() : bandBuf[2].right();
        for (int i = 0; i < n; ++i)
        {
            const float x = in[c][i];
            const float low = xLow[c].low(x);
            const float rest = xLow[c].high(x);
            mi[i] = xHigh[c].low(rest);
            hi[i] = xHigh[c].high(rest);
            lo[i] = apLowAtHigh[c].low(low) + apLowAtHigh[c].high(low);   // LR4 allpass @ f2
        }
    }

    bool anySolo = false;
    for (int b = 0; b < 3; ++b) anySolo |= p.b(bandParam(b, PID::BandLowSolo));

    // ---- per band
    std::fill(io.l, io.l + n, 0.f);
    std::fill(io.r, io.r + n, 0.f);
    for (int b = 0; b < 3; ++b)
    {
        const bool on = p.b(bandParam(b, PID::BandLowOn));
        const bool audible = on && (! anySolo || p.b(bandParam(b, PID::BandLowSolo)));
        bandGain[b].setTarget(audible ? 1.f : 0.f);
        bandMix[b].setTarget(p.pct(bandParam(b, PID::BandLowMix)));
        const bool bypass = p.b(bandParam(b, PID::BandLowBypass));
        const auto sel = bypass ? EngineSelect::Clean
                                : static_cast<EngineSelect>(clampv(p.i(bandParam(b, PID::BandLowEngine)), 0, 4));
        const float drive = dbToGain(p[bandParam(b, PID::BandLowDrive)]);
        const float outG = dbToGain(p[bandParam(b, PID::BandLowOutput)]);
        const int lat = bandLatency[static_cast<size_t>(b)];

        StereoBuffer& B = bandBuf[b];
        StereoBuffer& D = dryBand[b];
        for (int i = 0; i < n; ++i)
        {
            bandDry[b][0].push(B.left()[i]); bandDry[b][1].push(B.right()[i]);
            D.left()[i] = bandDry[b][0].readInt(lat);
            D.right()[i] = bandDry[b][1].readInt(lat);
            B.left()[i] *= drive; B.right()[i] *= drive;
        }
        bands[static_cast<size_t>(b)].process(B.view(n), p, ctx, extra, sel);

        const int align = bandsLatency - lat;
        for (int i = 0; i < n; ++i)
        {
            const float mix = bandMix[b].next(), g = bandGain[b].next();
            const float l = D.left()[i] + (B.left()[i] * outG - D.left()[i]) * mix;
            const float r = D.right()[i] + (B.right()[i] * outG - D.right()[i]) * mix;
            bandAlign[b][0].push(l * g); bandAlign[b][1].push(r * g);
        }
        for (int i = 0; i < n; ++i)
        {
            io.l[i] += bandAlign[b][0].readInt(align + (n - 1 - i));
            io.r[i] += bandAlign[b][1].readInt(align + (n - 1 - i));
        }
    }

    // ---- crossfade full-band <-> multiband
    if (runFull)
        for (int i = 0; i < n; ++i)
        {
            const float r = mbRamp.next();
            io.l[i] = fullBuf.left()[i] + (io.l[i] - fullBuf.left()[i]) * r;
            io.r[i] = fullBuf.right()[i] + (io.r[i] - fullBuf.right()[i]) * r;
        }
}

} // namespace fraktor
