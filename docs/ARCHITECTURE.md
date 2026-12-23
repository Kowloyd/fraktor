# FRAKTOR — Technical Architecture

© fiftONE3. This document covers the architecture, module dependencies, data
flow, routing strategy and parameter management requested by the
specification (section 20 / end of document).

## 1. Layering

```
┌──────────────────────── JUCE layer (host, GUI, files) ────────────────────────┐
│ FraktorProcessor  ── APVTS (356 params, UndoManager) ── PresetManager          │
│ FraktorEditor ── GUI views (LookAndFeel, Widgets, Header, Engines, Routing,    │
│                   Modules, Motion, Global, Preset Browser)                     │
└──────────────┬──────────────────────────────────────────────────────▲─────────┘
               │ ParamSnapshot (plain values) + ProcessContext (transport)        │ atomics (meters,
               ▼                                                       │ playhead, mod display)
┌──────────────────────── FraktorDSP (pure C++17, no JUCE) ───────────┴─────────┐
│ FraktorCore                                                                     │
│   ├─ MotionDesigner (4 × MotionChannel + MotionPattern)                         │
│   ├─ ModulationMatrix                                                           │
│   ├─ GlobalProcessor (input stage / output stage)                               │
│   └─ MultibandProcessor                                                         │
│        ├─ RoutingGraph "full"  (used when multiband is off)                     │
│        └─ RoutingGraph × 3     (LOW / MID / HIGH)                               │
│              ├─ EngineNode<ClassicEngine>  (own Oversampler 1x..16x)            │
│              ├─ EngineNode<TubeEngine>     (own Oversampler 1x..16x)            │
│              └─ ExperimentalEngine (ordered chain of 10 modules, ≤ 6 active)    │
│ Core utilities: DspMath, Smoothing, Filters, DelayLine, FFT, Hilbert,           │
│                 Envelope, Oversampler, AudioTypes                               │
└─────────────────────────────────────────────────────────────────────────────────┘
```

Dependency rule: arrows only point downwards. Nothing in `FraktorDSP`
includes JUCE, so the DSP compiles identically for every OS and can be unit
tested without a host.

## 2. Data flow per host block

1. **Processor** copies all 356 raw parameter atomics into a `ParamSnapshot`
   (plain values, no allocation) and reads tempo / ppq / play state /
   time signature from the play head into a `ProcessContext`.
2. **FraktorCore** splits the block into **64-sample chunks**. For each chunk:
   1. `MotionDesigner` advances the four channels (host-synced or free) and
      outputs four values 0..1.
   2. `ModulationMatrix` adds `value × depth` per destination in normalised
      space and writes the modulated plain values into a second snapshot.
   3. `MultibandProcessor::configure` applies structural settings
      (oversampling factor, FFT size, active modules) and returns the latency.
   4. `GlobalProcessor::processInput` stores the dry input and applies Input.
   5. `MultibandProcessor::process` → bands → `RoutingGraph` → engines.
   6. `GlobalProcessor::processOutput`: tone → low/high cut → width → output →
      auto gain → dry/wet (dry delayed by the latency) or delta → limiter →
      ceiling → bypass crossfade.
   7. The chunk output is kept as the **cross-engine feedback** source for
      the next chunk.
3. If the latency changed, the processor calls `setLatencySamples`.

Chunking makes behaviour independent of the host buffer size (1 … any
samples) and gives modulation a 64-sample control rate; every gain-type
parameter is additionally smoothed per sample (`LinearSmoother`, 20–30 ms).

## 3. Engines

| Engine | Runs at | Key DSP |
|---|---|---|
| CLASSIC | oversampled rate | 7 distinct algorithms: algebraic n-th order soft clip, ADAA asymmetric hard clip, RC + diode-pair ODE (trapezoidal + Newton), single-ended transistor with bias-shift memory, op-amp overdrive (clean + HP-clipped path), starved/gated/rectifying fuzz, LUT wave shaper. Pre/post emphasis shelves, tilt tone, presence peak, DC blocker. |
| TUBE | oversampled rate | Child-law triode with grid conduction and cathode-bias memory; class-AB push-pull pentode with plate knee; transformer flux integration + hysteretic saturation + differentiation (LF saturates first) + leakage LP; variable-mu tube compressor. Shared supply sag, LF/HF pre-emphasis split with complementary de-emphasis, warmth shelves. |
| EXPERIMENTAL | base rate | Ordered chain of the 10 modules (Wave module is internally oversampled up to 4x). Per-module 20 ms on/off ramp, mix, output, delayed dry for latent modules. |

### Experimental modules

