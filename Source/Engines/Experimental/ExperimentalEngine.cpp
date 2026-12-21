// FRAKTOR — (c) fiftONE3 — ExperimentalEngine.cpp
#include "ExperimentalEngine.h"

#include "Modules/WaveDestruction.h"
#include "Modules/FrequencyDestruction.h"
#include "Modules/GranularDestruction.h"
#include "Modules/DigitalDestruction.h"
#include "Modules/SpectralDestruction.h"
#include "Modules/DynamicDestruction.h"
#include "Modules/FeedbackDestruction.h"
#include "Modules/TemporalDestruction.h"
#include "Modules/StereoDestruction.h"
#include "Modules/ChaosModulator.h"

namespace fraktor
{

static const ModuleInfo kModuleInfo[kNumModules] = {
    { "Wave",      PID::WaveOn,  PID::WaveMix,  PID::WaveOutput },
    { "Frequency", PID::FreqOn,  PID::FreqMix,  PID::FreqOutput },
    { "Granular",  PID::GranOn,  PID::GranMix,  PID::GranOutput },
    { "Digital",   PID::DigiOn,  PID::DigiMix,  PID::DigiOutput },
    { "Spectral",  PID::SpecOn,  PID::SpecMix,  PID::SpecOutput },
    { "Dynamic",   PID::DynOn,   PID::DynMix,   PID::DynOutput },
    { "Feedback",  PID::FbOn,    PID::FbMix,    PID::FbOutput },
    { "Temporal",  PID::TempOn,  PID::TempMix,  PID::TempOutput },
    { "Stereo",    PID::StOn,    PID::StMix,    PID::StOutput },
    { "Chaos",     PID::ChaosOn, PID::ChaosMix, PID::ChaosOutput },
};

const ModuleInfo& moduleInfo(ModuleId id) noexcept { return kModuleInfo[static_cast<int>(id)]; }

static constexpr int kMaxModuleLatency = SpectralDestruction::kMaxSize + 128;

ExperimentalEngine::ExperimentalEngine()
{
    modules[0] = std::make_unique<WaveDestruction>();
    modules[1] = std::make_unique<FrequencyDestruction>();
    modules[2] = std::make_unique<GranularDestruction>();
    modules[3] = std::make_unique<DigitalDestruction>();
    modules[4] = std::make_unique<SpectralDestruction>();
    modules[5] = std::make_unique<DynamicDestruction>();
    modules[6] = std::make_unique<FeedbackDestruction>();
    modules[7] = std::make_unique<TemporalDestruction>();
    modules[8] = std::make_unique<StereoDestruction>();
    modules[9] = std::make_unique<ChaosModulator>();
    for (int i = 0; i < kNumModules; ++i) order[static_cast<size_t>(i)] = i;
}

ExperimentalEngine::~ExperimentalEngine() = default;

void ExperimentalEngine::prepare(double sampleRate, int maxBlock)
{
    sr = sampleRate;
    for (int m = 0; m < kNumModules; ++m)
    {
        modules[static_cast<size_t>(m)]->prepare(sampleRate, maxBlock);
        Slot& s = slots[static_cast<size_t>(m)];
        s.ramp.prepare(sr, 0.02); s.mix.prepare(sr, 0.02); s.out.prepare(sr, 0.02);
        s.ramp.setImmediate(0.f);
        for (int c = 0; c < 2; ++c)
        {
            s.dryDelay[c].prepare(kMaxModuleLatency);
            s.dry[c].assign(static_cast<size_t>(maxBlock), 0.f);
        }
        s.needsReset = true;
    }
    inS.prepare(sr, 0.02); driveS.prepare(sr, 0.02); outS.prepare(sr, 0.02); mixS.prepare(sr, 0.02);
    for (int c = 0; c < 2; ++c)
    {
        engineDry[c].prepare(kMaxModuleLatency * 6);
        engineDryBuf[c].assign(static_cast<size_t>(maxBlock), 0.f);
    }
    latency = 0;
}

void ExperimentalEngine::reset() noexcept
{
    for (int m = 0; m < kNumModules; ++m)
    {
        modules[static_cast<size_t>(m)]->reset();
        Slot& s = slots[static_cast<size_t>(m)];
        for (auto& d : s.dryDelay) d.reset();
        s.ramp.setImmediate(0.f);
        s.needsReset = true;
    }
    for (auto& d : engineDry) d.reset();
}

void ExperimentalEngine::setOrder(const std::array<int, kNumModules>& o) noexcept
{
    // validate: must be a permutation, otherwise keep the previous order
    bool seen[kNumModules] {};
    for (int v : o)
    {
        if (v < 0 || v >= kNumModules || seen[v]) return;
        seen[v] = true;
    }
    order = o;
}

int ExperimentalEngine::configure(const ParamSnapshot& p, const ProcessContext& ctx) noexcept
{
    int active = 0, total = 0;
    uint32_t act = 0, lim = 0;
    for (int k = 0; k < kNumModules; ++k)
    {
        const int m = order[static_cast<size_t>(k)];
        Slot& s = slots[static_cast<size_t>(m)];
        const bool on = p.b(moduleInfo(static_cast<ModuleId>(m)).onParam);
        s.allowed = on && active < kMaxActiveModules;
        if (on && ! s.allowed) lim |= 1u << m;
        if (s.allowed) { ++active; act |= 1u << m; }
        if (s.allowed || s.ramp.getCurrent() > 0.f)
        {
            modules[static_cast<size_t>(m)]->configure(p, ctx);
            s.latency = s.allowed ? modules[static_cast<size_t>(m)]->getLatencySamples() : 0;
        }
        else s.latency = 0;
        total += s.latency;
    }
    activeBits.store(act, std::memory_order_relaxed);
    limitedBits.store(lim, std::memory_order_relaxed);
    latency = total;
    return latency;
}

void ExperimentalEngine::process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO& extra) noexcept
{
    const int n = std::min(io.n, static_cast<int>(engineDryBuf[0].size()));
    // engine dry path, delayed by the chain latency (phase-aligned engine Mix)
    for (int i = 0; i < n; ++i)
    {
        engineDry[0].push(io.l[i]); engineDry[1].push(io.r[i]);
        engineDryBuf[0][static_cast<size_t>(i)] = engineDry[0].readInt(latency);
        engineDryBuf[1][static_cast<size_t>(i)] = engineDry[1].readInt(latency);
    }

    inS.setTarget(dbToGain(p[PID::ExpInput]));
    driveS.setTarget(dbToGain(p[PID::ExpDrive] * 0.24f));          // 0..+24 dB into the chain
    for (int i = 0; i < n; ++i)
    {
        const float g = inS.next() * driveS.next();
        io.l[i] *= g; io.r[i] *= g;
    }

    for (int k = 0; k < kNumModules; ++k)
    {
        const int m = order[static_cast<size_t>(k)];
        Slot& s = slots[static_cast<size_t>(m)];
        s.ramp.setTarget(s.allowed ? 1.f : 0.f);
        if (! s.allowed && ! s.ramp.isSmoothing() && s.ramp.getCurrent() <= 0.f)
        {
            s.needsReset = true;                       // fully off: no CPU
            continue;
        }
        ExperimentalModule& mod = *modules[static_cast<size_t>(m)];
        if (s.needsReset)
        {
            mod.reset();
            for (auto& d : s.dryDelay) d.reset();
            s.needsReset = false;
        }
        const ModuleInfo& info = moduleInfo(static_cast<ModuleId>(m));
        s.mix.setTarget(p.pct(info.mixParam));
        s.out.setTarget(dbToGain(p[info.outParam]));
        const int lat = modules[static_cast<size_t>(m)]->getLatencySamples();

        for (int i = 0; i < n; ++i)
        {
            s.dry[0][static_cast<size_t>(i)] = io.l[i];
            s.dry[1][static_cast<size_t>(i)] = io.r[i];
        }
        StereoView v { io.l, io.r, n };
        mod.process(v, p, ctx, extra);

        for (int i = 0; i < n; ++i)
        {
            const float ramp = s.ramp.next(), mix = s.mix.next(), outG = s.out.next();
            float* ch[2] = { io.l, io.r };
            for (int c = 0; c < 2; ++c)
            {
                const float now = s.dry[c][static_cast<size_t>(i)];
                s.dryDelay[c].push(now);
                const float delayed = lat > 0 ? s.dryDelay[c].readInt(lat) : now;
                const float processed = delayed + (sanitise(ch[c][i]) * outG - delayed) * mix;
                ch[c][i] = now + (processed - now) * ramp;
            }
        }
    }

    outS.setTarget(dbToGain(p[PID::ExpOutput]));
    mixS.setTarget(p.pct(PID::ExpMix));
    float peak = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float og = outS.next(), mix = mixS.next();
        const float dl = engineDryBuf[0][static_cast<size_t>(i)], dr = engineDryBuf[1][static_cast<size_t>(i)];
        io.l[i] = dl + (io.l[i] * og - dl) * mix;
        io.r[i] = dr + (io.r[i] * og - dr) * mix;
        peak = std::max(peak, std::max(std::fabs(io.l[i]), std::fabs(io.r[i])));
    }
    outLevel.store(peak, std::memory_order_relaxed);
}

} // namespace fraktor
