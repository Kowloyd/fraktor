// FRAKTOR — (c) fiftONE3 — MotionPresets.cpp
#include "MotionPresets.h"
#include "../Core/DspMath.h"

namespace fraktor
{

namespace
{
    const char* kNames[] = {
        "Industrial Pulse", "Cinematic Rise", "Slow Decay", "Broken Machine", "Rhythmic Destruction",
        "Glitch Sequence", "Evolving Texture", "Polyrhythmic Motion", "Infinite Acceleration", "Organic Movement"
    };
    constexpr int kCount = static_cast<int>(sizeof(kNames) / sizeof(kNames[0]));

    // shape indices (see MotionChannel::Shape) and division indices (FRAKTOR_DIVISIONS)
    enum { Step = 0, Sine, Triangle, Square, Saw, Exp, Log, Pulse, Rnd, SH, SmoothRnd, Custom, StepEnv };
    enum { D1_1 = 0, D1_2 = 1, D1_4 = 4, D1_4T = 6, D1_8 = 7, D1_8D = 8, D1_8T = 9, D1_16 = 10, D1_16T = 12, D1_32 = 13 };
    enum { EnvOff = 0, EnvLin, EnvExp, EnvSmooth, EnvRHF, EnvFHR, EnvCustom };

    void setValues(MotionPattern& p, const float* v, int n)
    {
        for (int i = 0; i < kMotionSteps; ++i) p.value[static_cast<size_t>(i)] = v[i % n];
    }
}

int numMotionPresets() noexcept { return kCount; }
const char* motionPresetName(int i) noexcept { return (i >= 0 && i < kCount) ? kNames[i] : ""; }

MotionPresetResult applyMotionPreset(int index, MotionPattern& pat)
{
    pat.clear();
    MotionPresetResult r;
    auto set = [&r](PID p, float v) { r.params.emplace_back(p, v); };
    // neutral channel defaults first
    set(PID::MotionAOn, 1.f); set(PID::MotionASync, 1.f); set(PID::MotionAPhase, 0.f);
    set(PID::MotionASwing, 0.f); set(PID::MotionASmooth, 20.f); set(PID::MotionAHumanize, 0.f);
    set(PID::MotionAProb, 100.f); set(PID::MotionAEnv, EnvOff); set(PID::MotionAMutation, 0.f);
    set(PID::MotionAEvolve, 0.f); set(PID::MotionAVariation, 0.f); set(PID::MotionALock, 0.f);

    switch (index)
    {
        case 0: // Industrial Pulse — hard 1/16 accents
        {
            const float v[8] = { 1.f, 0.f, 0.6f, 0.f, 0.9f, 0.2f, 0.6f, 0.f };
            setValues(pat, v, 8);
            for (int i = 0; i < kMotionSteps; i += 4) pat.accent[static_cast<size_t>(i)] = true;
            for (int i = 0; i < kMotionSteps; ++i) pat.length[static_cast<size_t>(i)] = 0.5f;
            set(PID::MotionASteps, 16); set(PID::MotionARate, D1_16); set(PID::MotionAShape, Step); set(PID::MotionASmooth, 5.f);
            break;
        }
        case 1: // Cinematic Rise — long exponential build over 8 bars
        {
            const float v[1] = { 1.f };
            setValues(pat, v, 1);
            set(PID::MotionASteps, 16); set(PID::MotionARate, D1_4); set(PID::MotionAShape, Sine);
            set(PID::MotionAEnv, EnvExp); set(PID::MotionAEnvStart, 0.f); set(PID::MotionAEnvEnd, 100.f);
            set(PID::MotionARise, 8.f); set(PID::MotionAHold, 0.f); set(PID::MotionALoop, 0.f); set(PID::MotionACurve, 30.f);
            break;
        }
        case 2: // Slow Decay — falling saw over 4 bars, smooth
        {
            for (int i = 0; i < kMotionSteps; ++i) pat.value[static_cast<size_t>(i)] = 1.f - static_cast<float>(i % 16) / 16.f;
            set(PID::MotionASteps, 16); set(PID::MotionARate, D1_4); set(PID::MotionAShape, Step); set(PID::MotionASmooth, 90.f);
            set(PID::MotionAEnv, EnvRHF); set(PID::MotionARise, 0.5f); set(PID::MotionAHold, 0.5f); set(PID::MotionAFall, 4.f);
            set(PID::MotionAEnvStart, 0.f); set(PID::MotionAEnvEnd, 100.f); set(PID::MotionALoop, 1.f);
            break;
        }
        case 3: // Broken Machine — random probabilities, ratchets
        {
            Random rng(42);
            for (int i = 0; i < kMotionSteps; ++i)
            {
                const auto k = static_cast<size_t>(i);
                pat.value[k] = rng.nextFloat();
                pat.prob[k] = 0.4f + 0.6f * rng.nextFloat();
                pat.repeat[k] = 1 + rng.nextInt(3);
                pat.length[k] = 0.3f + 0.7f * rng.nextFloat();
            }
            set(PID::MotionASteps, 13); set(PID::MotionARate, D1_16); set(PID::MotionAShape, SH);
            set(PID::MotionAHumanize, 40.f); set(PID::MotionASmooth, 0.f);
            break;
        }
        case 4: // Rhythmic Destruction — square gates, swing
        {
            const float v[4] = { 1.f, 0.4f, 0.8f, 0.2f };
            setValues(pat, v, 4);
            set(PID::MotionASteps, 16); set(PID::MotionARate, D1_8); set(PID::MotionAShape, Square);
            set(PID::MotionASwing, 35.f); set(PID::MotionASmooth, 3.f);
            break;
        }
        case 5: // Glitch Sequence — 1/32 pulses with skips
        {
            for (int i = 0; i < kMotionSteps; ++i)
            {
                pat.value[static_cast<size_t>(i)] = (i % 3 == 0) ? 1.f : 0.5f;
                pat.skip[static_cast<size_t>(i)] = (i % 7 == 5);
                pat.repeat[static_cast<size_t>(i)] = (i % 5 == 0) ? 4 : 1;
            }
            set(PID::MotionASteps, 32); set(PID::MotionARate, D1_32); set(PID::MotionAShape, Pulse); set(PID::MotionASmooth, 0.f);
            set(PID::MotionAProb, 85.f);
            break;
        }
        case 6: // Evolving Texture — smooth random with evolution
        {
            const float v[8] = { 0.3f, 0.6f, 0.5f, 0.8f, 0.4f, 0.7f, 0.2f, 0.5f };
            setValues(pat, v, 8);
            set(PID::MotionASteps, 8); set(PID::MotionARate, D1_2); set(PID::MotionAShape, SmoothRnd);
            set(PID::MotionASmooth, 70.f); set(PID::MotionAMutation, 60.f); set(PID::MotionAEvolve, 40.f);
            set(PID::MotionAVariation, 25.f); set(PID::MotionARandDepth, 60.f);
            break;
        }
        case 7: // Polyrhythmic Motion — 1/8 triplet, 7-step cycle
        {
            const float v[7] = { 1.f, 0.2f, 0.6f, 0.1f, 0.9f, 0.3f, 0.5f };
            setValues(pat, v, 7);
            set(PID::MotionASteps, 7); set(PID::MotionARate, D1_8T); set(PID::MotionAShape, Triangle); set(PID::MotionASmooth, 10.f);
            break;
        }
        case 8: // Infinite Acceleration — looping rise with exponential curve and ratchets
        {
            for (int i = 0; i < kMotionSteps; ++i)
            {
                pat.value[static_cast<size_t>(i)] = static_cast<float>(i % 16) / 15.f;
                pat.repeat[static_cast<size_t>(i)] = 1 + (i % 16) / 5;
            }
            set(PID::MotionASteps, 16); set(PID::MotionARate, D1_16); set(PID::MotionAShape, StepEnv);
            set(PID::MotionAEnv, EnvExp); set(PID::MotionARise, 2.f); set(PID::MotionAHold, 0.f);
            set(PID::MotionALoop, 1.f); set(PID::MotionACurve, 60.f); set(PID::MotionAEnvStart, 10.f); set(PID::MotionAEnvEnd, 100.f);
            break;
        }
        case 9: // Organic Movement — drawn breathing curve
        {
            for (int i = 0; i < kCurvePoints; ++i)
            {
                const float t = static_cast<float>(i) / (kCurvePoints - 1);
                pat.curve[static_cast<size_t>(i)] = 0.5f + 0.35f * std::sin(kTwoPiF * t) + 0.12f * std::sin(kTwoPiF * 3.f * t + 1.f);
            }
            for (int i = 0; i < kMotionSteps; ++i) pat.value[static_cast<size_t>(i)] = 0.7f;
            set(PID::MotionASteps, 16); set(PID::MotionARate, D1_4); set(PID::MotionAShape, Custom);
            set(PID::MotionASmooth, 60.f); set(PID::MotionAHumanize, 25.f);
            break;
        }
        default: break;
    }
    return r;
}

} // namespace fraktor
