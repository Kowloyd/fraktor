// FRAKTOR — (c) fiftONE3 — DynamicDestruction.cpp
#include "DynamicDestruction.h"
#include "DigitalDestruction.h"

namespace fraktor
{

void DynamicDestruction::prepare(double sampleRate, int)
{
    sr = sampleRate;
    env.prepare(sr); fastEnv.prepare(sr); slowEnv.prepare(sr);
    fastEnv.setTimes(0.5f, 20.f);
    slowEnv.setTimes(30.f, 120.f);
    for (auto& d : dc) d.prepare(sr, 8.f);
    reset();
}

void DynamicDestruction::reset() noexcept
{
    env.reset(); fastEnv.reset(); slowEnv.reset();
    for (auto& d : dc) d.reset();
    lastA = lastR = -1.f;
}

void DynamicDestruction::process(StereoView io, const ParamSnapshot& p, const ProcessContext&, const ModuleIO&) noexcept
{
    const float a = p[PID::DynAttack], r = p[PID::DynRelease];
    if (a != lastA || r != lastR) { env.setTimes(a, r); lastA = a; lastR = r; }

    const auto mode = static_cast<Mode>(clampv(p.i(PID::DynMode), 0, static_cast<int>(Mode::Count) - 1));
    const float sens = dbToGain((p[PID::DynSensitivity] - 50.f) * 0.48f);   // +-24 dB detector gain
    const float thrDb = p[PID::DynThreshold];
    const float driveMod = p.pct(PID::DynDriveMod);
    const float transAmt = p.pct(PID::DynTransient);

    float modOut = 0.f;
    for (int i = 0; i < io.n; ++i)
    {
        const float det = 0.5f * (std::fabs(io.l[i]) + std::fabs(io.r[i])) * sens;
        const float e = env.process(det);
        const float tr = std::max(0.f, fastEnv.process(det) - slowEnv.process(det)) * 4.f;
        const float over = clampv((gainToDb(e + 1.0e-9f) - thrDb) / 24.f, 0.f, 1.f);
        const float mod = clampv(over * driveMod + clampv(tr, 0.f, 1.f) * transAmt, -1.f, 1.f);
        modOut = mod;

        float* chans[2] = { io.l, io.r };
        for (int c = 0; c < 2; ++c)
        {
            const float x = chans[c][i];
            float y = x;
            switch (mode)
            {
                case Mode::Drive:
                {
                    const float g = dbToGain(mod * 24.f + 6.f);
                    y = std::tanh(x * g) / std::sqrt(g);
                    break;
                }
                case Mode::Bias:
                {
                    const float b = mod * 0.8f;
                    y = std::tanh(x * 2.f + b) - std::tanh(b);
                    break;
                }
                case Mode::Fold:
                {
                    const float u = x * (1.f + std::fabs(mod) * 5.f);
                    float t = (u + 1.f) * 0.25f; t -= std::floor(t);
                    y = 1.f - 4.f * std::fabs(t - 0.5f);
                    y = lerp(x, y, clampv(std::fabs(mod) * 2.f, 0.f, 1.f));
                    break;
                }
                case Mode::Bits:
                {
                    const float bits = 16.f - std::fabs(mod) * 14.f;
                    y = DigitalDestruction::quantise(clampv(x, -1.f, 1.f), bits, 0.f);
                    break;
                }
                default: break;
            }
            chans[c][i] = dc[c].process(sanitise(y, 4.f));
        }
    }
    lastMod.store(modOut, std::memory_order_relaxed);
}

} // namespace fraktor
