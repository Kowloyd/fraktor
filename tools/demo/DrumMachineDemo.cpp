// FRAKTOR — (c) fiftONE3 — drum-machine demo: analog-style 808 / 909 voices
// synthesised from their classic circuit topologies (no samples), processed
// with the real FraktorDSP core.
#include "Core/FraktorCore.h"
#include "Core/Filters.h"
#include "Presets/FactoryPresets.h"
#include "Motion/MotionPresets.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

using namespace fraktor;
static constexpr double SR = 48000.0;

struct Stereo { std::vector<float> L, R; };

// ============================================================== voices
// Every voice renders one hit into a mono buffer: hit(velocity) -> samples.
using Hit = std::vector<float>;

static Hit kick808(float vel, double decay = 1.1)
{
    const int n = int(SR * decay * 2.5); Hit h(static_cast<size_t>(n));
    double ph = 0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / SR;
        const double f = 49.0 * (1.0 + 0.55 * std::exp(-t / 0.018));       // bridged-T: small pitch drop
        ph += kTwoPi * f / SR;
        const double env = std::exp(-t / (decay * 0.42));
        const double click = std::exp(-t / 0.0015) * 0.35;
        h[size_t(i)] = float(std::tanh(1.4 * (std::sin(ph) * env + click * std::sin(ph * 7.0))) * vel);
    }
    return h;
}

static Hit kick909(float vel)
{
    const int n = int(SR * 0.9); Hit h(static_cast<size_t>(n));
    double ph = 0; Random rng(9); OnePole lp; lp.setCutoff(3500.f, SR);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / SR;
        const double f = 54.0 + 200.0 * std::exp(-t / 0.011) + 30.0 * std::exp(-t / 0.06);   // fast sweep
        ph += kTwoPi * f / SR;
        const double env = std::exp(-t / 0.19);
        const float click = lp.lowpass(rng.nextBipolar()) * float(std::exp(-t / 0.004)) * 1.4f;
        const double body = std::sin(ph) * env;
        h[size_t(i)] = float(std::tanh(2.2 * body + click) * 0.85 * vel);  // 909 waveshaped "thump"
    }
    return h;
}

static Hit snare808(float vel)
{
    const int n = int(SR * 0.45); Hit h(static_cast<size_t>(n));
    Random rng(5); Biquad hp; hp.set(Biquad::Type::Highpass, SR, 1800.0, 0.7);
    double p1 = 0, p2 = 0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / SR;
        p1 += kTwoPi * 180.0 / SR; p2 += kTwoPi * 330.0 / SR;
        const double tone = std::sin(p1) * std::exp(-t / 0.07) * 0.6 + std::sin(p2) * std::exp(-t / 0.05) * 0.4;
        const double snap = hp.process(rng.nextBipolar()) * std::exp(-t / 0.12) * 0.75;
        h[size_t(i)] = float((tone + snap) * 0.8 * vel);
    }
    return h;
}

static Hit snare909(float vel)
{
    const int n = int(SR * 0.5); Hit h(static_cast<size_t>(n));
    Random rng(6); Biquad lp; lp.set(Biquad::Type::Lowpass, SR, 9000.0, 0.7);
    Biquad hp; hp.set(Biquad::Type::Highpass, SR, 600.0, 0.7);
    double p1 = 0, p2 = 0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / SR;
        p1 += kTwoPi * (190.0 + 40.0 * std::exp(-t / 0.01)) / SR;
        p2 += kTwoPi * (340.0 + 60.0 * std::exp(-t / 0.01)) / SR;
        const double tone = std::sin(p1) * std::exp(-t / 0.045) * 0.55 + std::sin(p2) * std::exp(-t / 0.035) * 0.35;
        const double noise = hp.process(lp.process(rng.nextBipolar())) * std::exp(-t / 0.16);
        h[size_t(i)] = float(std::tanh((tone + noise * 0.95) * 1.2) * 0.85 * vel);
    }
    return h;
}

static Hit clap(float vel, bool bright)
{
    const int n = int(SR * 0.5); Hit h(static_cast<size_t>(n));
    Random rng(bright ? 12 : 13); Biquad bp; bp.set(Biquad::Type::Bandpass, SR, bright ? 1500.0 : 1100.0, 1.2);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / SR;
        double env = 0;
        for (double o : { 0.0, 0.011, 0.022 }) if (t >= o) env = std::max(env, std::exp(-(t - o) / 0.006));   // three bursts
        if (t >= 0.031) env = std::max(env, 0.8 * std::exp(-(t - 0.031) / (bright ? 0.11 : 0.16)));            // reverb tail
        h[size_t(i)] = float(bp.process(rng.nextBipolar()) * env * 2.4 * vel);
    }
    return h;
}

