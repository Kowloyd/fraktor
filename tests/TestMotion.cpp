// FRAKTOR — (c) fiftONE3 — TestMotion.cpp
#include "TestHelpers.h"
#include "Motion/MotionDesigner.h"
#include "Modulation/ModulationMatrix.h"

using namespace fraktor;
using namespace fth;

TEST(Motion_DivisionsTable)
{
    CHECK_NEAR(MotionChannel::beatsPerStep(4), 1.0, 1e-12);          // 1/4
    CHECK_NEAR(MotionChannel::beatsPerStep(7), 0.5, 1e-12);          // 1/8
    CHECK_NEAR(MotionChannel::beatsPerStep(9), 1.0 / 3.0, 1e-12);    // 1/8 T
    CHECK_NEAR(MotionChannel::beatsPerStep(8), 0.75, 1e-12);         // 1/8 D
}

TEST(Motion_HostSyncedStepFollowsPpq)
{
    MotionChannel ch; ch.prepare(48000.0);
    MotionPattern pat;
    for (int i = 0; i < kMotionSteps; ++i) pat.value[static_cast<size_t>(i)] = static_cast<float>(i) / 31.f;
    auto p = defaults();
    p.at(PID::MotionASteps) = 16.f; p.at(PID::MotionARate) = 4.f;    // quarter notes
    p.at(PID::MotionASmooth) = 0.f;
    ProcessContext ctx; ctx.hasTempo = true; ctx.isPlaying = true; ctx.bpm = 120.0;
    for (double ppq : { 0.0, 1.0, 5.25, 15.9, 17.0 })
    {
        ctx.ppq = ppq;
        ch.process(64, ctx, p, pat, 0);
        CHECK(ch.currentStep() == static_cast<int>(std::floor(ppq)) % 16);
    }
}

TEST(Motion_ProbabilityIsRepeatableOnTransport)
{
    MotionPattern pat;
    for (int i = 0; i < kMotionSteps; ++i) { pat.value[static_cast<size_t>(i)] = 1.f; pat.prob[static_cast<size_t>(i)] = 0.5f; }
    auto p = defaults();
    p.at(PID::MotionASmooth) = 0.f; p.at(PID::MotionARate) = 10.f;    // 1/16
    ProcessContext ctx; ctx.hasTempo = true; ctx.isPlaying = true;
    std::vector<float> run1, run2;
    for (int pass = 0; pass < 2; ++pass)
    {
        MotionChannel ch; ch.prepare(48000.0);
        for (int k = 0; k < 64; ++k)
        {
            ctx.ppq = k * 0.25 + 0.1;
            (pass == 0 ? run1 : run2).push_back(ch.process(64, ctx, p, pat, 0));
        }
    }
    CHECK(run1 == run2);
    int on = 0; for (float v : run1) on += v > 0.5f ? 1 : 0;
    CHECK(on > 10 && on < 54);                                        // roughly half the steps pass
}

TEST(Motion_AccelDecelEnvelopeEndpoints)
{
    using E = MotionChannel::EnvMode;
    CHECK_NEAR(MotionChannel::envelopeValue(E::LinearRise, 0.0, 4.0, 0.0, 4.0, 0.f, false, 0.f, 1.f, nullptr), 0.0, 1e-5);
    CHECK_NEAR(MotionChannel::envelopeValue(E::LinearRise, 2.0, 4.0, 0.0, 4.0, 0.f, false, 0.f, 1.f, nullptr), 0.5, 1e-5);
    CHECK_NEAR(MotionChannel::envelopeValue(E::LinearRise, 9.0, 4.0, 0.0, 4.0, 0.f, false, 0.f, 1.f, nullptr), 1.0, 1e-5);
    CHECK_NEAR(MotionChannel::envelopeValue(E::RiseHoldFall, 5.0, 4.0, 2.0, 4.0, 0.f, true, 0.2f, 0.8f, nullptr), 0.8, 1e-5);
    CHECK_NEAR(MotionChannel::envelopeValue(E::FallHoldRise, 0.0, 4.0, 2.0, 4.0, 0.f, true, 0.2f, 0.8f, nullptr), 0.8, 1e-5);
    CHECK_NEAR(MotionChannel::envelopeValue(E::SmoothRise, 4.0, 4.0, 0.0, 4.0, 0.f, false, 0.f, 1.f, nullptr), 1.0, 1e-5);
}

TEST(Modulation_DepthIsAppliedInNormalisedSpace)
{
    ModulationMatrix mm;
    auto base = defaults();
    // route motion A -> Classic Drive with +50 %
    int target = 0;
    const auto& t = modTargets();
    for (size_t i = 1; i < t.size(); ++i) if (t[i] == PID::ClassicDrive) target = static_cast<int>(i);
    CHECK(target > 0);
    base.at(PID::MotionAOn) = 1.f;
    base.at(motionDestTarget(0, 0)) = static_cast<float>(target);
    base.at(motionDestDepth(0, 0)) = 50.f;
    base.at(PID::ClassicDrive) = 20.f;
    const float values[4] = { 1.f, 0.f, 0.f, 0.f };
    ParamSnapshot out;
    mm.apply(base, values, out);
    CHECK_NEAR(out[PID::ClassicDrive], 70.0, 1e-3);                  // 0.2 + 0.5 -> 0.7 of 0..100
    const float neg[4] = { 1.f, 0.f, 0.f, 0.f };
    base.at(motionDestDepth(0, 0)) = -100.f;
    mm.apply(base, neg, out);
    CHECK_NEAR(out[PID::ClassicDrive], 0.0, 1e-3);                   // clamped at the range minimum
}
