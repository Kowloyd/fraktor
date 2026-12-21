// =============================================================================
//  FRAKTOR — Advanced Distortion, Saturation & Sound Destruction Processor
//  (c) fiftONE3
//
//  ParamTable.h
//  Single source of truth for every automatable parameter.
//
//  RULES (do not break — DAW projects depend on them):
//    * Parameter string IDs are permanent. Never rename or delete one.
//    * New parameters are appended at the END of a group or of the list.
//    * Choice lists are append-only (existing indices keep their meaning).
//    * The mod-target list (built from the "mod" column) is append-only too:
//      only mark NEW parameters as modulatable at the end of the table, or
//      the stored destination indices of old projects will shift.
//
//  This header is pure C++17 and has no JUCE dependency, so the DSP core and
//  the tests can use it directly.
// =============================================================================
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

namespace fraktor
{

enum class ParamKind { F, I, B, C };      // Float, Int, Bool, Choice

constexpr float NS = -1.0e9f;              // "no skew" marker for the centre column

// Columns: X(enum, "id", "Name", kind, min, max, default, skewCentre, "choices", modulatable)
// -----------------------------------------------------------------------------
#define FRAKTOR_DIVISIONS "1/1|1/2|1/2 D|1/2 T|1/4|1/4 D|1/4 T|1/8|1/8 D|1/8 T|1/16|1/16 D|1/16 T|1/32|1/32 T"
#define FRAKTOR_MODTARGETS "@MODTARGETS"

#define FRAKTOR_GLOBAL_PARAMS(X) \
    X(GlobalInput,       "global_input",       "Global Input",        F, -24.f, 24.f, 0.f,    NS, "", 1) \
    X(GlobalOutput,      "global_output",      "Global Output",       F, -24.f, 24.f, 0.f,    NS, "", 1) \
    X(GlobalMix,         "global_mix",         "Global Dry/Wet",      F, 0.f, 100.f, 100.f,   NS, "", 1) \
    X(GlobalTone,        "global_tone",        "Global Tone",         F, -100.f, 100.f, 0.f,  NS, "", 1) \
    X(GlobalLowCut,      "global_lowcut",      "Global Low Cut",      F, 10.f, 1000.f, 10.f,  100.f, "", 1) \
    X(GlobalHighCut,     "global_highcut",     "Global High Cut",     F, 1000.f, 22000.f, 22000.f, 6000.f, "", 1) \
    X(GlobalWidth,       "global_width",       "Global Width",        F, 0.f, 200.f, 100.f,   NS, "", 1) \
    X(GlobalCeiling,     "global_ceiling",     "Output Ceiling",      F, -24.f, 0.f, -0.3f,   NS, "", 0) \
    X(GlobalLimiter,     "global_limiter",     "Output Limiter",      B, 0.f, 1.f, 1.f,       NS, "", 0) \
    X(GlobalBypass,      "global_bypass",      "Global Bypass",       B, 0.f, 1.f, 0.f,       NS, "", 0) \
    X(GlobalAutoGain,    "global_autogain",    "Auto Gain",           B, 0.f, 1.f, 0.f,       NS, "", 0) \
    X(GlobalDelta,       "global_delta",       "Delta Monitoring",    B, 0.f, 1.f, 0.f,       NS, "", 0) \
    X(GlobalOversampling,"global_oversampling","Oversampling",        C, 0.f, 4.f, 1.f,       NS, "1x|2x|4x|8x|16x", 0) \
    X(GlobalEco,         "global_eco",         "Eco CPU Mode",        B, 0.f, 1.f, 0.f,       NS, "", 0)

#define FRAKTOR_CLASSIC_PARAMS(X) \
    X(ClassicOn,        "classic_on",        "Classic On",          B, 0.f, 1.f, 1.f,     NS, "", 0) \
    X(ClassicAlgo,      "classic_algo",      "Classic Algorithm",   C, 0.f, 6.f, 4.f,     NS, "Soft Clip|Hard Clip|Diode Clip|Transistor|Overdrive|Fuzz|Wave Shaper", 0) \
    X(ClassicInput,     "classic_input",     "Classic Input",       F, -24.f, 24.f, 0.f,  NS, "", 1) \
    X(ClassicDrive,     "classic_drive",     "Classic Drive",       F, 0.f, 100.f, 35.f,  NS, "", 1) \
    X(ClassicBias,      "classic_bias",      "Classic Bias",        F, -100.f, 100.f, 0.f,NS, "", 1) \
    X(ClassicSymmetry,  "classic_symmetry",  "Classic Symmetry",    F, -100.f, 100.f, 0.f,NS, "", 1) \
    X(ClassicClipping,  "classic_clipping",  "Classic Clipping",    F, 0.f, 100.f, 50.f,  NS, "", 1) \
    X(ClassicTone,      "classic_tone",      "Classic Tone",        F, 0.f, 100.f, 50.f,  NS, "", 1) \
    X(ClassicPresence,  "classic_presence",  "Classic Presence",    F, 0.f, 100.f, 50.f,  NS, "", 1) \
    X(ClassicPreEmph,   "classic_preemph",   "Classic Pre-Emphasis",F, -12.f, 12.f, 0.f,  NS, "", 1) \
    X(ClassicPostEmph,  "classic_postemph",  "Classic Post-Emphasis",F,-12.f, 12.f, 0.f,  NS, "", 1) \
    X(ClassicOutput,    "classic_output",    "Classic Output",      F, -24.f, 24.f, 0.f,  NS, "", 1) \
    X(ClassicMix,       "classic_mix",       "Classic Mix",         F, 0.f, 100.f, 100.f, NS, "", 1)

#define FRAKTOR_TUBE_PARAMS(X) \
    X(TubeOn,           "tube_on",           "Tube On",             B, 0.f, 1.f, 1.f,     NS, "", 0) \
    X(TubeAlgo,         "tube_algo",         "Tube Algorithm",      C, 0.f, 3.f, 0.f,     NS, "Triode|Pentode|Transformer|Tube Compression", 0) \
    X(TubeInput,        "tube_input",        "Tube Input",          F, -24.f, 24.f, 0.f,  NS, "", 1) \
    X(TubeDrive,        "tube_drive",        "Tube Drive",          F, 0.f, 100.f, 30.f,  NS, "", 1) \
    X(TubeBias,         "tube_bias",         "Tube Bias",           F, -100.f, 100.f, 0.f,NS, "", 1) \
    X(TubeHarmonics,    "tube_harmonics",    "Tube Harmonics",      F, 0.f, 100.f, 50.f,  NS, "", 1) \
    X(TubeSag,          "tube_sag",          "Tube Sag",            F, 0.f, 100.f, 30.f,  NS, "", 1) \
    X(TubeWarmth,       "tube_warmth",       "Tube Warmth",         F, 0.f, 100.f, 50.f,  NS, "", 1) \
    X(TubeLowSat,       "tube_lowsat",       "Tube Low Freq Saturation", F, 0.f, 100.f, 50.f, NS, "", 1) \
    X(TubeHighSat,      "tube_highsat",      "Tube High Freq Saturation",F, 0.f, 100.f, 50.f, NS, "", 1) \
    X(TubeOutput,       "tube_output",       "Tube Output",         F, -24.f, 24.f, 0.f,  NS, "", 1) \
    X(TubeMix,          "tube_mix",          "Tube Mix",            F, 0.f, 100.f, 100.f, NS, "", 1)

#define FRAKTOR_EXP_PARAMS(X) \
    X(ExpOn,            "exp_on",            "Experimental On",     B, 0.f, 1.f, 1.f,     NS, "", 0) \
    X(ExpInput,         "exp_input",         "Experimental Input",  F, -24.f, 24.f, 0.f,  NS, "", 1) \
    X(ExpDrive,         "exp_drive",         "Experimental Drive",  F, 0.f, 100.f, 0.f,   NS, "", 1) \
    X(ExpOutput,        "exp_output",        "Experimental Output", F, -24.f, 24.f, 0.f,  NS, "", 1) \
    X(ExpMix,           "exp_mix",           "Experimental Mix",    F, 0.f, 100.f, 100.f, NS, "", 1)

#define FRAKTOR_WAVE_PARAMS(X) \
    X(WaveOn,       "wave_on",       "Wave On",              B, 0.f, 1.f, 0.f,     NS, "", 0) \
    X(WaveAlgo,     "wave_algo",     "Wave Algorithm",       C, 0.f, 6.f, 0.f,     NS, "Wavefold|Multi-Fold|Wave Wrap|Asymmetric Fold|Dynamic Shaper|Polynomial|Chebyshev", 0) \
    X(WaveFold,     "wave_fold",     "Wave Fold Amount",     F, 0.f, 100.f, 40.f,  NS, "", 1) \
    X(WaveSymmetry, "wave_symmetry", "Wave Fold Symmetry",   F, -100.f, 100.f, 0.f,NS, "", 1) \
    X(WaveDrive,    "wave_drive",    "Wave Drive",           F, 0.f, 100.f, 30.f,  NS, "", 1) \
    X(WaveBias,     "wave_bias",     "Wave Bias",            F, -100.f, 100.f, 0.f,NS, "", 1) \
    X(WaveShape,    "wave_shape",    "Wave Shape",           F, 0.f, 100.f, 50.f,  NS, "", 1) \
    X(WaveDensity,  "wave_density",  "Wave Harmonic Density",F, 0.f, 100.f, 50.f,  NS, "", 1) \
    X(WaveFeedback, "wave_feedback", "Wave Feedback",        F, 0.f, 100.f, 0.f,   NS, "", 1) \
    X(WaveMorph,    "wave_morph",    "Wave Morph",           F, 0.f, 100.f, 0.f,   NS, "", 1) \
    X(WaveMix,      "wave_mix",      "Wave Mix",             F, 0.f, 100.f, 100.f, NS, "", 1) \
    X(WaveOutput,   "wave_output",   "Wave Output",          F, -24.f, 24.f, 0.f,  NS, "", 1)

#define FRAKTOR_FREQ_PARAMS(X) \
    X(FreqOn,        "freq_on",        "Frequency On",        B, 0.f, 1.f, 0.f,      NS, "", 0) \
    X(FreqAlgo,      "freq_algo",      "Frequency Algorithm", C, 0.f, 5.f, 0.f,      NS, "Frequency Shift|Ring Mod|Amplitude Mod|Audio-Rate FM|Harmonic Stretch|Spectral Distortion", 0) \
    X(FreqFrequency, "freq_frequency", "Frequency Carrier",   F, 1.f, 5000.f, 220.f, 300.f, "", 1) \
    X(FreqShift,     "freq_shift",     "Frequency Shift",     F, -2000.f, 2000.f, 0.f, NS, "", 1) \
    X(FreqRate,      "freq_rate",      "Frequency LFO Rate",  F, 0.01f, 20.f, 0.2f,  1.f, "", 1) \
    X(FreqDepth,     "freq_depth",     "Frequency Depth",     F, 0.f, 100.f, 50.f,   NS, "", 1) \
    X(FreqFeedback,  "freq_feedback",  "Frequency Feedback",  F, 0.f, 100.f, 0.f,    NS, "", 1) \
    X(FreqResonance, "freq_resonance", "Frequency Resonance", F, 0.f, 100.f, 0.f,    NS, "", 1) \
    X(FreqMix,       "freq_mix",       "Frequency Mix",       F, 0.f, 100.f, 100.f,  NS, "", 1) \
    X(FreqOutput,    "freq_output",    "Frequency Output",    F, -24.f, 24.f, 0.f,   NS, "", 1)

#define FRAKTOR_GRAN_PARAMS(X) \
    X(GranOn,        "gran_on",        "Granular On",              B, 0.f, 1.f, 0.f,    NS, "", 0) \
    X(GranSize,      "gran_size",      "Grain Size",               F, 1.f, 500.f, 80.f, 60.f, "", 1) \
    X(GranDensity,   "gran_density",   "Grain Density",            F, 0.f, 100.f, 50.f, NS, "", 1) \
    X(GranPosition,  "gran_position",  "Grain Position",           F, 0.f, 100.f, 20.f, NS, "", 1) \
    X(GranPosRand,   "gran_posrand",   "Grain Position Random",    F, 0.f, 100.f, 20.f, NS, "", 1) \
    X(GranPitchRand, "gran_pitchrand", "Grain Pitch Random",       F, 0.f, 100.f, 0.f,  NS, "", 1) \
    X(GranReverse,   "gran_reverse",   "Grain Reverse Probability",F, 0.f, 100.f, 0.f,  NS, "", 1) \
    X(GranFeedback,  "gran_feedback",  "Granular Feedback",        F, 0.f, 100.f, 0.f,  NS, "", 1) \
    X(GranSpread,    "gran_spread",    "Grain Stereo Spread",      F, 0.f, 100.f, 50.f, NS, "", 1) \
    X(GranFreeze,    "gran_freeze",    "Granular Freeze",          B, 0.f, 1.f, 0.f,    NS, "", 0) \
    X(GranScatter,   "gran_scatter",   "Grain Pitch Scatter",      F, 0.f, 100.f, 0.f,  NS, "", 1) \
    X(GranRepeat,    "gran_repeat",    "Grain Repetition",         F, 0.f, 100.f, 0.f,  NS, "", 1) \
    X(GranTexture,   "gran_texture",   "Texture Freeze",           B, 0.f, 1.f, 0.f,    NS, "", 0) \
    X(GranMix,       "gran_mix",       "Granular Mix",             F, 0.f, 100.f, 100.f,NS, "", 1) \
    X(GranOutput,    "gran_output",    "Granular Output",          F, -24.f, 24.f, 0.f, NS, "", 1)

#define FRAKTOR_DIGI_PARAMS(X) \
    X(DigiOn,       "digi_on",       "Digital On",           B, 0.f, 1.f, 0.f,        NS, "", 0) \
    X(DigiBits,     "digi_bits",     "Bit Depth",            F, 1.f, 24.f, 12.f,      NS, "", 1) \
    X(DigiRate,     "digi_rate",     "Sample Rate",          F, 100.f, 48000.f, 48000.f, 8000.f, "", 1) \
    X(DigiQuant,    "digi_quant",    "Quantization Curve",   F, 0.f, 100.f, 0.f,      NS, "", 1) \
    X(DigiJitter,   "digi_jitter",   "Jitter",               F, 0.f, 100.f, 0.f,      NS, "", 1) \
    X(DigiNoise,    "digi_noise",    "Noise Injection",      F, 0.f, 100.f, 0.f,      NS, "", 1) \
    X(DigiAlias,    "digi_alias",    "Aliasing",             F, 0.f, 100.f, 100.f,    NS, "", 1) \
    X(DigiClip,     "digi_clip",     "Digital Clipping",     F, 0.f, 100.f, 0.f,      NS, "", 1) \
    X(DigiHold,     "digi_hold",     "Sample Hold Glitch",   F, 0.f, 100.f, 0.f,      NS, "", 1) \
    X(DigiFailure,  "digi_failure",  "Digital Failure",      F, 0.f, 100.f, 0.f,      NS, "", 1) \
    X(DigiMix,      "digi_mix",      "Digital Mix",          F, 0.f, 100.f, 100.f,    NS, "", 1) \
    X(DigiOutput,   "digi_output",   "Digital Output",       F, -24.f, 24.f, 0.f,     NS, "", 1)

#define FRAKTOR_SPEC_PARAMS(X) \
    X(SpecOn,       "spec_on",       "Spectral On",          B, 0.f, 1.f, 0.f,    NS, "", 0) \
    X(SpecFftSize,  "spec_fftsize",  "FFT Size",             C, 0.f, 4.f, 3.f,    NS, "256|512|1024|2048|4096", 0) \
    X(SpecDensity,  "spec_density",  "Spectral Density",     F, 0.f, 100.f, 100.f,NS, "", 1) \
    X(SpecBlur,     "spec_blur",     "Spectral Blur",        F, 0.f, 100.f, 0.f,  NS, "", 1) \
    X(SpecSmear,    "spec_smear",    "Spectral Smear",       F, 0.f, 100.f, 0.f,  NS, "", 1) \
    X(SpecShift,    "spec_shift",    "Spectral Shift",       F, -24.f, 24.f, 0.f, NS, "", 1) \
    X(SpecFreeze,   "spec_freeze",   "Spectral Freeze",      B, 0.f, 1.f, 0.f,    NS, "", 0) \
    X(SpecRandom,   "spec_random",   "Spectral Random",      F, 0.f, 100.f, 0.f,  NS, "", 1) \
    X(SpecFeedback, "spec_feedback", "Spectral Feedback",    F, 0.f, 100.f, 0.f,  NS, "", 1) \
    X(SpecMix,      "spec_mix",      "Spectral Mix",         F, 0.f, 100.f, 100.f,NS, "", 1) \
    X(SpecOutput,   "spec_output",   "Spectral Output",      F, -24.f, 24.f, 0.f, NS, "", 1)

#define FRAKTOR_DYN_PARAMS(X) \
    X(DynOn,         "dyn_on",         "Dynamic On",             B, 0.f, 1.f, 0.f,      NS, "", 0) \
    X(DynMode,       "dyn_mode",       "Dynamic Mode",           C, 0.f, 3.f, 0.f,      NS, "Dynamic Drive|Dynamic Bias|Dynamic Fold|Dynamic Bit Reduction", 0) \
    X(DynAttack,     "dyn_attack",     "Dynamic Attack",         F, 0.1f, 100.f, 5.f,   10.f, "", 1) \
    X(DynRelease,    "dyn_release",    "Dynamic Release",        F, 5.f, 1000.f, 120.f, 100.f, "", 1) \
    X(DynSensitivity,"dyn_sensitivity","Dynamic Sensitivity",    F, 0.f, 100.f, 50.f,   NS, "", 1) \
    X(DynThreshold,  "dyn_threshold",  "Dynamic Threshold",      F, -60.f, 0.f, -24.f,  NS, "", 1) \
    X(DynDriveMod,   "dyn_drivemod",   "Dynamic Drive Modulation",F,-100.f, 100.f, 50.f,NS, "", 1) \
    X(DynTransient,  "dyn_transient",  "Dynamic Transient Amount",F,-100.f, 100.f, 0.f, NS, "", 1) \
    X(DynMix,        "dyn_mix",        "Dynamic Mix",            F, 0.f, 100.f, 100.f,  NS, "", 1) \
    X(DynOutput,     "dyn_output",     "Dynamic Output",         F, -24.f, 24.f, 0.f,   NS, "", 1)

#define FRAKTOR_FB_PARAMS(X) \
    X(FbOn,         "fb_on",         "Feedback On",           B, 0.f, 1.f, 0.f,       NS, "", 0) \
    X(FbAmount,     "fb_amount",     "Feedback Amount",       F, 0.f, 100.f, 30.f,    NS, "", 1) \
    X(FbTone,       "fb_tone",       "Feedback Tone",         F, -100.f, 100.f, 0.f,  NS, "", 1) \
    X(FbDelay,      "fb_delay",      "Feedback Delay",        F, 0.1f, 1000.f, 20.f,  50.f, "", 1) \
    X(FbResonance,  "fb_resonance",  "Feedback Resonance",    F, 0.f, 100.f, 0.f,     NS, "", 1) \
    X(FbDamping,    "fb_damping",    "Feedback Damping",      F, 0.f, 100.f, 30.f,    NS, "", 1) \
    X(FbStereo,     "fb_stereo",     "Stereo Feedback",       F, 0.f, 100.f, 0.f,     NS, "", 1) \
    X(FbModulation, "fb_modulation", "Modulated Feedback",    F, 0.f, 100.f, 0.f,     NS, "", 1) \
    X(FbCross,      "fb_cross",      "Cross-Engine Feedback", F, 0.f, 100.f, 0.f,     NS, "", 1) \
    X(FbMix,        "fb_mix",        "Feedback Mix",          F, 0.f, 100.f, 100.f,   NS, "", 1) \
    X(FbOutput,     "fb_output",     "Feedback Output",       F, -24.f, 24.f, 0.f,    NS, "", 1)

#define FRAKTOR_TEMP_PARAMS(X) \
    X(TempOn,       "temp_on",       "Temporal On",           B, 0.f, 1.f, 0.f,     NS, "", 0) \
    X(TempMode,     "temp_mode",     "Temporal Mode",         C, 0.f, 7.f, 0.f,     NS, "Micro Stutter|Buffer Repeat|Reverse|Time Freeze|Retrigger|Time Scrambling|Random Slice|Rhythmic Glitch", 0) \
    X(TempSync,     "temp_sync",     "Temporal Sync",         B, 0.f, 1.f, 1.f,     NS, "", 0) \
    X(TempSlice,    "temp_slice",    "Slice Size (Sync)",     C, 0.f, 6.f, 2.f,     NS, "1/64|1/32|1/16|1/8|1/4|1/2|1 Bar", 0) \
    X(TempSliceMs,  "temp_slicems",  "Slice Size (Free)",     F, 5.f, 2000.f, 125.f,150.f, "", 1) \
    X(TempRepeat,   "temp_repeat",   "Repeat Rate",           F, 0.f, 100.f, 50.f,  NS, "", 1) \
    X(TempReverse,  "temp_reverse",  "Reverse Probability",   F, 0.f, 100.f, 0.f,   NS, "", 1) \
    X(TempStutter,  "temp_stutter",  "Stutter Rate",          C, 0.f, 7.f, 3.f,     NS, "1|2|3|4|6|8|12|16", 0) \
    X(TempRandom,   "temp_random",   "Temporal Random",       F, 0.f, 100.f, 30.f,  NS, "", 1) \
    X(TempGate,     "temp_gate",     "Gate Length",           F, 5.f, 100.f, 100.f, NS, "", 1) \
    X(TempMix,      "temp_mix",      "Temporal Mix",          F, 0.f, 100.f, 100.f, NS, "", 1) \
    X(TempOutput,   "temp_output",   "Temporal Output",       F, -24.f, 24.f, 0.f,  NS, "", 1)

#define FRAKTOR_STEREO_PARAMS(X) \
    X(StOn,       "st_on",       "Stereo On",              B, 0.f, 1.f, 0.f,      NS, "", 0) \
    X(StWidth,    "st_width",    "Stereo Width",           F, 0.f, 200.f, 100.f,  NS, "", 1) \
    X(StOffset,   "st_offset",   "Stereo L/R Offset",      F, -100.f, 100.f, 0.f, NS, "", 1) \
    X(StDrive,    "st_drive",    "Stereo Drive",           F, 0.f, 100.f, 30.f,   NS, "", 1) \
    X(StMsDrive,  "st_msdrive",  "Mid/Side Drive Balance", F, -100.f, 100.f, 0.f, NS, "", 1) \
    X(StPhase,    "st_phase",    "Phase Modulation",       F, 0.f, 100.f, 0.f,    NS, "", 1) \
    X(StRate,     "st_rate",     "Phase Modulation Rate",  F, 0.01f, 10.f, 0.3f,  1.f, "", 1) \
    X(StShift,    "st_shift",    "Stereo Frequency Shift", F, 0.f, 50.f, 0.f,     5.f, "", 1) \
    X(StCross,    "st_cross",    "Channel Cross Feedback", F, 0.f, 100.f, 0.f,    NS, "", 1) \
    X(StMix,      "st_mix",      "Stereo Mix",             F, 0.f, 100.f, 100.f,  NS, "", 1) \
    X(StOutput,   "st_output",   "Stereo Output",          F, -24.f, 24.f, 0.f,   NS, "", 1)

#define FRAKTOR_CHAOS_PARAMS(X) \
    X(ChaosOn,         "chaos_on",         "Chaos On",          B, 0.f, 1.f, 0.f,      NS, "", 0) \
    X(ChaosType,       "chaos_type",       "Chaos Type",        C, 0.f, 4.f, 3.f,      NS, "Random|Sample & Hold|Chaotic|Lorenz|Logistic Map", 0) \
    X(ChaosTarget,     "chaos_target",     "Chaos Target",      C, 0.f, 3.f, 0.f,      NS, "Filter|Amplitude|Pan|Drive", 0) \
    X(ChaosAmount,     "chaos_amount",     "Chaos Amount",      F, 0.f, 100.f, 50.f,   NS, "", 1) \
    X(ChaosSpeed,      "chaos_speed",      "Chaos Speed",       F, 0.01f, 50.f, 1.f,   2.f, "", 1) \
    X(ChaosSmooth,     "chaos_smooth",     "Chaos Smoothness",  F, 0.f, 100.f, 50.f,   NS, "", 1) \
    X(ChaosComplexity, "chaos_complexity", "Chaos Complexity",  F, 0.f, 100.f, 50.f,   NS, "", 1) \
    X(ChaosProb,       "chaos_prob",       "Chaos Probability", F, 0.f, 100.f, 100.f,  NS, "", 1) \
    X(ChaosDepth,      "chaos_depth",      "Chaos Depth",       F, 0.f, 100.f, 50.f,   NS, "", 1) \
    X(ChaosSeed,       "chaos_seed",       "Chaos Seed",        I, 0.f, 9999.f, 1.f,   NS, "", 0) \
    X(ChaosLock,       "chaos_lock",       "Chaos Lock",        B, 0.f, 1.f, 0.f,      NS, "", 0) \
    X(ChaosMix,        "chaos_mix",        "Chaos Mix",         F, 0.f, 100.f, 100.f,  NS, "", 1) \
    X(ChaosOutput,     "chaos_output",     "Chaos Output",      F, -24.f, 24.f, 0.f,   NS, "", 1)

#define FRAKTOR_ROUTING_PARAMS(X) \
    X(RouteMode,        "route_mode",        "Routing Mode",        C, 0.f, 3.f, 2.f, NS, "Serial|Parallel|Hybrid|Custom", 0) \
    X(RouteOrder,       "route_order",       "Engine Order",        C, 0.f, 5.f, 0.f, NS, "Classic > Tube > Exp|Classic > Exp > Tube|Tube > Classic > Exp|Tube > Exp > Classic|Exp > Classic > Tube|Exp > Tube > Classic", 0) \
    X(RouteLink2,       "route_link2",       "Slot 2 Input",        C, 0.f, 1.f, 0.f, NS, "From Slot 1|From Input", 0) \
    X(RouteLink3,       "route_link3",       "Slot 3 Input",        C, 0.f, 2.f, 0.f, NS, "From Slot 2|From Slot 1|From Input", 0) \
    X(RouteLevelClassic,"route_level_classic","Classic Branch Level",F, -24.f, 12.f, 0.f, NS, "", 1) \
    X(RouteLevelTube,   "route_level_tube",  "Tube Branch Level",   F, -24.f, 12.f, 0.f, NS, "", 1) \
    X(RouteLevelExp,    "route_level_exp",   "Exp Branch Level",    F, -24.f, 12.f, 0.f, NS, "", 1)

#define FRAKTOR_BAND_PARAMS(X, BN, bn) \
    X(Band##BN##On,     "mb_" bn "_on",     "Band " #BN " On",     B, 0.f, 1.f, 1.f,    NS, "", 0) \
    X(Band##BN##Engine, "mb_" bn "_engine", "Band " #BN " Engine", C, 0.f, 4.f, 0.f,    NS, "Full Chain|Classic|Tube|Experimental|Clean", 0) \
    X(Band##BN##Drive,  "mb_" bn "_drive",  "Band " #BN " Drive",  F, -24.f, 24.f, 0.f, NS, "", 1) \
    X(Band##BN##Mix,    "mb_" bn "_mix",    "Band " #BN " Mix",    F, 0.f, 100.f, 100.f,NS, "", 1) \
    X(Band##BN##Output, "mb_" bn "_output", "Band " #BN " Output", F, -24.f, 24.f, 0.f, NS, "", 1) \
    X(Band##BN##Solo,   "mb_" bn "_solo",   "Band " #BN " Solo",   B, 0.f, 1.f, 0.f,    NS, "", 0) \
    X(Band##BN##Bypass, "mb_" bn "_bypass", "Band " #BN " Bypass", B, 0.f, 1.f, 0.f,    NS, "", 0)

#define FRAKTOR_MB_PARAMS(X) \
    X(MbOn,    "mb_on",    "Multiband On",         B, 0.f, 1.f, 0.f,        NS, "", 0) \
    X(MbXLow,  "mb_xlow",  "Crossover Low/Mid",    F, 20.f, 2000.f, 200.f,  200.f, "", 1) \
    X(MbXHigh, "mb_xhigh", "Crossover Mid/High",   F, 500.f, 16000.f, 3000.f, 3000.f, "", 1) \
    FRAKTOR_BAND_PARAMS(X, Low, "low") \
    FRAKTOR_BAND_PARAMS(X, Mid, "mid") \
    FRAKTOR_BAND_PARAMS(X, High, "high")

#define FRAKTOR_MOTION_DEST(X, CH, ch, N) \
    X(Motion##CH##D##N##Target, "motion_" ch "_d" #N "_target", "Motion " #CH " Dest " #N " Target", C, 0.f, 255.f, 0.f, NS, FRAKTOR_MODTARGETS, 0) \
    X(Motion##CH##D##N##Depth,  "motion_" ch "_d" #N "_depth",  "Motion " #CH " Dest " #N " Depth",  F, -100.f, 100.f, 0.f, NS, "", 0)

#define FRAKTOR_MOTION_CHANNEL(X, CH, ch, ON) \
    X(Motion##CH##On,        "motion_" ch "_on",        "Motion " #CH " On",              B, 0.f, 1.f, ON,      NS, "", 0) \
    X(Motion##CH##Steps,     "motion_" ch "_steps",     "Motion " #CH " Steps",           I, 1.f, 32.f, 16.f,   NS, "", 0) \
    X(Motion##CH##Sync,      "motion_" ch "_sync",      "Motion " #CH " Host Sync",       B, 0.f, 1.f, 1.f,     NS, "", 0) \
    X(Motion##CH##Rate,      "motion_" ch "_rate",      "Motion " #CH " Rate",            C, 0.f, 14.f, 7.f,    NS, FRAKTOR_DIVISIONS, 0) \
    X(Motion##CH##Hz,        "motion_" ch "_hz",        "Motion " #CH " Free Rate",       F, 0.05f, 40.f, 4.f,  4.f, "", 0) \
    X(Motion##CH##Phase,     "motion_" ch "_phase",     "Motion " #CH " Phase",           F, 0.f, 100.f, 0.f,   NS, "", 0) \
    X(Motion##CH##Swing,     "motion_" ch "_swing",     "Motion " #CH " Swing",           F, 0.f, 100.f, 0.f,   NS, "", 0) \
    X(Motion##CH##Shape,     "motion_" ch "_shape",     "Motion " #CH " Shape",           C, 0.f, 12.f, 0.f,    NS, "Step|Sine|Triangle|Square|Saw|Exponential|Logarithmic|Pulse|Random|Sample & Hold|Smooth Random|Custom Curve|Step Envelope", 0) \
    X(Motion##CH##Smooth,    "motion_" ch "_smooth",    "Motion " #CH " Smoothing",       F, 0.f, 100.f, 30.f,  NS, "", 0) \
    X(Motion##CH##Humanize,  "motion_" ch "_humanize",  "Motion " #CH " Humanize",        F, 0.f, 100.f, 0.f,   NS, "", 0) \
    X(Motion##CH##Prob,      "motion_" ch "_prob",      "Motion " #CH " Probability",     F, 0.f, 100.f, 100.f, NS, "", 0) \
    X(Motion##CH##Env,       "motion_" ch "_env",       "Motion " #CH " Accel/Decel Mode",C, 0.f, 6.f, 0.f,    NS, "Off|Linear Rise|Exponential Rise|Smooth Rise|Rise / Hold / Fall|Fall / Hold / Rise|Custom Curve", 0) \
    X(Motion##CH##EnvStart,  "motion_" ch "_envstart",  "Motion " #CH " Start Value",     F, 0.f, 100.f, 0.f,   NS, "", 0) \
    X(Motion##CH##EnvEnd,    "motion_" ch "_envend",    "Motion " #CH " End Value",       F, 0.f, 100.f, 100.f, NS, "", 0) \
    X(Motion##CH##Rise,      "motion_" ch "_rise",      "Motion " #CH " Rise Time",       F, 0.25f, 64.f, 4.f,  4.f, "", 0) \
    X(Motion##CH##Fall,      "motion_" ch "_fall",      "Motion " #CH " Fall Time",       F, 0.25f, 64.f, 4.f,  4.f, "", 0) \
    X(Motion##CH##Hold,      "motion_" ch "_hold",      "Motion " #CH " Hold Time",       F, 0.f, 64.f, 1.f,    4.f, "", 0) \
    X(Motion##CH##Curve,     "motion_" ch "_curve",     "Motion " #CH " Curve",           F, -100.f, 100.f, 0.f,NS, "", 0) \
    X(Motion##CH##Loop,      "motion_" ch "_loop",      "Motion " #CH " Loop",            B, 0.f, 1.f, 1.f,     NS, "", 0) \
    X(Motion##CH##Mutation,  "motion_" ch "_mutation",  "Motion " #CH " Mutation",        F, 0.f, 100.f, 0.f,   NS, "", 0) \
    X(Motion##CH##Evolve,    "motion_" ch "_evolve",    "Motion " #CH " Evolution Speed", F, 0.f, 100.f, 0.f,   NS, "", 0) \
    X(Motion##CH##Variation, "motion_" ch "_variation", "Motion " #CH " Pattern Variation",F,0.f, 100.f, 0.f,   NS, "", 0) \
    X(Motion##CH##RandDepth, "motion_" ch "_randdepth", "Motion " #CH " Random Depth",    F, 0.f, 100.f, 100.f, NS, "", 0) \
    X(Motion##CH##Lock,      "motion_" ch "_lock",      "Motion " #CH " Repeat Lock",     B, 0.f, 1.f, 0.f,     NS, "", 0) \
    X(Motion##CH##Seed,      "motion_" ch "_seed",      "Motion " #CH " Seed",            I, 0.f, 9999.f, 1.f,  NS, "", 0) \
    FRAKTOR_MOTION_DEST(X, CH, ch, 1) FRAKTOR_MOTION_DEST(X, CH, ch, 2) \
    FRAKTOR_MOTION_DEST(X, CH, ch, 3) FRAKTOR_MOTION_DEST(X, CH, ch, 4) \
    FRAKTOR_MOTION_DEST(X, CH, ch, 5) FRAKTOR_MOTION_DEST(X, CH, ch, 6) \
    FRAKTOR_MOTION_DEST(X, CH, ch, 7) FRAKTOR_MOTION_DEST(X, CH, ch, 8)

#define FRAKTOR_MOTION_PARAMS(X) \
    FRAKTOR_MOTION_CHANNEL(X, A, "a", 1.f) \
    FRAKTOR_MOTION_CHANNEL(X, B, "b", 0.f) \
    FRAKTOR_MOTION_CHANNEL(X, C, "c", 0.f) \
    FRAKTOR_MOTION_CHANNEL(X, D, "d", 0.f)

#define FRAKTOR_PARAM_LIST(X) \
    FRAKTOR_GLOBAL_PARAMS(X) FRAKTOR_CLASSIC_PARAMS(X) FRAKTOR_TUBE_PARAMS(X) FRAKTOR_EXP_PARAMS(X) \
    FRAKTOR_WAVE_PARAMS(X) FRAKTOR_FREQ_PARAMS(X) FRAKTOR_GRAN_PARAMS(X) FRAKTOR_DIGI_PARAMS(X) \
    FRAKTOR_SPEC_PARAMS(X) FRAKTOR_DYN_PARAMS(X) FRAKTOR_FB_PARAMS(X) FRAKTOR_TEMP_PARAMS(X) \
    FRAKTOR_STEREO_PARAMS(X) FRAKTOR_CHAOS_PARAMS(X) FRAKTOR_ROUTING_PARAMS(X) FRAKTOR_MB_PARAMS(X) \
    FRAKTOR_MOTION_PARAMS(X)

// -----------------------------------------------------------------------------
#define FRAKTOR_ENUM_X(e, id, name, kind, mn, mx, def, centre, choices, mod) e,
enum class PID : int { FRAKTOR_PARAM_LIST(FRAKTOR_ENUM_X) Count };
#undef FRAKTOR_ENUM_X

constexpr int kNumParams = static_cast<int>(PID::Count);
constexpr int idx(PID p) noexcept { return static_cast<int>(p); }

struct ParamSpec
{
    const char* id;
    const char* name;
    ParamKind   kind;
    float       min, max, def, centre;
    const char* choices;      // '|' separated, or "@MODTARGETS"
    bool        modulatable;

    bool hasSkew() const noexcept { return centre > min && centre < max; }
};

const ParamSpec& spec(PID p) noexcept;
const ParamSpec* allSpecs() noexcept;

// Normalisation identical to juce::NormalisableRange with setSkewForCentre().
float normalise(const ParamSpec& s, float plain) noexcept;
float denormalise(const ParamSpec& s, float norm) noexcept;

std::vector<std::string> choiceList(const ParamSpec& s);

// ---- Modulation targets (index 0 = "None") ----------------------------------
const std::vector<PID>& modTargets();          // index i>=1 -> PID, entry 0 unused
std::vector<std::string> modTargetNames();     // "None", "Classic Drive", ...
int numModTargets() noexcept;                  // including "None"

// ---- Block layouts for repeated groups ----------------------------------------
constexpr int kNumMotionChannels = 4;
constexpr int kNumMotionDest     = 8;
constexpr int kMotionStride      = idx(PID::MotionBOn) - idx(PID::MotionAOn);
constexpr int kBandStride        = idx(PID::BandMidOn) - idx(PID::BandLowOn);

static_assert(idx(PID::MotionCOn) - idx(PID::MotionBOn) == kMotionStride, "motion blocks must be uniform");
static_assert(idx(PID::MotionDOn) - idx(PID::MotionCOn) == kMotionStride, "motion blocks must be uniform");
static_assert(idx(PID::BandHighOn) - idx(PID::BandMidOn) == kBandStride,  "band blocks must be uniform");

/** Parameter of motion channel `ch` (0..3), given the channel-A enum of that field. */
constexpr PID motionParam(int ch, PID channelAField) noexcept
{
    return static_cast<PID>(idx(channelAField) + ch * kMotionStride);
}
constexpr PID motionDestTarget(int ch, int slot) noexcept
{
    return motionParam(ch, static_cast<PID>(idx(PID::MotionAD1Target) + slot * 2));
}
constexpr PID motionDestDepth(int ch, int slot) noexcept
{
    return motionParam(ch, static_cast<PID>(idx(PID::MotionAD1Depth) + slot * 2));
}
/** Parameter of band `b` (0 low, 1 mid, 2 high), given the low-band enum of that field. */
constexpr PID bandParam(int b, PID lowField) noexcept
{
    return static_cast<PID>(idx(lowField) + b * kBandStride);
}

} // namespace fraktor