// six detuned square oscillators -> band-passed metal (808 cymbal/hat circuit)
static Hit metal(float vel, double decay, double freqScale, double hpHz, double gain)
{
    static const double freqs[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
    const int n = int(SR * decay * 6.0); Hit h(static_cast<size_t>(n));
    double ph[6] = {};
    Biquad hp1, hp2, bp;
    hp1.set(Biquad::Type::Highpass, SR, hpHz, 0.7); hp2.set(Biquad::Type::Highpass, SR, hpHz, 0.7);
    bp.set(Biquad::Type::Peak, SR, hpHz * 1.4, 1.0, 6.0);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / SR;
        double sum = 0;
        for (int k = 0; k < 6; ++k) { ph[k] += freqs[k] * freqScale / SR; ph[k] -= std::floor(ph[k]); sum += ph[k] < 0.5 ? 1.0 : -1.0; }
        const double env = std::exp(-t / decay) * (1.0 - std::exp(-t / 0.0004));
        h[size_t(i)] = float(bp.process(hp2.process(hp1.process(sum / 6.0))) * env * gain * vel);
    }
    return h;
}

static Hit cowbell808(float vel)
{
    const int n = int(SR * 0.6); Hit h(static_cast<size_t>(n));
    double p1 = 0, p2 = 0; Biquad bp; bp.set(Biquad::Type::Bandpass, SR, 800.0, 2.0);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / SR;
        p1 += 540.0 / SR; p2 += 800.0 / SR; p1 -= std::floor(p1); p2 -= std::floor(p2);
        const double sq = (p1 < 0.5 ? 1.0 : -1.0) + (p2 < 0.5 ? 1.0 : -1.0);
        const double env = t < 0.012 ? 1.0 : 0.4 * std::exp(-(t - 0.012) / 0.12) + 0.6 * std::exp(-(t - 0.012) / 0.012);
        h[size_t(i)] = float(bp.process(sq * 0.5) * env * 1.6 * vel);
    }
    return h;
}

// ============================================================== sequencer
struct Track { std::vector<Hit> hits; std::string pattern; float level; float pan; int choke = -1; };

/** pattern: 16 chars per bar, 'X' accent, 'x' normal, 'o' ghost, '.' rest. */
static Stereo sequence(std::vector<Track> tracks, double bpm, int bars, double swing = 0.0)
{
    const double stepSec = 60.0 / bpm / 4.0;
    const int n = int(bars * 16 * stepSec * SR) + int(SR * 0.5);
    Stereo s{ std::vector<float>(size_t(n)), std::vector<float>(size_t(n)) };
    // play voices with optional choke (closed hat cuts open hat)
    std::vector<int> lastStart(tracks.size(), -1);
    std::vector<std::vector<std::pair<int, int>>> events(tracks.size());   // start, length
    for (size_t t = 0; t < tracks.size(); ++t)
    {
        const auto& p = tracks[t].pattern;
        for (int step = 0; step < bars * 16; ++step)
        {
            const char c = p[size_t(step) % p.size()];
            if (c == '.') continue;
            const double swingOff = (step % 2 == 1) ? swing * stepSec : 0.0;
            const int start = int((step * stepSec + swingOff) * SR);
            const int variant = c == 'X' ? 0 : (c == 'x' ? 1 : 2);
            events[t].push_back({ start, variant });
        }
    }
    for (size_t t = 0; t < tracks.size(); ++t)
    {
        const auto& tr = tracks[t];
        const float gl = std::cos((tr.pan + 1.f) * kPiF * 0.25f) * 1.41421356f, gr = std::sin((tr.pan + 1.f) * kPiF * 0.25f) * 1.41421356f;
        for (size_t e = 0; e < events[t].size(); ++e)
        {
            const auto [start, variant] = events[t][e];
            const Hit& h = tr.hits[size_t(variant)];
            int end = int(h.size());
            // choke: stop this voice when the choking track hits (with a 2 ms fade)
            if (tr.choke >= 0)
                for (const auto& ce : events[size_t(tr.choke)])
                    if (ce.first > start) { end = std::min(end, ce.first - start); break; }
            // self-choke for mono voices
            if (e + 1 < events[t].size()) end = std::min(end, events[t][e + 1].first - start + int(SR * 0.004));
            for (int i = 0; i < end && start + i < n; ++i)
            {
                const float fade = end - i < 96 ? float(end - i) / 96.f : 1.f;
                const float v = h[size_t(i)] * tr.level * fade;
                s.L[size_t(start + i)] += v * gl; s.R[size_t(start + i)] += v * gr;
            }
        }
    }
    return s;
}

