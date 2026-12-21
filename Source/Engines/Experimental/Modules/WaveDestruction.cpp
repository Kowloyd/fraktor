// FRAKTOR — (c) fiftONE3 — WaveDestruction.cpp
#include "WaveDestruction.h"

namespace fraktor
{

namespace
{
    inline float triFold(float x) noexcept          // folds any input into [-1, 1]
    {
        float t = (x + 1.f) * 0.25f;
        t -= std::floor(t);
        return 1.f - 4.f * std::fabs(t - 0.5f);
    }
    inline float sineFold(float x) noexcept { return std::sin(kPiF * 0.5f * x); }
    inline float wrap(float x) noexcept    { return x - 2.f * std::floor((x + 1.f) * 0.5f); }
}

float WaveDestruction::shapeSample(Algo a, float x, const Shape& s) noexcept
{
    const float g = 1.f + 7.f * s.fold;
    switch (a)
    {
        case Algo::Fold:
        {
            const float u = (x + 0.5f * s.sym) * g;
            float y = lerp(triFold(u), sineFold(u), s.shape);
            y = lerp(y, triFold(y * 2.f), 0.5f * s.density);
            return y;
        }
        case Algo::MultiFold:
        {
            const int stages = 1 + static_cast<int>(s.density * 4.f + 0.5f);
            float y = x + 0.5f * s.sym;
            const float sg = 1.f + 3.f * s.fold;
            for (int i = 0; i < stages; ++i)
                y = lerp(sineFold(y * sg), triFold(y * sg), 1.f - s.shape);
            return y;
        }
        case Algo::Wrap:
        {
            const float w = wrap((x + 0.5f * s.sym) * g);
            const float soft = std::tanh(w * (1.f + 3.f * (1.f - s.shape))) / std::tanh(1.f + 3.f * (1.f - s.shape));
            return lerp(w, soft, s.shape);
        }
        case Algo::AsymFold:
        {
            const float tp = clampv(1.f - 0.6f * s.sym, 0.3f, 1.6f);
            const float tn = clampv(1.f + 0.6f * s.sym, 0.3f, 1.6f);
            const float u = x * g;
            const float t = u >= 0.f ? tp : tn;
            const float f = lerp(triFold(u / t), sineFold(u / t), s.shape) * t;
            return f;
        }
        case Algo::Dynamic:
        {
            const float drive = 1.f + 4.f * s.shape + 12.f * s.fold * s.envelope;
            const float sat = std::tanh(x * drive + 0.3f * s.sym);
            const float fold = triFold(x * (1.f + 4.f * s.fold));
            return lerp(sat, fold, clampv(2.f * s.envelope * s.fold, 0.f, 1.f));
        }
        case Algo::Polynomial:
        {
            const float u = clampv(x + 0.3f * s.sym, -1.5f, 1.5f);
            const float a2 = (s.shape - 0.5f) * 1.2f;
            const float a3 = -0.5f * s.density;
            const float a5 = 0.3f * s.fold;
            const float u2 = u * u;
            const float y = u + a2 * u2 + a3 * u2 * u + a5 * u2 * u2 * u;
            return y / (1.f + 0.25f * std::fabs(y));
        }
        case Algo::Chebyshev:
        {
            const float u = std::tanh(x);
            const int K = 2 + static_cast<int>(s.density * 10.f + 0.5f);
            const float decay = 0.05f + 0.9f * s.shape;
            const float evenW = 0.5f * (1.f + s.sym), oddW = 0.5f * (1.f - s.sym);
            float tPrev = 1.f, tCur = u, sum = 0.f, wsum = 0.f, w = 1.f;
            for (int k = 1; k <= K; ++k)
            {
                if (k > 1)
                {
                    const float tNext = 2.f * u * tCur - tPrev;   // T_{k} = 2u T_{k-1} - T_{k-2}
                    tPrev = tCur; tCur = tNext;
                }
                const float parity = (k == 1) ? 1.f : ((k % 2 == 0) ? evenW : oddW) * 2.f;
                sum += w * parity * tCur; wsum += w;
                w *= decay;
            }
            const float harm = sum / std::max(wsum, 1.0e-4f);
            return lerp(u, harm, s.fold);
        }
        default: return x;
    }
}

void WaveDestruction::prepare(double sampleRate, int maxBlock)
{
    baseRate = sampleRate;
    os.prepare(maxBlock);
    for (auto& d : dc) d.prepare(sampleRate, 6.f);
    osLog2 = -1;
    reset();
}

void WaveDestruction::reset() noexcept
{
    os.reset();
    for (auto& e : env) e.reset();
    for (auto& d : dc) d.reset();
    fbState[0] = fbState[1] = 0.f;
}

void WaveDestruction::configure(const ParamSnapshot&, const ProcessContext& ctx) noexcept
{
    const int target = std::min(ctx.oversamplingLog2, ctx.ecoMode ? 1 : 2);
    if (target != osLog2)
    {
        osLog2 = target;
        os.setFactorLog2(osLog2);
        const double r = baseRate * (1 << osLog2);
        for (auto& e : env) { e.prepare(r); e.setTimes(5.f, 80.f); }
        driveS.prepare(r, 0.02);
    }
}

int WaveDestruction::getLatencySamples() const noexcept
{
    return static_cast<int>(std::lround(os.getLatency()));
}

void WaveDestruction::process(StereoView io, const ParamSnapshot& p, const ProcessContext&, const ModuleIO&) noexcept
{
    const auto algo = static_cast<Algo>(clampv(p.i(PID::WaveAlgo), 0, static_cast<int>(Algo::Count) - 1));
    const auto next = static_cast<Algo>((static_cast<int>(algo) + 1) % static_cast<int>(Algo::Count));
    Shape s { p.pct(PID::WaveFold), p.pct(PID::WaveSymmetry), p.pct(PID::WaveShape), p.pct(PID::WaveDensity), 0.f };
    const float bias = p.pct(PID::WaveBias) * 0.8f;
    const float fb = p.pct(PID::WaveFeedback) * 0.9f;
    const float morph = p.pct(PID::WaveMorph);
    driveS.setTarget(dbToGain(p[PID::WaveDrive] * 0.36f));

    StereoView up = os.upsample(io);
    float* ch[2] = { up.l, up.r };
    for (int i = 0; i < up.n; ++i)
    {
        const float drv = driveS.next();
        for (int c = 0; c < 2; ++c)
        {
            const float x = ch[c][i] * drv + bias + fb * fbState[c];
            s.envelope = env[c].process(x);
            float y = shapeSample(algo, x, s);
            if (morph > 0.f) y = lerp(y, shapeSample(next, x, s), morph);
            y = sanitise(y, 4.f);
            fbState[c] = std::tanh(y);
            ch[c][i] = y;
        }
    }
    os.downsample(io);
    for (int i = 0; i < io.n; ++i)
    {
        io.l[i] = dc[0].process(io.l[i]);
        io.r[i] = dc[1].process(io.r[i]);
    }
}

} // namespace fraktor
