#!/usr/bin/env python3
"""
FRAKTOR (c) fiftONE3 — factory preset generator.

Writes Source/Presets/FactoryPresetData.cpp from the curated tables below.
Each category has a base voicing; every preset is that base plus its own
overrides. Values are PLAIN parameter values (dB, %, Hz, choice index or
"@Choice Text"). Unlisted parameters use their defaults.

NOTE: these presets were designed from the parameter ranges and the DSP
structure; they have not been auditioned yet because nothing has been built.
Voicing by ear is part of Phase 8/9 once a build is approved.

Usage:  python3 tools/generate_factory_presets.py
"""
import os

OFF = {"classic_on": 0, "tube_on": 0, "exp_on": 0}

def motion(dests, preset=-1, ch="a"):
    """dests: list of (target name, depth)"""
    d = {f"motion_{ch}_on": 1}
    for i, (t, dep) in enumerate(dests, 1):
        d[f"motion_{ch}_d{i}_target"] = "@" + t
        d[f"motion_{ch}_d{i}_depth"] = dep
    return d, preset

CATS = []

def cat(name, base, presets):
    CATS.append((name, base, presets))

# ---------------------------------------------------------------- categories
cat("Classic Distortion", {**OFF, "classic_on": 1, "route_mode": "@Serial"}, [
    ("Crunch Box",        {"classic_algo": "@Overdrive", "classic_drive": 45, "classic_tone": 55}),
    ("Hard Edge",         {"classic_algo": "@Hard Clip", "classic_drive": 55, "classic_clipping": 60}),
    ("Diode Pair",        {"classic_algo": "@Diode Clip", "classic_drive": 50, "classic_clipping": 40}),
    ("Transistor Grit",   {"classic_algo": "@Transistor", "classic_drive": 50, "classic_bias": 20}),
    ("Soft Knee Warm",    {"classic_algo": "@Soft Clip", "classic_drive": 30, "classic_clipping": 25}),
    ("Asymmetric Bite",   {"classic_algo": "@Hard Clip", "classic_drive": 48, "classic_symmetry": 45}),
    ("Presence Push",     {"classic_algo": "@Overdrive", "classic_drive": 40, "classic_presence": 80}),
    ("Pre-Emphasis Rasp", {"classic_algo": "@Diode Clip", "classic_drive": 60, "classic_preemph": 9, "classic_postemph": -9}),
    ("Shaper Curve",      {"classic_algo": "@Wave Shaper", "classic_drive": 45, "classic_symmetry": 50, "classic_clipping": 60}),
])
cat("Analog Saturation", {**OFF, "classic_on": 1, "tube_on": 1, "route_mode": "@Serial", "classic_mix": 60}, [
    ("Console Glue",      {"classic_algo": "@Soft Clip", "classic_drive": 15, "tube_drive": 15, "tube_warmth": 60}),
    ("Tape-ish Warmth",   {"classic_algo": "@Soft Clip", "classic_drive": 20, "tube_algo": "@Transformer", "tube_drive": 25}),
    ("Subtle Sparkle",    {"classic_algo": "@Soft Clip", "classic_drive": 12, "classic_presence": 65, "tube_drive": 10}),
    ("Thick Bus",         {"classic_algo": "@Transistor", "classic_drive": 20, "tube_drive": 20, "tube_lowsat": 65}),
    ("Silk Edge",         {"classic_algo": "@Soft Clip", "classic_drive": 25, "classic_clipping": 15, "tube_highsat": 40}),
    ("Analog Air",        {"classic_drive": 10, "classic_tone": 62, "tube_drive": 12, "tube_warmth": 40}),
    ("Rich Mids",         {"classic_algo": "@Overdrive", "classic_drive": 18, "tube_drive": 22}),
    ("Gentle Push",       {"classic_drive": 22, "tube_drive": 18, "tube_sag": 20}),
])
cat("Tube", {**OFF, "tube_on": 1, "route_mode": "@Serial"}, [
    ("Clean Triode",      {"tube_algo": "@Triode", "tube_drive": 20}),
    ("Hot Triode",        {"tube_algo": "@Triode", "tube_drive": 60, "tube_harmonics": 70}),
    ("Pentode Power",     {"tube_algo": "@Pentode", "tube_drive": 55, "tube_sag": 45}),
    ("Sagging Amp",       {"tube_algo": "@Pentode", "tube_drive": 65, "tube_sag": 80}),
    ("Cold Bias",         {"tube_algo": "@Triode", "tube_drive": 45, "tube_bias": -60, "tube_harmonics": 80}),
    ("Vari-Mu Squeeze",   {"tube_algo": "@Tube Compression", "tube_drive": 50, "tube_harmonics": 40}),
    ("Warm Preamp",       {"tube_algo": "@Triode", "tube_drive": 35, "tube_warmth": 75}),
    ("Bright Tube",       {"tube_algo": "@Triode", "tube_drive": 40, "tube_highsat": 75, "tube_warmth": 30}),
    ("Push-Pull Crunch",  {"tube_algo": "@Pentode", "tube_drive": 70, "tube_harmonics": 30}),
])
cat("Transformer", {**OFF, "tube_on": 1, "tube_algo": "@Transformer", "route_mode": "@Serial"}, [
    ("Iron Low End",      {"tube_drive": 40, "tube_lowsat": 75}),
    ("Output Iron",       {"tube_drive": 30, "tube_harmonics": 40}),
    ("Saturated Core",    {"tube_drive": 70, "tube_harmonics": 70}),
    ("Hysteresis Smear",  {"tube_drive": 55, "tube_harmonics": 100}),
    ("Broadcast Iron",    {"tube_drive": 35, "tube_highsat": 30, "tube_warmth": 65}),
    ("Bass Transformer",  {"tube_drive": 50, "tube_lowsat": 90, "tube_highsat": 25}),
    ("Light Iron",        {"tube_drive": 18, "tube_mix": 70}),
    ("Core Overload",     {"tube_drive": 90, "tube_sag": 50}),
])
cat("Fuzz", {**OFF, "classic_on": 1, "classic_algo": "@Fuzz", "route_mode": "@Serial", "global_highcut": 8000}, [
    ("Classic Fuzz",      {"classic_drive": 70}),
    ("Starved Fuzz",      {"classic_drive": 75, "classic_bias": -60}),
    ("Octave Fuzz",       {"classic_drive": 70, "classic_symmetry": 80}),
    ("Velcro Gate",       {"classic_drive": 80, "classic_bias": -85}),
    ("Wall Of Fuzz",      {"classic_drive": 95, "classic_clipping": 70, "classic_tone": 40}),
    ("Fuzz Into Tube",    {"classic_drive": 65, "tube_on": 1, "tube_drive": 40}),
    ("Bright Buzz",       {"classic_drive": 70, "classic_presence": 85}),
    ("Muffled Fuzz",      {"classic_drive": 75, "classic_tone": 20, "classic_presence": 30}),
])
cat("Experimental", {"exp_on": 1, "classic_drive": 20, "tube_drive": 20}, [
    ("Folded Space",      {"wave_on": 1, "wave_fold": 60, "spec_on": 1, "spec_blur": 40}),
    ("Metal Shift",       {"freq_on": 1, "freq_shift": 140, "freq_feedback": 40}),
    ("Chaos Filter",      {"chaos_on": 1, "chaos_type": "@Lorenz", "chaos_amount": 70, "chaos_depth": 60}),
    ("Granular Fold",     {"gran_on": 1, "gran_density": 60, "wave_on": 1, "wave_algo": "@Multi-Fold"}),
    ("Dynamic Bits",      {"dyn_on": 1, "dyn_mode": "@Dynamic Bit Reduction", "dyn_drivemod": 90}),
    ("Phase Ghost",       {"st_on": 1, "st_phase": 70, "st_shift": 6, "spec_on": 1, "spec_smear": 50}),
    ("Inharmonic Stretch",{"freq_on": 1, "freq_algo": "@Harmonic Stretch", "freq_depth": 80}),
    ("Spectral Multiply", {"freq_on": 1, "freq_algo": "@Spectral Distortion", "freq_depth": 60}),
    ("Feedback Fold",     {"fb_on": 1, "fb_amount": 60, "wave_on": 1, "wave_feedback": 40}),
])
cat("Digital Destruction", {**OFF, "exp_on": 1, "digi_on": 1, "route_mode": "@Serial"}, [
    ("8-Bit Console",     {"digi_bits": 8, "digi_rate": 22050}),
    ("Low-Fi Sampler",    {"digi_bits": 12, "digi_rate": 11025, "digi_alias": 60}),
    ("Crushed Bits",      {"digi_bits": 4, "digi_quant": 40}),
    ("Jitter Clock",      {"digi_rate": 8000, "digi_jitter": 70}),
    ("Digital Failure",   {"digi_failure": 60, "digi_hold": 40}),
    ("Mu-Law Grit",       {"digi_bits": 6, "digi_quant": 90}),
    ("Aliased Air",       {"digi_rate": 4000, "digi_alias": 100, "digi_mix": 50}),
    ("Noisy Converter",   {"digi_bits": 10, "digi_noise": 50, "digi_clip": 40}),
    ("Stuck Buffer",      {"digi_hold": 80, "digi_bits": 14}),
])
cat("Granular", {**OFF, "exp_on": 1, "gran_on": 1, "route_mode": "@Serial"}, [
    ("Grain Cloud",       {"gran_size": 120, "gran_density": 70, "gran_posrand": 60, "gran_spread": 90}),
    ("Micro Grains",      {"gran_size": 8, "gran_density": 90, "gran_posrand": 20}),
    ("Reverse Rain",      {"gran_size": 150, "gran_reverse": 80, "gran_density": 60}),
    ("Octave Scatter",    {"gran_size": 90, "gran_scatter": 60, "gran_density": 55}),
    ("Frozen Moment",     {"gran_freeze": 1, "gran_size": 200, "gran_density": 70}),
    ("Texture Drift",     {"gran_texture": 1, "gran_size": 250, "gran_density": 65, "gran_posrand": 40}),
    ("Repeating Grains",  {"gran_repeat": 80, "gran_size": 60, "gran_density": 60}),
    ("Pitch Smear",       {"gran_pitchrand": 40, "gran_size": 180, "gran_feedback": 40}),
    ("Grain Feedback",    {"gran_feedback": 70, "gran_size": 100, "gran_density": 50}),
])
cat("Spectral", {**OFF, "exp_on": 1, "spec_on": 1, "route_mode": "@Serial"}, [
    ("Spectral Freeze",   {"spec_freeze": 1, "spec_fftsize": "@4096"}),
    ("Smeared Air",       {"spec_smear": 75, "spec_blur": 30}),
    ("Blur Pad",          {"spec_blur": 80, "spec_smear": 50, "spec_fftsize": "@4096"}),
    ("Octave Up Ghost",   {"spec_shift": 12, "spec_mix": 50}),
    ("Sub Shift",         {"spec_shift": -12, "spec_mix": 60}),
    ("Sparse Gate",       {"spec_density": 20}),
    ("Random Phase",      {"spec_random": 60}),
    ("Spectral Echo",     {"spec_feedback": 70, "spec_smear": 40}),
    ("Robot Bins",        {"spec_fftsize": "@512", "spec_density": 35, "spec_random": 20}),
])
cat("Industrial", {"exp_on": 1, "classic_algo": "@Hard Clip", "classic_drive": 55, "route_mode": "@Serial"}, [
    ("Factory Floor",     {"freq_on": 1, "freq_algo": "@Ring Mod", "freq_frequency": 90}),
    ("Steel Press",       {"digi_on": 1, "digi_bits": 6, "fb_on": 1, "fb_amount": 50}),
    ("Rusted Machine",    {"chaos_on": 1, "chaos_type": "@Sample & Hold", "chaos_target": "@Drive", "chaos_depth": 70}),
    ("Grinder",           {"wave_on": 1, "wave_algo": "@Wave Wrap", "wave_fold": 60}),
    ("Pneumatic",         {"temp_on": 1, "temp_mode": "@Retrigger", "temp_repeat": 70}),
    ("Power Line Hum",    {"freq_on": 1, "freq_algo": "@Amplitude Mod", "freq_frequency": 50, "freq_depth": 80}),
    ("Metal Resonance",   {"fb_on": 1, "fb_amount": 70, "fb_resonance": 70, "fb_delay": 4}),
    ("Broken Conveyor",   {"temp_on": 1, "temp_mode": "@Rhythmic Glitch", "digi_on": 1, "digi_failure": 40}),
])
cat("Cinematic", {"exp_on": 1, "classic_drive": 15, "tube_drive": 25, "route_mode": "@Hybrid"}, [
    ("Trailer Hit",       {"tube_algo": "@Pentode", "tube_drive": 60, "spec_on": 1, "spec_smear": 40}),
    ("Dark Drone",        {"spec_on": 1, "spec_freeze": 1, "spec_blur": 60, "global_highcut": 6000}),
    ("Rising Tension",    {**motion([("Classic Drive", 70), ("Wave Fold Amount", 60)], 1)[0], "wave_on": 1, "__motion": 1}),
    ("Distant Storm",     {"gran_on": 1, "gran_size": 300, "gran_density": 40, "fb_on": 1, "fb_amount": 40}),
    ("Shimmer Ghost",     {"spec_on": 1, "spec_shift": 12, "spec_smear": 60, "spec_mix": 40}),
    ("Slow Breath",       {**motion([("Global Dry/Wet", -50), ("Spectral Blur", 60)], 9)[0], "spec_on": 1, "__motion": 9}),
    ("Abyss",             {"freq_on": 1, "freq_shift": -60, "freq_feedback": 50, "global_lowcut": 30}),
    ("Iron Sky",          {"tube_algo": "@Transformer", "tube_drive": 60, "st_on": 1, "st_width": 160}),
])
cat("Glitch", {**OFF, "exp_on": 1, "temp_on": 1, "route_mode": "@Serial"}, [
    ("Stutter Machine",   {"temp_mode": "@Micro Stutter", "temp_repeat": 60}),
    ("Buffer Repeat",     {"temp_mode": "@Buffer Repeat", "temp_repeat": 50, "temp_slice": "@1/8"}),
    ("Backwards Bits",    {"temp_mode": "@Reverse", "temp_repeat": 50, "digi_on": 1, "digi_bits": 8}),
    ("Time Freeze",       {"temp_mode": "@Time Freeze", "temp_repeat": 40}),
    ("Scrambler",         {"temp_mode": "@Time Scrambling", "temp_repeat": 70}),
    ("Random Slices",     {"temp_mode": "@Random Slice", "temp_repeat": 60, "temp_reverse": 30}),
    ("Rhythmic Glitch",   {"temp_mode": "@Rhythmic Glitch", "temp_repeat": 80, "temp_random": 70}),
    ("Gated Stabs",       {"temp_mode": "@Retrigger", "temp_gate": 40, "temp_stutter": "@4"}),
    ("Glitch Sequence",   {**motion([("Repeat Rate", 80), ("Bit Depth", -60)], 5)[0], "digi_on": 1, "__motion": 5}),
])
cat("Drums", {"classic_algo": "@Hard Clip", "route_mode": "@Parallel", "exp_on": 0}, [
    ("Drum Smash",        {"classic_drive": 60, "tube_drive": 40, "global_mix": 60}),
    ("Kick Thump",        {"tube_algo": "@Transformer", "tube_drive": 50, "tube_lowsat": 80, "classic_on": 0}),
    ("Snare Crack",       {"classic_algo": "@Diode Clip", "classic_drive": 55, "classic_presence": 75}),
    ("Room Crush",        {"tube_algo": "@Tube Compression", "tube_drive": 70, "classic_drive": 30}),
    ("Break Grit",        {"exp_on": 1, "digi_on": 1, "digi_bits": 10, "digi_rate": 26000}),
    ("Transient Fold",    {"exp_on": 1, "dyn_on": 1, "dyn_mode": "@Dynamic Fold", "dyn_transient": 80}),
    ("Parallel Punch",    {"classic_drive": 70, "classic_mix": 50, "tube_drive": 35}),
    ("Stutter Hats",      {"exp_on": 1, "temp_on": 1, "temp_mode": "@Micro Stutter", "temp_repeat": 30}),
])
cat("Bass", {"route_mode": "@Hybrid", "mb_on": 1, "mb_xlow": 150, "mb_low_engine": "@Tube", "mb_mid_engine": "@Classic", "mb_high_engine": "@Classic"}, [
    ("Bass Growl",        {"classic_algo": "@Overdrive", "classic_drive": 55, "tube_drive": 30}),
    ("Clean Sub, Dirty Top", {"mb_low_engine": "@Clean", "classic_algo": "@Fuzz", "classic_drive": 60}),
    ("Reese Fold",        {"exp_on": 1, "mb_mid_engine": "@Experimental", "wave_on": 1, "wave_fold": 45}),
    ("Tube Bass",         {"mb_on": 0, "tube_algo": "@Pentode", "tube_drive": 50, "classic_on": 0}),
    ("Iron Bass",         {"mb_low_engine": "@Tube", "tube_algo": "@Transformer", "tube_drive": 55}),
    ("Bit Bass",          {"exp_on": 1, "mb_high_engine": "@Experimental", "digi_on": 1, "digi_bits": 6}),
    ("Wobble Drive",      {**motion([("Classic Drive", 60), ("Global High Cut", -50)], 4)[0], "__motion": 4}),
    ("Saturated Low End", {"mb_low_drive": 6, "tube_drive": 45, "tube_lowsat": 75}),
])
cat("Synthesizers", {"route_mode": "@Serial", "exp_on": 1}, [
    ("Synth Edge",        {"classic_algo": "@Soft Clip", "classic_drive": 40}),
    ("Folded Lead",       {"wave_on": 1, "wave_fold": 55, "wave_algo": "@Wavefold"}),
    ("Chebyshev Pad",     {"wave_on": 1, "wave_algo": "@Chebyshev", "wave_density": 60, "wave_fold": 50}),
    ("Ring Pluck",        {"freq_on": 1, "freq_algo": "@Ring Mod", "freq_frequency": 440, "freq_mix": 50}),
    ("FM Grit",           {"freq_on": 1, "freq_algo": "@Audio-Rate FM", "freq_frequency": 330, "freq_depth": 60}),
    ("Wide Analog",       {"st_on": 1, "st_width": 150, "st_phase": 30, "tube_drive": 30}),
    ("Pulse Motion",      {**motion([("Wave Fold Amount", 70), ("Classic Tone", 40)], 0)[0], "wave_on": 1, "__motion": 0}),
    ("Evolving Pad",      {**motion([("Spectral Blur", 60), ("Grain Density", 50)], 6)[0], "spec_on": 1, "gran_on": 1, "__motion": 6}),
    ("Polymorph",         {**motion([("Wave Morph", 80), ("Frequency Shift", 40)], 7)[0], "wave_on": 1, "freq_on": 1, "__motion": 7}),
])
cat("Guitars", {**OFF, "classic_on": 1, "tube_on": 1, "route_mode": "@Serial", "global_highcut": 7000, "global_lowcut": 70}, [
    ("Blues Breaker",     {"classic_algo": "@Overdrive", "classic_drive": 35, "tube_algo": "@Triode", "tube_drive": 40}),
    ("Plexi Stack",       {"classic_algo": "@Overdrive", "classic_drive": 20, "tube_algo": "@Pentode", "tube_drive": 70, "tube_sag": 50}),
    ("Fuzz Face",         {"classic_algo": "@Fuzz", "classic_drive": 70, "tube_drive": 25}),
    ("High Gain Rhythm",  {"classic_algo": "@Diode Clip", "classic_drive": 70, "tube_algo": "@Pentode", "tube_drive": 60, "global_lowcut": 80}),
    ("Edge Of Breakup",   {"classic_algo": "@Soft Clip", "classic_drive": 20, "tube_drive": 45}),
    ("Doom Sludge",       {"classic_algo": "@Fuzz", "classic_drive": 90, "classic_tone": 25, "tube_drive": 60}),
    ("Glass Clean",       {"classic_on": 0, "tube_drive": 15, "tube_highsat": 60}),
    ("Lead Sustain",      {"classic_algo": "@Transistor", "classic_drive": 60, "tube_algo": "@Tube Compression", "tube_drive": 50}),
])
cat("Sound Design", {"exp_on": 1, "route_mode": "@Custom", "route_link2": "@From Input"}, [
    ("Alien Radio",       {"freq_on": 1, "freq_shift": 300, "digi_on": 1, "digi_rate": 6000}),
    ("Creature Voice",    {"freq_on": 1, "freq_algo": "@Spectral Distortion", "chaos_on": 1, "chaos_type": "@Chaotic"}),
    ("Black Hole",        {"spec_on": 1, "spec_shift": -24, "spec_feedback": 60, "fb_on": 1, "fb_amount": 50}),
    ("Glass Shards",      {"gran_on": 1, "gran_size": 15, "gran_scatter": 70, "freq_on": 1, "freq_algo": "@Ring Mod"}),
    ("Broken Robot",      {**motion([("Bit Depth", -70), ("Sample Rate", -60)], 3)[0], "digi_on": 1, "__motion": 3}),
    ("Lorenz Machine",    {"chaos_on": 1, "chaos_type": "@Lorenz", "chaos_target": "@Pan", "chaos_amount": 90}),
    ("Stereo Tear",       {"st_on": 1, "st_shift": 20, "st_cross": 60, "st_width": 180}),
    ("Infinite Rise",     {**motion([("Frequency Shift", 80), ("Global Dry/Wet", 40)], 8)[0], "freq_on": 1, "__motion": 8}),
    ("Feedback Organism", {"fb_on": 1, "fb_amount": 85, "fb_modulation": 60, "fb_resonance": 40, "fb_stereo": 50}),
])
cat("Master Bus", {**OFF, "tube_on": 1, "route_mode": "@Serial", "global_limiter": 1, "global_ceiling": -0.3}, [
    ("Mix Glue",          {"tube_drive": 12, "tube_warmth": 55}),
    ("Transformer Bus",   {"tube_algo": "@Transformer", "tube_drive": 20}),
    ("Gentle Compressor", {"tube_algo": "@Tube Compression", "tube_drive": 20, "tube_harmonics": 20}),
    ("Wide Master",       {"tube_drive": 10, "global_width": 125}),
    ("Warm Master",       {"tube_drive": 15, "tube_warmth": 70, "global_tone": -15}),
    ("Bright Master",     {"tube_drive": 12, "tube_warmth": 35, "global_tone": 15}),
    ("Loud & Safe",       {"tube_drive": 30, "global_output": 3, "global_ceiling": -1}),
    ("Multiband Polish",  {"mb_on": 1, "mb_low_engine": "@Tube", "mb_mid_engine": "@Clean", "mb_high_engine": "@Tube", "tube_drive": 18}),
])