static std::vector<Hit> vels(Hit (*f)(float)) { return { f(1.f), f(0.72f), f(0.4f) }; }

static Stereo machine808(int bars)
{
    std::vector<Track> t;
    t.push_back({ { kick808(1.f), kick808(0.8f), kick808(0.55f) }, "X.........x..x..X.........x....x.X.........x..x..X......x..x.x...", 0.75f, 0.f });
    t.push_back({ vels(snare808), "....X.......X.......X.......X.......X.......X.......X.......X..o.", 0.85f, 0.05f });
    t.push_back({ { clap(1.f, false), clap(0.7f, false), clap(0.4f, false) }, "....x.......x.......x.......x.......x.......x.......x.......x...", 0.75f, -0.05f });
    t.push_back({ { metal(1.f, 0.045, 1.0, 7000, 2.2), metal(0.65f, 0.04, 1.0, 7000, 2.2), metal(0.4f, 0.035, 1.0, 7000, 2.2) },
                  "X.x.x.x.X.x.xxx.X.x.x.x.X.x.x.x.X.x.x.x.X.x.xxx.X.x.x.x.X.xxXxxx", 0.62f, 0.3f });
    const int closedHat = int(t.size()) - 1;
    t.push_back({ { metal(1.f, 0.32, 1.0, 6500, 2.0), metal(0.7f, 0.3, 1.0, 6500, 2.0), metal(0.4f, 0.3, 1.0, 6500, 2.0) },
                  "..............x...............x...............x.........x.....x.", 0.55f, 0.3f, closedHat });
    t.push_back({ vels(cowbell808), "......x.........................x.....x.........................", 0.28f, -0.35f });
    return sequence(t, 90.0, bars, 0.18);
}

static Stereo machine909(int bars)
{
    std::vector<Track> t;
    t.push_back({ vels(kick909), "X...X...X...X...X...X...X...X...X...X...X...X...X...X...X...X.x.", 0.9f, 0.f });
    t.push_back({ { clap(1.f, true), clap(0.75f, true), clap(0.45f, true) }, "....X.......X.......X.......X.......X.......X.......X.......X...", 0.85f, 0.f });
    t.push_back({ vels(snare909), "...............................................o.o.oxoxxxXxXXX", 0.75f, -0.1f });
    t.push_back({ { metal(1.f, 0.035, 1.35, 8500, 2.4), metal(0.6f, 0.03, 1.35, 8500, 2.4), metal(0.35f, 0.03, 1.35, 8500, 2.4) },
                  "x.xXx.xXx.xXx.xXx.xXx.xXx.xXx.xX", 0.6f, 0.25f });
    const int closedHat = int(t.size()) - 1;
    t.push_back({ { metal(1.f, 0.22, 1.35, 8000, 2.2), metal(0.75f, 0.2, 1.35, 8000, 2.2), metal(0.4f, 0.2, 1.35, 8000, 2.2) },
                  "..X...X...X...X.", 0.62f, 0.25f, closedHat });
    t.push_back({ { metal(1.f, 0.9, 1.9, 5000, 1.3), metal(0.7f, 0.9, 1.9, 5000, 1.3), metal(0.45f, 0.9, 1.9, 5000, 1.3) },
                  "x.o.x.o.x.o.x.o.", 0.34f, -0.35f });
    return sequence(t, 128.0, bars, 0.0);
}

