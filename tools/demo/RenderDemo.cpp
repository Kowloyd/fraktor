// FRAKTOR — (c) fiftONE3 — offline audio demo renderer (uses the real FraktorDSP core)
#include "Core/FraktorCore.h"
#include "Presets/FactoryPresets.h"
#include "Motion/MotionPresets.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace fraktor;

static constexpr double SR = 48000.0;
static constexpr double BPM = 120.0;

// ------------------------------------------------------------------ sources
struct Stereo { std::vector<float> L, R; };

static Stereo guitarRiff(double sec)
{
    const int n = int(sec * SR);
    Stereo s{ std::vector<float>(n), std::vector<float>(n) };
    // power chords (root, fifth, octave), 8th-note palm-muted riff, Karplus-Strong strings
    const double roots[] = { 82.41, 82.41, 98.0, 110.0, 82.41, 82.41, 123.47, 110.0 };
    const int step = int(SR * 60.0 / BPM / 2.0);
    Random rng(3);
    struct KS { std::vector<float> buf; int pos = 0; float damp; };
    std::vector<KS> strings;
    for (int i = 0; i < n; ++i)
    {
        if (i % step == 0)
        {
            const int k = (i / step) % 8;
            const bool open = (i / step) % 4 == 3;
            for (double mult : { 1.0, 1.4983, 2.0 })
            {
                KS ks; ks.buf.resize(size_t(SR / (roots[k] * mult)));
                float lpEx = 0.f;                                  // pick: low-passed excitation -> DI-like tone
                for (auto& v : ks.buf) { lpEx += 0.18f * (rng.nextBipolar() - lpEx); v = lpEx * 1.6f; }
                ks.damp = open ? 0.996f : 0.985f;
                strings.push_back(std::move(ks));
            }
            if (strings.size() > 9) strings.erase(strings.begin(), strings.begin() + 3);
        }
        float y = 0.f;
        for (auto& ks : strings)
        {
            const size_t a = size_t(ks.pos), b = size_t((ks.pos + 1) % int(ks.buf.size()));
            const float v = (0.62f * ks.buf[a] + 0.38f * ks.buf[b]) * ks.damp;
            ks.buf[a] = v; ks.pos = int(b); y += v;
        }
        s.L[size_t(i)] = y * 0.45f;
        s.R[size_t(i)] = y * 0.45f;
    }
    return s;
}

static Stereo bassLine(double sec)
{
    const int n = int(sec * SR);
    Stereo s{ std::vector<float>(n), std::vector<float>(n) };
    const double notes[] = { 41.2, 41.2, 55.0, 49.0, 41.2, 61.7, 55.0, 49.0 };
    const int step = int(SR * 60.0 / BPM / 2.0);
    double ph = 0.0; float lp = 0.f, env = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const int k = (i / step) % 8;
        if (i % step == 0) env = 1.f;
        env *= 0.99985f;
        ph += notes[k] / SR; ph -= std::floor(ph);
        const float saw = float(2.0 * ph - 1.0);
        const float cut = 0.02f + 0.08f * env;
        lp += cut * (saw - lp);
        const float y = lp * (0.3f + 0.7f * env) * 0.8f;
        s.L[size_t(i)] = y; s.R[size_t(i)] = y;
    }
    return s;
}

static Stereo drums(double sec)
{
    const int n = int(sec * SR);
    Stereo s{ std::vector<float>(n), std::vector<float>(n) };
    const int sixteenth = int(SR * 60.0 / BPM / 4.0);
    Random rng(11);
    float hpz = 0.f, snLp = 0.f;
    for (int i = 0; i < n; ++i)
    {
        const int pos = (i / sixteenth) % 16, t = i % sixteenth;
        const double ts = t / SR;
        float y = 0.f, hat = 0.f;
        const bool kick = pos == 0 || pos == 7 || pos == 10;
        if (kick) y += float(std::sin(kTwoPi * (45.0 * ts + 90.0 * (1 - std::exp(-ts * 30.0)) / 30.0)) * std::exp(-ts * 9.0)) * 0.9f;
        if (pos == 4 || pos == 12)
        {
            snLp += 0.25f * (rng.nextBipolar() - snLp);
            y += (snLp * 1.1f + float(std::sin(kTwoPi * 190.0 * ts)) * 0.5f) * float(std::exp(-ts * 22.0)) * 0.7f;
        }
        const float noise = rng.nextBipolar();
        hpz += 0.6f * (noise - hpz);
        hat = (noise - hpz) * float(std::exp(-ts * (pos % 2 ? 90.0 : 45.0))) * 0.09f;
        s.L[size_t(i)] = y + hat * 0.9f;
        s.R[size_t(i)] = y + hat * 1.1f;
    }
    return s;
}

