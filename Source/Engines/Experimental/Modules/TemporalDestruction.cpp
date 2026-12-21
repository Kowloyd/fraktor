// FRAKTOR — (c) fiftONE3 — TemporalDestruction.cpp
#include "TemporalDestruction.h"

namespace fraktor
{

static constexpr int kStutterCounts[8] = { 1, 2, 3, 4, 6, 8, 12, 16 };

double TemporalDestruction::sliceBeats(int choice, int num, int den) noexcept
{
    static constexpr double beats[6] = { 1.0 / 16.0, 1.0 / 8.0, 0.25, 0.5, 1.0, 2.0 };
    if (choice >= 0 && choice < 6) return beats[choice];
    return static_cast<double>(num) * 4.0 / static_cast<double>(std::max(1, den));   // 1 bar
}

void TemporalDestruction::prepare(double sampleRate, int)
{
    sr = sampleRate;
    int cap = 1;
    while (cap < static_cast<int>(sr * 4.0)) cap <<= 1;
    size = cap; mask = cap - 1;
    for (auto& b : buf) b.assign(static_cast<size_t>(size), 0.f);
    liveMix.prepare(sr, 0.003);
    reset();
}

void TemporalDestruction::reset() noexcept
{
    for (auto& b : buf) std::fill(b.begin(), b.end(), 0.f);
    written = 0; historyCount = 0; currentSliceId = -1; sliceStart = 0; elapsed = 0;
    action = Action::Live; segLen = segPos = 0; dir = 1; fromLive = false; gate = 1.f;
    liveMix.setImmediate(1.f);
    freePos = 0.0;
}

float TemporalDestruction::rand01() noexcept
{
    if (useHash) { hashSeed += 0x9E37; return hash01(hashSeed, 0xA5A5); }
    return rng.nextFloat();
}

void TemporalDestruction::startSlice(const ParamSnapshot& p, int64_t sliceId) noexcept
{
    // remember where the previous slice began
    sliceStarts[historyCount % kHistory] = sliceStart;
    ++historyCount;
    sliceStart = written;
    elapsed = 0;
    hashSeed = static_cast<uint64_t>(sliceId) * 7919u + 17u;

    const auto mode = static_cast<Mode>(clampv(p.i(PID::TempMode), 0, static_cast<int>(Mode::Count) - 1));
    const float trigger = p.pct(PID::TempRepeat);
    const float revProb = p.pct(PID::TempReverse);
    const float random = p.pct(PID::TempRandom);
    const int stutterN = kStutterCounts[clampv(p.i(PID::TempStutter), 0, 7)];
    gate = p.pct(PID::TempGate);

    action = Action::Live;
    fromLive = false; dir = 1; segPos = 0;
    if (rand01() >= trigger) return;

    const bool havePrev = historyCount > 1;
    const int64_t prevStart = sliceStarts[(historyCount - 1) % kHistory];
    Action a = Action::Live;
    switch (mode)
    {
        case Mode::MicroStutter:  a = Action::Stutter; break;
        case Mode::BufferRepeat:  a = havePrev ? Action::Repeat : Action::Live; break;
        case Mode::Reverse:       a = havePrev ? Action::Reverse : Action::Live; break;
        case Mode::TimeFreeze:    a = Action::Freeze; break;
        case Mode::Retrigger:     a = Action::Retrigger; break;
        case Mode::Scramble:      a = havePrev ? Action::Scramble : Action::Live; break;
        case Mode::RandomSlice:   a = Action::RandomSlice; break;
        case Mode::RhythmicGlitch:
        {
            static constexpr Action pool[6] = { Action::Retrigger, Action::Stutter, Action::Reverse, Action::Repeat, Action::Gate, Action::Scramble };
            const int range = 2 + static_cast<int>(random * 4.f);                // more random -> wider palette
            a = pool[std::min(5, static_cast<int>(rand01() * range))];
            if (! havePrev && (a == Action::Reverse || a == Action::Repeat || a == Action::Scramble)) a = Action::Retrigger;
            break;
        }
        default: break;
    }
    action = a;
    switch (a)
    {
        case Action::Stutter:
            fromLive = true; srcStart = sliceStart;
            segLen = std::max(32, sliceLen / (stutterN * 4)); break;
        case Action::Retrigger:
            fromLive = true; srcStart = sliceStart;
            segLen = std::max(32, sliceLen / stutterN); break;
        case Action::Freeze:
            fromLive = true; srcStart = sliceStart;
            segLen = std::max(64, sliceLen / 16); break;
        case Action::Repeat:
            srcStart = prevStart; segLen = sliceLen; break;
        case Action::Reverse:
            srcStart = prevStart; segLen = sliceLen; dir = -1; break;
        case Action::Scramble:
        {
            const int back = 1 + static_cast<int>(rand01() * std::min(historyCount - 1, kHistory - 1));
            srcStart = sliceStarts[(historyCount - back + kHistory * 4) % kHistory];
            segLen = sliceLen; break;
        }
        case Action::RandomSlice:
        {
            const int64_t maxBack = std::min<int64_t>(written - sliceLen, static_cast<int64_t>(sr * 2.0));
            if (maxBack <= sliceLen) { action = Action::Live; return; }
            srcStart = written - sliceLen - static_cast<int64_t>(rand01() * static_cast<float>(maxBack - sliceLen));
            segLen = sliceLen; break;
        }
        case Action::Gate:
            fromLive = true; srcStart = sliceStart;
            segLen = std::max(32, sliceLen / stutterN); break;
        case Action::Live: default: break;
    }
    // Reverse probability flips any action that reads already-recorded audio
    if (! fromLive && action != Action::Reverse && rand01() < revProb) dir = -1;
    // a source must still be inside the circular buffer
    if (! fromLive && written - srcStart + segLen >= size - 64) action = Action::Live;
}

void TemporalDestruction::process(StereoView io, const ParamSnapshot& p, const ProcessContext& ctx, const ModuleIO&) noexcept
{
    const bool sync = p.b(PID::TempSync) && ctx.hasTempo;
    const double bpm = std::max(20.0, ctx.bpm);
    const double beats = sliceBeats(clampv(p.i(PID::TempSlice), 0, 6), ctx.timeSigNum, ctx.timeSigDen);
    sliceLen = sync ? static_cast<int>(beats * 60.0 / bpm * sr) : static_cast<int>(p[PID::TempSliceMs] * 0.001 * sr);
    sliceLen = clampv(sliceLen, 64, size / 4);
    useHash = sync && ctx.isPlaying;
    const double beatsPerSample = bpm / 60.0 / sr;

    for (int i = 0; i < io.n; ++i)
    {
        // slice clock (before recording, so a new slice starts at this sample)
        int64_t sliceId;
        if (useHash) sliceId = static_cast<int64_t>(std::floor((ctx.ppq + i * beatsPerSample) / beats));
        else { sliceId = static_cast<int64_t>(freePos / sliceLen); freePos += 1.0; }
        if (sliceId != currentSliceId) { currentSliceId = sliceId; startSlice(p, sliceId); }

        // record
        const int w = static_cast<int>(written & mask);
        buf[0][static_cast<size_t>(w)] = io.l[i];
        buf[1][static_cast<size_t>(w)] = io.r[i];
        ++written;
        ++elapsed;

        const bool live = action == Action::Live;
        liveMix.setTarget(live ? 1.f : 0.f);
        const float lm = liveMix.next();

        float bl = 0.f, br = 0.f;
        if (! live && segLen > 0)
        {
            int pos = dir > 0 ? segPos : segLen - 1 - segPos;
            if (fromLive) pos = std::min(pos, elapsed - 1);             // causal: never read the future
            const int idxB = static_cast<int>((srcStart + pos) & mask);
            const int fade = std::min(64, segLen / 4);
            float env = std::min(1.f, std::min(static_cast<float>(segPos) / fade, static_cast<float>(segLen - segPos) / fade));
            const float gatePos = static_cast<float>(segPos) / static_cast<float>(segLen);
            if (gatePos > gate) env *= std::max(0.f, 1.f - (gatePos - gate) * segLen / static_cast<float>(fade));
            if (action == Action::Gate)
            {
                bl = io.l[i] * env; br = io.r[i] * env;                  // rhythmic gate on live audio
            }
            else
            {
                bl = buf[0][static_cast<size_t>(idxB)] * env;
                br = buf[1][static_cast<size_t>(idxB)] * env;
            }
            if (++segPos >= segLen) segPos = 0;
        }
        io.l[i] = io.l[i] * lm + bl * (1.f - lm);
        io.r[i] = io.r[i] * lm + br * (1.f - lm);
    }
}

} // namespace fraktor
