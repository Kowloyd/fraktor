// FRAKTOR — (c) fiftONE3 — TestSwitching.cpp
// Structural changes while audio runs must not click: the largest
// sample-to-sample step around the change may not exceed the largest step of
// the steady signal before it (plus a small margin).
#include "TestHelpers.h"
#include "Core/FraktorCore.h"
#include "Engines/Experimental/Modules/SpectralDestruction.h"
#include "Motion/MotionPattern.h"

using namespace fraktor;
using namespace fth;

namespace
{
    float maxStep(const std::vector<float>& v, size_t from, size_t to)
    {
        float m = 0.f;
        for (size_t i = std::max<size_t>(from, 1); i < to && i < v.size(); ++i) m = std::max(m, std::fabs(v[i] - v[i - 1]));
        return m;
    }

    /** The switch region (dip + hold + fade) may not step harder than the steady
        signal before it or the (possibly different-sounding) steady signal after it. */
    bool clickFree(const std::vector<float>& v, size_t at)
    {
        const float steady = std::max(maxStep(v, at - 24000, at - 1000), maxStep(v, at + 8000, v.size()));
        const float around = maxStep(v, at - 500, at + 4000);
        return around <= steady * 1.5f + 1.0e-3f;
    }

    /** Runs the full core and applies `change` to the snapshot at sample `at`. */
    template <typename Change>
    std::vector<float> runCoreWithChange(ParamSnapshot p, size_t at, Change&& change)
    {
        FraktorCore core; core.prepare(48000.0, 256);
        ProcessContext ctx; ctx.sampleRate = 48000.0;
        auto L = sine(48000 * 2, 220.0, 48000.0, 0.4f), R = L;
        bool changed = false;
        for (size_t off = 0; off < L.size(); off += 256)
        {
            if (! changed && off >= at) { change(p); changed = true; }
            const int n = static_cast<int>(std::min<size_t>(256, L.size() - off));
            core.process(L.data() + off, R.data() + off, n, p, ctx);
        }
        return L;
    }
}

TEST(Switching_RoutingTopologyChangeIsClickFree)
{
    auto p = defaults();                                   // Hybrid routing
    const auto out = runCoreWithChange(p, 48128, [](ParamSnapshot& s) { s.at(PID::RouteMode) = 1.f; });   // -> Parallel
    CHECK(clickFree(out, 48128));
    CHECK(allFinite(out, 2.f));
}

TEST(Switching_EngineOrderChangeIsClickFree)
{
    auto p = defaults();
    p.at(PID::RouteMode) = 0.f;                            // Serial
    const auto out = runCoreWithChange(p, 48128, [](ParamSnapshot& s) { s.at(PID::RouteOrder) = 3.f; });
    CHECK(clickFree(out, 48128));
}

TEST(Switching_MultibandToggleIsClickFree)
{
    auto p = defaults();
    p.at(PID::BandLowEngine) = 2.f;                         // tube only on the low band: different sound + latency
    const auto out = runCoreWithChange(p, 48128, [](ParamSnapshot& s) { s.at(PID::MbOn) = 1.f; });
    CHECK(clickFree(out, 48128));
    CHECK(allFinite(out, 2.f));
}

TEST(Switching_SpectralFftSizeChangeIsClickFree)
{
    SpectralDestruction s; s.prepare(48000.0, 64);
    auto p = defaults();
    ProcessContext ctx;
    auto L = sine(48000 * 2, 300.0, 48000.0, 0.5f), R = L;
    for (size_t off = 0; off < L.size(); off += 64)
    {
        if (off == 48000) p.at(PID::SpecFftSize) = 1.f;     // 2048 -> 512 (48000 is a multiple of 64)
        s.configure(p, ctx);
        s.process({ L.data() + off, R.data() + off, 64 }, p, ctx, {});
    }
    CHECK(clickFree(L, 48000));
    CHECK(s.getLatencySamples() == 512);
}

TEST(Undo_PatternSnapshotRoundTrip)
{
    MotionPattern a, b;
    a.value[3] = 0.7f; a.skip[5] = true; a.repeat[2] = 3; a.curve[10] = 0.2f; a.envCurve[100] = 0.9f;
    const auto snap = PatternSnapshot::capture(a);
    CHECK(snap != PatternSnapshot::capture(b));
    snap.applyTo(b);
    CHECK(snap == PatternSnapshot::capture(b));
    CHECK_NEAR(b.envCurve[100].load(), 0.9, 1e-6);
    CHECK(b.skip[5].load());
}