static Stereo pad(double sec)
{
    const int n = int(sec * SR);
    Stereo s{ std::vector<float>(n), std::vector<float>(n) };
    const double chord[] = { 110.0, 130.81, 164.81, 196.0, 220.0 };
    double ph[10] = {};
    float lpL = 0.f, lpR = 0.f;
    for (int i = 0; i < n; ++i)
    {
        float l = 0.f, r = 0.f;
        for (int v = 0; v < 5; ++v)
            for (int d = 0; d < 2; ++d)
            {
                double& p = ph[v * 2 + d];
                p += chord[v] * (d ? 1.004 : 0.996) / SR; p -= std::floor(p);
                const float saw = float(2.0 * p - 1.0);
                (d ? r : l) += saw;
            }
        const float sweep = 0.03f + 0.02f * float(std::sin(kTwoPi * 0.15 * i / SR));
        lpL += sweep * (l - lpL); lpR += sweep * (r - lpR);
        const float fade = std::min(1.f, float(i) / float(SR * 0.4));
        s.L[size_t(i)] = lpL * 0.12f * fade; s.R[size_t(i)] = lpR * 0.12f * fade;
    }
    return s;
}

static Stereo mixOf(double sec)
{
    auto a = drums(sec), b = bassLine(sec), c = guitarRiff(sec);
    for (size_t i = 0; i < a.L.size(); ++i)
    {
        a.L[i] = 0.6f * a.L[i] + 0.6f * b.L[i] + 0.45f * c.L[i] * 0.9f;
        a.R[i] = 0.6f * a.R[i] + 0.6f * b.R[i] + 0.45f * c.R[i] * 1.1f;
    }
    return a;
}

// ------------------------------------------------------------------ presets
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
        std::string data = fp.data;
        size_t pos = 0;
        while (pos < data.size())
        {
            size_t e = data.find(';', pos); if (e == std::string::npos) e = data.size();
            const std::string kv = data.substr(pos, e - pos); pos = e + 1;
            const size_t eq = kv.find('=');
            const std::string k = kv.substr(0, eq), v = kv.substr(eq + 1);
            const int id = ids.at(k);
            if (v[0] == '@')
            {
                const auto ch = choiceList(allSpecs()[id]);
                int idx = -1;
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

static Stereo render(const Stereo& in, const std::string& preset)
{
    FraktorCore core;
    core.prepare(SR, 512);
    ParamSnapshot p = presetSnapshot(preset, core.motion());
    Stereo out = in;
    ProcessContext ctx; ctx.sampleRate = SR; ctx.bpm = BPM; ctx.hasTempo = true; ctx.isPlaying = true;
    ctx.oversamplingLog2 = p.i(PID::GlobalOversampling);
    int lat = 0;
    for (size_t off = 0; off < out.L.size(); off += 512)
    {
        const int n = int(std::min<size_t>(512, out.L.size() - off));
        ctx.ppq = double(off) * BPM / 60.0 / SR;
        ctx.samplePos = int64_t(off);
        ctx.transportJustStarted = off == 0;
        lat = core.process(out.L.data() + off, out.R.data() + off, n, p, ctx);
    }
    // remove plugin latency so dry/wet line up in the reel
    out.L.erase(out.L.begin(), out.L.begin() + lat); out.R.erase(out.R.begin(), out.R.begin() + lat);
    out.L.resize(in.L.size(), 0.f); out.R.resize(in.R.size(), 0.f);
    std::printf("  %-22s latency %4d smp\n", preset.c_str(), lat);
    return out;
}

static float rms(const Stereo& s, size_t a, size_t b)
{
    double acc = 0; for (size_t i = a; i < b; ++i) acc += s.L[i] * s.L[i] + s.R[i] * s.R[i];
    return float(std::sqrt(acc / (2.0 * double(b - a)) + 1e-12));
}

static void writeWav(const char* path, const Stereo& s)
{
    FILE* f = std::fopen(path, "wb");
    const uint32_t n = uint32_t(s.L.size()), bytes = n * 2 * 3;
    auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); w32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f);
    w32(16); w16(1); w16(2); w32(uint32_t(SR)); w32(uint32_t(SR) * 6); w16(6); w16(24);
    std::fwrite("data", 1, 4, f); w32(bytes);
    for (uint32_t i = 0; i < n; ++i)
        for (float x : { s.L[i], s.R[i] })
        {
            const int32_t v = int32_t(std::lround(clampv(x, -1.f, 1.f) * 8388607.0));
            const uint8_t b[3] = { uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16) };
            std::fwrite(b, 1, 3, f);
        }
    std::fclose(f);
}

