// FRAKTOR — (c) fiftONE3 — TestModules.cpp
#include "TestHelpers.h"
#include "Engines/Experimental/ExperimentalEngine.h"
#include "Engines/Experimental/Modules/SpectralDestruction.h"
#include "Engines/Experimental/Modules/FeedbackDestruction.h"
#include "Engines/Experimental/Modules/GranularDestruction.h"
#include "Engines/Experimental/Modules/ChaosModulator.h"

using namespace fraktor;
using namespace fth;

TEST(Spectral_NeutralIsTransparentWithReportedLatency)
{
    for (int sizeChoice = 0; sizeChoice <= 4; ++sizeChoice)
    {
        SpectralDestruction s; s.prepare(48000.0, 64);
        auto p = defaults();
        p.at(PID::SpecFftSize) = static_cast<float>(sizeChoice);
        ProcessContext ctx;
        s.configure(p, ctx);
        const int lat = s.getLatencySamples();
        auto L = sine(24000, 997.0, 48000.0, 0.5f), R = L;
        const auto in = L;
        runBlocks(L, R, 64, [&](StereoView v) { s.process(v, p, ctx, {}); });
        double err = 0.0;
        for (size_t i = static_cast<size_t>(lat) * 3; i < L.size(); ++i)
            err = std::max(err, double(std::fabs(L[i] - in[i - static_cast<size_t>(lat)])));
        CHECK(err < 2.0e-3);
    }
}

TEST(Feedback_MaxSettingsStayBounded)
{
    FeedbackDestruction f; f.prepare(48000.0, 64);
    auto p = defaults();
    p.at(PID::FbAmount) = 100.f; p.at(PID::FbResonance) = 100.f; p.at(PID::FbStereo) = 100.f;
    p.at(PID::FbModulation) = 100.f; p.at(PID::FbDelay) = 0.1f; p.at(PID::FbDamping) = 0.f;
    std::vector<float> L(48000 * 5, 0.f), R(L.size(), 0.f);
    L[0] = R[0] = 1.f;                       // impulse, then 5 s of silence
    ProcessContext ctx;
    runBlocks(L, R, 64, [&](StereoView v) { f.process(v, p, ctx, {}); });
    CHECK(allFinite(L, 4.01f));
    CHECK(f.resetCount() == 0);
}

TEST(Granular_BufferSafetyAtExtremePitch)
{
    GranularDestruction g; g.prepare(44100.0, 64);
    auto p = defaults();
    p.at(PID::GranDensity) = 100.f; p.at(PID::GranSize) = 500.f; p.at(PID::GranPitchRand) = 100.f;
    p.at(PID::GranScatter) = 100.f; p.at(PID::GranReverse) = 50.f; p.at(PID::GranFeedback) = 100.f;
    p.at(PID::GranPosRand) = 100.f; p.at(PID::GranPosition) = 100.f;
    auto L = sine(44100 * 6, 220.0, 44100.0), R = L;
    ProcessContext ctx;
    runBlocks(L, R, 64, [&](StereoView v) { g.process(v, p, ctx, {}); });
    CHECK(allFinite(L, 4.01f));
    CHECK(g.activeGrainCount() <= GranularDestruction::kMaxGrains);
    p.at(PID::GranFreeze) = 1.f;
    runBlocks(L, R, 64, [&](StereoView v) { g.process(v, p, ctx, {}); });
    CHECK(allFinite(L, 4.01f));
}

TEST(Chaos_SeedIsDeterministic)
{
    for (int t = 0; t < static_cast<int>(ChaosModulator::Type::Count); ++t)
    {
        ChaosModulator a, b; a.prepare(48000.0, 64); b.prepare(48000.0, 64);
        a.reseed(42); b.reseed(42);
        bool same = true;
        for (int i = 0; i < 2000; ++i)
            same &= a.step(static_cast<ChaosModulator::Type>(t), 5.f, 0.7f, 1.f, 0.3f, 1500.0)
                 == b.step(static_cast<ChaosModulator::Type>(t), 5.f, 0.7f, 1.f, 0.3f, 1500.0);
        CHECK(same);
    }
}

TEST(Experimental_AllModulesExtremeAndLimitOfSix)
{
    ExperimentalEngine e; e.prepare(48000.0, 64);
    auto p = defaults();
    for (int m = 0; m < kNumModules; ++m) p.at(moduleInfo(static_cast<ModuleId>(m)).onParam) = 1.f;
    // push every float parameter of the modules to its maximum
    for (int i = 0; i < kNumParams; ++i)
    {
        const ParamSpec& s = allSpecs()[i];
        const std::string id = s.id;
        const bool moduleParam = id.rfind("wave_", 0) == 0 || id.rfind("freq_", 0) == 0 || id.rfind("gran_", 0) == 0
            || id.rfind("digi_", 0) == 0 || id.rfind("spec_", 0) == 0 || id.rfind("dyn_", 0) == 0 || id.rfind("fb_", 0) == 0
            || id.rfind("temp_", 0) == 0 || id.rfind("st_", 0) == 0 || id.rfind("chaos_", 0) == 0;
        if (moduleParam && s.kind == ParamKind::F && id.find("_output") == std::string::npos) p.v[static_cast<size_t>(i)] = s.max;
    }
    ProcessContext ctx; ctx.hasTempo = true; ctx.isPlaying = true;
    e.configure(p, ctx);
    int active = 0;
    for (int m = 0; m < kNumModules; ++m) active += (e.activeMask() >> m) & 1u;
    CHECK(active == kMaxActiveModules);
    CHECK(e.limitedMask() != 0u);

    auto L = sine(48000 * 2, 150.0, 48000.0, 0.7f), R = L;
    runBlocks(L, R, 64, [&](StereoView v) { e.configure(p, ctx); e.process(v, p, ctx, {}); ctx.ppq += v.n * 2.0 / 48000.0; });
    CHECK(allFinite(L, 50.f));
}