// ============================================================== FRAKTOR
static ParamSnapshot presetSnapshot(const std::string& name, MotionDesigner& md)
{
    ParamSnapshot p; p.setDefaults();
    std::map<std::string, int> ids;
    for (int i = 0; i < kNumParams; ++i) ids[allSpecs()[i].id] = i;
    for (int c = 0; c < kNumMotionChannels; ++c) md.pattern(c).clear();
    for (int f = 0; f < numFactoryPresets(); ++f)
    {
        const auto& fp = factoryPreset(f);
        if (name != fp.name) continue;
        if (fp.motionPreset >= 0)
            for (auto& [field, v] : applyMotionPreset(fp.motionPreset, md.pattern(0)).params) p.at(field) = v;
        std::string data = fp.data; size_t pos = 0;
        while (pos < data.size())
        {
            size_t e = data.find(';', pos); if (e == std::string::npos) e = data.size();
            const std::string kv = data.substr(pos, e - pos); pos = e + 1;
            const size_t eq = kv.find('=');
            const std::string k = kv.substr(0, eq), v = kv.substr(eq + 1);
            const int id = ids.at(k);
            if (v[0] == '@')
            {
                const auto ch = choiceList(allSpecs()[id]); int idx = -1;
                for (size_t j = 0; j < ch.size(); ++j) if (ch[j] == v.substr(1)) idx = int(j);
                if (idx < 0) { std::fprintf(stderr, "bad choice %s\n", kv.c_str()); std::exit(1); }
                p.v[size_t(id)] = float(idx);
            }
            else p.v[size_t(id)] = std::stof(v);
        }
        return p;
    }
    std::fprintf(stderr, "preset not found: %s\n", name.c_str()); std::exit(1);
}

static Stereo render(const Stereo& in, const std::string& preset, double bpm)
{
    FraktorCore core; core.prepare(SR, 512);
    ParamSnapshot p = presetSnapshot(preset, core.motion());
    Stereo out = in;
    ProcessContext ctx; ctx.sampleRate = SR; ctx.bpm = bpm; ctx.hasTempo = true; ctx.isPlaying = true;
    ctx.oversamplingLog2 = p.i(PID::GlobalOversampling);
    int lat = 0;
    for (size_t off = 0; off < out.L.size(); off += 512)
    {
        const int n = int(std::min<size_t>(512, out.L.size() - off));
        ctx.ppq = double(off) * bpm / 60.0 / SR; ctx.samplePos = int64_t(off); ctx.transportJustStarted = off == 0;
        lat = core.process(out.L.data() + off, out.R.data() + off, n, p, ctx);
    }
    out.L.erase(out.L.begin(), out.L.begin() + lat); out.R.erase(out.R.begin(), out.R.begin() + lat);
    out.L.resize(in.L.size(), 0.f); out.R.resize(in.R.size(), 0.f);
    std::printf("  %-20s latency %4d smp\n", preset.c_str(), lat);
    return out;
}

static float rms(const Stereo& s, size_t a, size_t b)
{
    double acc = 0; for (size_t i = a; i < b; ++i) acc += s.L[i] * s.L[i] + s.R[i] * s.R[i];
    return float(std::sqrt(acc / (2.0 * double(b - a)) + 1e-12));
}

static void writeWav(const std::string& path, const Stereo& s)
{
    FILE* f = std::fopen(path.c_str(), "wb");
    const uint32_t n = uint32_t(s.L.size()), bytes = n * 6;
    auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); }; auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); w32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f);
    w32(16); w16(1); w16(2); w32(uint32_t(SR)); w32(uint32_t(SR) * 6); w16(6); w16(24);
    std::fwrite("data", 1, 4, f); w32(bytes);
    for (uint32_t i = 0; i < n; ++i)
        for (float x : { s.L[i], s.R[i] })
        {
            const int32_t v = int32_t(std::lround(clampv(x, -1.f, 1.f) * 8388607.0));
            const uint8_t b[3] = { uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16) }; std::fwrite(b, 1, 3, f);
        }
    std::fclose(f);
}