# ---------------------------------------------------------------- emit
def esc(s): return s.replace("\\", "\\\\").replace('"', '\\"')

def main():
    out = []
    total = 0
    for name, base, presets in CATS:
        for pname, ov in presets:
            d = dict(base); d.update(ov)
            mp = d.pop("__motion", -1)
            kv = ";".join(f"{k}={v}" for k, v in d.items())
            out.append(f'    {{ "{esc(pname)}", "{esc(name)}", "{esc(kv)}", {mp} }},')
            total += 1
    assert total >= 150, total
    here = os.path.dirname(os.path.abspath(__file__))
    path = os.path.join(here, "..", "Source", "Presets", "FactoryPresetData.cpp")
    with open(path, "w") as f:
        f.write("// FRAKTOR — (c) fiftONE3 — FactoryPresetData.cpp\n")
        f.write("// GENERATED by tools/generate_factory_presets.py — do not edit by hand.\n")
        f.write('#include "FactoryPresets.h"\n\nnamespace fraktor\n{\n\n')
        f.write("static const FactoryPreset kFactoryPresets[] = {\n")
        f.write("\n".join(out))
        f.write("\n};\n\n")
        f.write("int numFactoryPresets() noexcept { return static_cast<int>(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0])); }\n")
        f.write("const FactoryPreset& factoryPreset(int i) noexcept { return kFactoryPresets[i]; }\n\n")
        f.write("} // namespace fraktor\n")
    print(f"wrote {total} presets in {len(CATS)} categories -> {os.path.normpath(path)}")

if __name__ == "__main__":
    main()
