// FRAKTOR — (c) fiftONE3 — TestCore.cpp
#include "TestHelpers.h"
#include "Core/FFT.h"
#include "Core/Oversampler.h"
#include "Core/Filters.h"
#include "Core/DelayLine.h"

#include <complex>
#include <set>

using namespace fraktor;
using namespace fth;

TEST(ParamTable_NormaliseRoundTrip)
{
    for (int i = 0; i < kNumParams; ++i)
    {
        const ParamSpec& s = allSpecs()[i];
        if (s.kind != ParamKind::F) continue;
        for (float v : { s.min, s.def, s.max, 0.5f * (s.min + s.max) })
            CHECK_NEAR(denormalise(s, normalise(s, v)), v, (s.max - s.min) * 1.0e-4);
        if (s.hasSkew()) CHECK_NEAR(normalise(s, s.centre), 0.5, 1.0e-4);
    }
}

TEST(ParamTable_UniqueIdsAndDefaultsInRange)
{
    std::set<std::string> ids;
    for (int i = 0; i < kNumParams; ++i)
    {
        const ParamSpec& s = allSpecs()[i];
        CHECK(ids.insert(s.id).second);
        CHECK(s.def >= s.min && s.def <= s.max);
    }
    CHECK(numModTargets() > 40);
}

TEST(FFT_RoundTrip)
{
    FFT fft; fft.prepare(10);
    Random rng(7);
    std::vector<std::complex<float>> x(1024), y;
    for (auto& v : x) v = { rng.nextBipolar(), 0.f };
    y = x;
    fft.perform(y.data(), false);
    fft.perform(y.data(), true);
    double err = 0.0;
    for (size_t i = 0; i < x.size(); ++i) err = std::max(err, double(std::abs(y[i] / 1024.f - x[i])));
    CHECK(err < 1.0e-4);
}

TEST(Oversampler_UnityGainAndLatency)
{
    for (int log2 = 1; log2 <= Oversampler::kMaxLog2; ++log2)
    {
        Oversampler os; os.prepare(64); os.setFactorLog2(log2);
        // DC gain
        std::vector<float> L(4096, 1.f), R(4096, 1.f);
        runBlocks(L, R, 64, [&](StereoView v) { auto up = os.upsample(v); (void) up; os.downsample(v); });
        CHECK_NEAR(L.back(), 1.0, 1.0e-3);
        // impulse -> peak at the reported latency
        Oversampler os2; os2.prepare(64); os2.setFactorLog2(log2);
        std::vector<float> I(512, 0.f), J(512, 0.f); I[10] = 1.f; J[10] = 1.f;
        runBlocks(I, J, 64, [&](StereoView v) { os2.upsample(v); os2.downsample(v); });
        int peak = 0;
        for (int i = 0; i < 512; ++i) if (std::fabs(I[static_cast<size_t>(i)]) > std::fabs(I[static_cast<size_t>(peak)])) peak = i;
        CHECK(std::abs((peak - 10) - os.getLatency()) <= 1.0f);
    }
}

TEST(Multiband_LR4ThreeWaySumIsFlat)
{
    const double sr = 48000.0;
    for (double f : { 60.0, 200.0, 1000.0, 3000.0, 9000.0 })
    {
        LR4 a, b, ap; a.set(sr, 200.0); b.set(sr, 3000.0); ap.set(sr, 3000.0);
        auto x = sine(48000, f, sr);
        std::vector<float> y(x.size());
        for (size_t i = 0; i < x.size(); ++i)
        {
            const float lo = a.low(x[i]), rest = a.high(x[i]);
            const float mid = b.low(rest), hi = b.high(rest);
            y[i] = ap.low(lo) + ap.high(lo) + mid + hi;
        }
        CHECK_NEAR(gainToDb(rms(y, 8000) / rms(x, 8000)), 0.0, 0.1);
    }
}

TEST(DelayLine_IntegerDelay)
{
    DelayLine d; d.prepare(100);
    for (int i = 0; i < 50; ++i) d.push(static_cast<float>(i));
    CHECK_NEAR(d.readInt(0), 49.0, 0.0);
    CHECK_NEAR(d.readInt(10), 39.0, 0.0);
    CHECK_NEAR(d.read(10.5f), 38.5, 1.0e-3);
}