| # | Module | Implementation summary | Latency |
|---|---|---|---|
| 1 | Wave | triangle/sine folds, multi-stage fold, wrap, asymmetric fold, envelope-dynamic shaper, polynomial, Chebyshev T1..T12 with even/odd balance, morph to next algorithm, 1-sample feedback | oversampler (≤ 39 smp) |
| 2 | Frequency | Hilbert SSB shifter with feedback, ring, AM, delay-line audio-rate FM, 24-stage dispersive allpass stretch, analytic-signal magnitude/phase distortion; LFO (Rate), loop band-pass (Resonance) | 0 |
| 3 | Granular | 4 s buffer, 64-grain fixed pool, Hann table, position/pitch/reverse/scatter/repeat, spread, feedback, freeze, texture freeze; write-head safety margins | 0 |
| 4 | Digital | AA pre-filter (Aliasing), jittered SRR, TPDF noise, mu-law curved quantiser, hard digital clip, stuck-loop glitch, dropouts/bit flips | 0 |
| 5 | Spectral | STFT phase vocoder 256..4096, Hann/Hann 75 % OLA; freeze, smear, blur, bin shift with true-frequency scaling, density gate, random, spectral feedback with energy guard | FFT size |
| 6 | Dynamic | envelope follower + transient detector driving dynamic drive / bias / fold / bit reduction | 0 |
| 7 | Feedback | modulated stereo delay loop, tilt/damping/resonance filters, cross-engine feedback; tanh-bounded, DC-blocked, loop gain ≤ 0.98, NaN reset, ±4 clamp | 0 |
| 8 | Temporal | slice engine (sync/free): micro stutter, repeat, reverse, time freeze, retrigger, scramble, random slice, rhythmic glitch, gate; transport-locked hash decisions | 0 |
| 9 | Stereo | L/R asymmetric drive, M/S drive, side-only frequency shift and swept allpass phase modulation (mono-compatible), cross feedback, width | 0 |
| 10 | Chaos | random glide, S&H, Rössler, Lorenz, logistic map; targets filter / amplitude / pan / drive; seed + lock = deterministic | 0 |

## 4. Routing strategy

`RouteTopology::resolve()` (pure function, also used by the GUI diagram)
turns `route_mode`, `route_order`, `route_link2`, `route_link3` into three
slots, each with an engine and a source:

| Mode | Slot 1 source | Slot 2 source | Slot 3 source | Terminals |
|---|---|---|---|---|
| Serial   | input | slot 1 | slot 2 | 3 |
| Parallel | input | input  | input  | 1, 2, 3 |
| Hybrid   | input | slot 1 | slot 1 | 2, 3 |
| Custom   | input | slot 1 / input | slot 2 / slot 1 / input | computed |

* Path latency per slot = source path latency + engine latency. Terminal
  outputs are delayed to the maximum before averaging → phase-coherent
  parallel mixing.
* Each engine has a branch level (`route_level_*`); each engine's own Mix is
  its per-branch dry/wet.
* An engine that is switched off passes its input through a delay equal to
  its oversampling latency, so switching engines never changes the plugin
  latency (only oversampling factor and the spectral FFT size do).
* Topology changes are click-free: the graph output dips to silence over
  8 ms, the new topology (and its latency) is applied at silence, then it
  fades back in.

## 5. Multiband

LR4 (4th-order Linkwitz-Riley) at f1 and f2; the low band gets an LR4 allpass
at f2 so the three bands sum flat and phase-matched (unit-tested at ±0.1 dB).
Each band owns a complete `RoutingGraph` and selects *Full Chain*, a single
engine or *Clean*; band ON (mute), SOLO, BYPASS, drive, mix, output. Bands are
delay-aligned to the slowest band. Toggling multiband dips the output to
silence (8 ms), switches between the full-band graph and the band graphs and
fades back in — the two paths are never mixed, so there is no comb filtering.

## 6. Parameter management

* `ParamTable.h` is an X-macro table: enum `PID`, string ID, name, kind,
  range, default, skew centre, choices, modulatable flag. From it are derived:
  the JUCE layout, the `ParamSnapshot` defaults, the modulation-target list,
  normalisation (identical to `juce::NormalisableRange::setSkewForCentre`).
* Repeated groups (motion channels A–D, bands LOW/MID/HIGH) are generated by
  macros with a fixed stride (`static_assert`ed), accessed with
  `motionParam(ch, field)` / `bandParam(b, field)`.
* IDs carry JUCE version hint 1. **IDs are permanent**; see the policy in the
  header.
* Non-automatable state (step patterns, drawn curves, module order,
  randomizer locks, preset name, GUI scale) is stored as children/properties
  of the APVTS ValueTree in `getStateInformation`.
* Undo/redo: one `UndoManager` for everything — parameter changes (APVTS),
  preset loads (including the step patterns), randomize, step / curve edits
  (`PatternSnapshot` undo actions) and experimental module order.

## 7. Real-time safety

* All memory is allocated in `prepare()` (buffers sized for the maximum FFT,
  16x oversampling, 4 s granular/temporal buffers, 64 grains).
* The audio thread performs no allocation, no locks, no file access. GUI ↔ DSP
  communication uses `std::atomic` only (step data, module order, meters,
  playhead, modulation display).
* Denormals: `ScopedNoDenormals` in `processBlock` plus explicit flushing in
  recursive filters; all stateful loops sanitise NaN/Inf.
* Inactive engines/modules cost no CPU (they stop processing after their
  fade-out); Eco mode caps oversampling (4x), FFT size (1024), grains (16) and
  the Wave module oversampling (2x).

## 8. Motion Rhythmic Designer

Four channels, each: 32 steps (value, probability, velocity, length, skip,
repeat 1–4, accent), step count, rate (15 straight/dotted/triplet divisions),
free rate, phase, swing, 13 shapes (incl. drawn custom curve and step
envelope), smoothing, humanize, global probability, acceleration/deceleration
envelope (linear/exp/smooth rise, rise-hold-fall, fall-hold-rise, custom) with
start/end/rise/fall/hold/curve/loop in bars, mutation/evolution/variation/
random depth/repeat lock/seed, and 8 destinations with ±100 % depth.
Host-synced timing is derived from ppq, decisions from a hash of
(seed, absolute step) → identical on every playback.