int main(int argc, char** argv)
{
    const std::string out = argc > 1 ? argv[1] : ".";
    struct Item { int machine; const char* preset; };
    const Item items[] = {
        { 808, "Drum Smash" }, { 808, "Kick Thump" }, { 808, "Tape-ish Warmth" }, { 808, "Iron Low End" },
        { 808, "8-Bit Console" }, { 808, "Stutter Machine" }, { 808, "Rhythmic Glitch" },
        { 909, "Room Crush" }, { 909, "Parallel Punch" }, { 909, "Break Grit" }, { 909, "Transient Fold" },
        { 909, "Factory Floor" }, { 909, "Metal Resonance" }, { 909, "Glitch Sequence" },
    };
    Stereo reel;
    auto append = [&](const Stereo& s, size_t n) {
        reel.L.insert(reel.L.end(), s.L.begin(), s.L.begin() + long(n)); reel.R.insert(reel.R.end(), s.R.begin(), s.R.begin() + long(n));
    };
    auto gap = [&](double sec) { reel.L.resize(reel.L.size() + size_t(sec * SR), 0.f); reel.R.resize(reel.R.size() + size_t(sec * SR), 0.f); };
    auto fade = [](Stereo& s, size_t n) { const size_t f = 480; for (size_t i = 0; i < f && i < n; ++i) { const float a = float(i) / f; s.L[n - 1 - i] *= a; s.R[n - 1 - i] *= a; } };

    FILE* idx = std::fopen((out + "/FRAKTOR_drum_machine_tracklist.txt").c_str(), "w");
    std::fprintf(idx, "FRAKTOR drum-machine demo - fiftONE3\n808-style groove 90 BPM (swing), 909-style groove 128 BPM.\n"
                      "Drum voices are synthesised from the classic analog circuit topologies (no samples).\n"
                      "Each item: 2 bars DRY, then 4 bars through FRAKTOR (loudness-matched).\n\n");
    // raw machines first
    for (int m : { 808, 909 })
    {
        const double bpm = m == 808 ? 90.0 : 128.0;
        Stereo dry = m == 808 ? machine808(4) : machine909(4);
        const size_t n = size_t(4 * 4 * 60.0 / bpm * SR);
        std::fprintf(idx, "    %5.1fs  %d-style machine, dry, 4 bars\n", reel.L.size() / SR, m);
        fade(dry, n); append(dry, n); gap(0.8);
        writeWav(out + "/00_" + std::to_string(m) + "_style_dry.wav", dry);
    }
    int num = 1;
    for (const auto& it : items)
    {
        const double bpm = it.machine == 808 ? 90.0 : 128.0;
        const double bar = 4 * 60.0 / bpm;
        Stereo in = it.machine == 808 ? machine808(6) : machine909(6);
        // wet = bars 3-6 of the processed loop, so the dry intro is bars 1-2 and the groove continues
        Stereo wet = render(in, it.preset, bpm);
        const size_t dryN = size_t(2 * bar * SR), wetFrom = dryN, wetN = size_t(4 * bar * SR);
        const float g = rms(in, 0, dryN) / std::max(1e-6f, rms(wet, wetFrom, wetFrom + wetN));
        Stereo wetSeg; wetSeg.L.assign(wet.L.begin() + long(wetFrom), wet.L.begin() + long(wetFrom + wetN));
        wetSeg.R.assign(wet.R.begin() + long(wetFrom), wet.R.begin() + long(wetFrom + wetN));
        for (auto* v : { &wetSeg.L, &wetSeg.R }) for (auto& x : *v) x *= g;
        const double t0 = reel.L.size() / SR;
        std::fprintf(idx, "%2d. %5.1fs  %d DRY   |  %5.1fs  FRAKTOR: %s\n", num, t0, it.machine, t0 + 2 * bar, it.preset);
        // seamless: dry bars 1-2 then FRAKTOR bars 3-6 (same groove, no gap)
        Stereo dry = in; append(dry, dryN); fade(wetSeg, wetN); append(wetSeg, wetN); gap(0.8);

        float pk = 0; for (size_t i = 0; i < wetN; ++i) pk = std::max(pk, std::max(std::fabs(wetSeg.L[i]), std::fabs(wetSeg.R[i])));
        Stereo single = wetSeg; const float ng = pk > 0.89f ? 0.89f / pk : 1.f;
        for (auto* v : { &single.L, &single.R }) for (auto& x : *v) x *= ng;
        std::string name = out + "/" + (num < 10 ? "0" : "") + std::to_string(num) + "_" + std::to_string(it.machine) + "_" + it.preset + ".wav";
        for (size_t c = out.size() + 1; c < name.size(); ++c) if (name[c] == ' ') name[c] = '_';
        writeWav(name, single);
        ++num;
    }
    float pk = 0; for (size_t i = 0; i < reel.L.size(); ++i) pk = std::max(pk, std::max(std::fabs(reel.L[i]), std::fabs(reel.R[i])));
    const float ng = 0.89f / std::max(pk, 1e-6f);
    for (auto* v : { &reel.L, &reel.R }) for (auto& x : *v) x *= ng;
    writeWav(out + "/FRAKTOR_drum_machine_demo.wav", reel);
    std::fclose(idx);
    std::printf("reel %.1f s, gain %.2f dB\n", reel.L.size() / SR, 20 * std::log10(ng));
}