int main(int argc, char** argv)
{
    const std::string outDir = argc > 1 ? argv[1] : ".";
    struct Item { const char* src; const char* preset; double wetSec; };
    const Item items[] = {
        { "guitar", "Crunch Box", 6 },   { "guitar", "Plexi Stack", 6 },     { "guitar", "Classic Fuzz", 6 },
        { "guitar", "8-Bit Console", 6 },{ "bass", "Bass Growl", 6 },        { "bass", "Wobble Drive", 8 },
        { "drums", "Drum Smash", 6 },    { "drums", "Break Grit", 6 },       { "drums", "Rhythmic Glitch", 8 },
        { "pad", "Grain Cloud", 8 },     { "pad", "Spectral Freeze", 8 },    { "pad", "Metal Shift", 6 },
        { "pad", "Rising Tension", 12 }, { "mix", "Mix Glue", 6 },
    };
    const double drySec = 4.0, gapSec = 0.35;
    Stereo reel;
    FILE* idx = std::fopen((outDir + "/FRAKTOR_demo_tracklist.txt").c_str(), "w");
    std::fprintf(idx, "FRAKTOR audio demo - fiftONE3\nEach item: DRY (unprocessed) then FRAKTOR (preset), loudness-matched.\n\n");
    int num = 1;
    for (const auto& it : items)
    {
        const double total = std::max(drySec, it.wetSec);
        const std::string src = it.src;
        Stereo in = src == "guitar" ? guitarRiff(total) : src == "bass" ? bassLine(total)
                  : src == "drums" ? drums(total) : src == "pad" ? pad(total) : mixOf(total);
        Stereo wet = render(in, it.preset);
        const size_t dryN = size_t(drySec * SR), wetN = size_t(it.wetSec * SR);
        // loudness match wet to dry (fair A/B), keep peaks under 0 dBFS later
        const float g = rms(in, 0, dryN) / std::max(1e-6f, rms(wet, size_t(0.5 * SR), wetN));
        for (auto* v : { &wet.L, &wet.R }) for (auto& x : *v) x *= g;

        const double t0 = double(reel.L.size()) / SR;
        std::fprintf(idx, "%2d. %5.1fs  %-7s DRY  |  %5.1fs  FRAKTOR: %s\n", num, t0, it.src, t0 + drySec + gapSec, it.preset);
        auto append = [&](const Stereo& s, size_t n) {
            reel.L.insert(reel.L.end(), s.L.begin(), s.L.begin() + long(n));
            reel.R.insert(reel.R.end(), s.R.begin(), s.R.begin() + long(n));
        };
        auto gap = [&](double sec) { reel.L.resize(reel.L.size() + size_t(sec * SR), 0.f); reel.R.resize(reel.R.size() + size_t(sec * SR), 0.f); };
        // short fades at the edges
        auto fade = [](Stereo& s, size_t n) { const size_t f = 960; for (size_t i = 0; i < f && i < n; ++i) { const float a = float(i) / f; s.L[i] *= a; s.R[i] *= a; s.L[n - 1 - i] *= a; s.R[n - 1 - i] *= a; } };
        Stereo dry = in; fade(dry, dryN); fade(wet, wetN);
        append(dry, dryN); gap(gapSec); append(wet, wetN); gap(1.0);

        Stereo single;
        single.L.assign(wet.L.begin(), wet.L.begin() + long(wetN)); single.R.assign(wet.R.begin(), wet.R.begin() + long(wetN));
        char name[256];
        std::snprintf(name, sizeof name, "%s/%02d_%s.wav", outDir.c_str(), num, it.preset);
        for (char* c = name + outDir.size() + 1; *c; ++c) if (*c == ' ') *c = '_';
        float pk = 0; for (size_t i = 0; i < wetN; ++i) pk = std::max(pk, std::max(std::fabs(single.L[i]), std::fabs(single.R[i])));
        const float ng = pk > 0.89f ? 0.89f / pk : 1.f;
        for (auto* v : { &single.L, &single.R }) for (auto& x : *v) x *= ng;
        writeWav(name, single);
        ++num;
    }
    float pk = 0; for (size_t i = 0; i < reel.L.size(); ++i) pk = std::max(pk, std::max(std::fabs(reel.L[i]), std::fabs(reel.R[i])));
    const float ng = 0.89f / std::max(pk, 1e-6f);
    for (auto* v : { &reel.L, &reel.R }) for (auto& x : *v) x *= ng;
    writeWav((outDir + "/FRAKTOR_demo_reel.wav").c_str(), reel);
    std::fclose(idx);
    std::printf("reel %.1f s, normalised by %.2f dB\n", reel.L.size() / SR, 20 * std::log10(ng));
    return 0;
}
