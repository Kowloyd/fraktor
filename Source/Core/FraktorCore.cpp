// FRAKTOR — (c) fiftONE3 — FraktorCore.cpp
#include "FraktorCore.h"

namespace fraktor
{

void FraktorCore::prepare(double sampleRate, int)
{
    sr = sampleRate;
    motionDesigner.prepare(sampleRate);
    multiband.prepare(sampleRate, kChunk);
    globalProc.prepare(sampleRate, kChunk);
    lastOut.allocate(kChunk);
    modulated.setDefaults();
    latency = 0;
}

void FraktorCore::reset() noexcept
{
    motionDesigner.reset();
    multiband.reset();
    globalProc.reset();
    lastOut.clear();
}

int FraktorCore::process(float* left, float* right, int n, const ParamSnapshot& base, const ProcessContext& ctx) noexcept
{
    const double beatsPerSample = ctx.bpm / 60.0 / sr;
    for (int offset = 0; offset < n; offset += kChunk)
    {
        const int len = std::min(kChunk, n - offset);
        ProcessContext c = ctx;
        c.ppq = ctx.ppq + offset * beatsPerSample;
        c.samplePos = ctx.samplePos + offset;
        c.transportJustStarted = ctx.transportJustStarted && offset == 0;

        motionDesigner.process(len, c, base);
        modMatrix.apply(base, motionDesigner.valuesPtr(), modulated);

        latency = multiband.configure(modulated, c);
        StereoView v { left + offset, right + offset, len };
        globalProc.processInput(v, modulated);

        const ModuleIO extra { lastOut.left(), lastOut.right() };
        multiband.process(v, modulated, c, extra);
        globalProc.processOutput(v, modulated, latency);

        std::copy(v.l, v.l + len, lastOut.left());
        std::copy(v.r, v.r + len, lastOut.right());
    }
    return latency;
}

} // namespace fraktor
