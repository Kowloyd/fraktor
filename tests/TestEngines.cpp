// FRAKTOR — (c) fiftONE3 — TestEngines.cpp
#include "TestHelpers.h"
#include "Engines/Classic/ClassicEngine.h"
#include "Engines/Tube/TubeEngine.h"
#include "Global/GlobalProcessor.h"
#include "Core/FraktorCore.h"

using namespace fraktor;
using namespace fth;

TEST(Classic_AllAlgorithmsFiniteAndDistinct)
{
    const double sr = 96000.0;
    std::vector<std::vector<float>> outs;
    for (int a = 0; a < static_cast<int>(classic::Algo::Count); ++a)
    {
        ClassicEngine e; e.prepare(512); e.setSampleRate(sr);
        auto p = defaults();
        p.at(PID::ClassicAlgo) = static_cast<float>(a);
        p.at(PID::ClassicDrive) = 60.f;
        auto L = sine(9600, 220.0, sr, 0.8f), R = L;
        runBlocks(L, R, 512, [&](StereoView v) { e.process(v, p); });
        CHECK(allFinite(L, 8.f));
        CHECK(rms(L, 4800) > 0.01f);
        outs.push_back(L);
    }
    // no two algorithms may produce (nearly) the same waveform
    for (size_t i = 0; i < outs.size(); ++i)
        for (size_t j = i + 1; j < outs.size(); ++j)
        {
            double d = 0.0;
            for (size_t k = 4800; k < outs[i].size(); ++k) d += std::fabs(outs[i][k] - outs[j][k]);
            CHECK(d / (outs[i].size() - 4800) > 1.0e-3);
        }
}

TEST(Classic_ExtremeSettingsStayBounded)
{
    ClassicEngine e; e.prepare(256); e.setSampleRate(44100.0);
    auto p = defaults();
    p.at(PID::ClassicDrive) = 100.f; p.at(PID::ClassicBias) = 100.f; p.at(PID::ClassicSymmetry) = -100.f;
    p.at(PID::ClassicClipping) = 100.f; p.at(PID::ClassicPreEmph) = 12.f; p.at(PID::ClassicPostEmph) = 12.f;
    for (int a = 0; a < static_cast<int>(classic::Algo::Count); ++a)
    {
        p.at(PID::ClassicAlgo) = static_cast<float>(a);
        auto L = sine(4410, 50.0, 44100.0, 1.f), R = L;
        runBlocks(L, R, 256, [&](StereoView v) { e.process(v, p); });
        CHECK(allFinite(L, 64.f));
    }
}

TEST(Tube_AllModelsFinite)
{
    for (int m = 0; m < static_cast<int>(tube::Model::Count); ++m)
    {
        TubeEngine e; e.prepare(512); e.setSampleRate(96000.0);
        auto p = defaults();
        p.at(PID::TubeAlgo) = static_cast<float>(m);
        p.at(PID::TubeDrive) = 80.f; p.at(PID::TubeSag) = 100.f;
        auto L = sine(9600, 110.0, 96000.0, 0.9f), R = L;
        runBlocks(L, R, 512, [&](StereoView v) { e.process(v, p); });
        CHECK(allFinite(L, 16.f));
        CHECK(rms(L, 4800) > 0.005f);
    }
}

TEST(Global_CeilingIsNeverExceeded)
{
    GlobalProcessor g; g.prepare(48000.0, 64);
    auto p = defaults();
    p.at(PID::GlobalCeiling) = -6.f;
    p.at(PID::GlobalOutput) = 24.f;
    auto L = sine(4800, 1000.0, 48000.0, 1.f), R = L;
    runBlocks(L, R, 64, [&](StereoView v) { g.processInput(v, p); g.processOutput(v, p, 0); });
    float mx = 0.f; for (float x : L) mx = std::max(mx, std::fabs(x));
    CHECK(mx <= dbToGain(-6.f) + 1.0e-5f);
}

TEST(Core_DefaultStateIsStableAtAllBlockSizes)
{
    for (int block : { 1, 17, 64, 480, 2048 })
    {
        FraktorCore core; core.prepare(48000.0, block);
        auto p = defaults();
        ProcessContext ctx; ctx.sampleRate = 48000.0;
        auto L = sine(24000, 440.0, 48000.0, 0.5f), R = L;
        runBlocks(L, R, block, [&](StereoView v) { core.process(v.l, v.r, v.n, p, ctx); ctx.samplePos += v.n; });
        CHECK(allFinite(L, 2.f));
        CHECK(rms(L, 12000) > 0.01f);
    }
}

TEST(Core_BypassReturnsLatencyAlignedDry)
{
    FraktorCore core; core.prepare(48000.0, 256);
    auto p = defaults();
    p.at(PID::GlobalBypass) = 1.f;
    ProcessContext ctx;
    auto L = sine(48000, 330.0, 48000.0, 0.5f), R = L;
    const auto dry = L;
    int lat = 0;
    runBlocks(L, R, 256, [&](StereoView v) { lat = core.process(v.l, v.r, v.n, p, ctx); });
    double err = 0.0;
    for (size_t i = 24000; i < L.size(); ++i) err = std::max(err, double(std::fabs(L[i] - dry[i - static_cast<size_t>(lat)])));
    CHECK(err < 1.0e-4);
}
