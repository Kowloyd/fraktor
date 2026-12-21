# FRAKTOR — Testing Plan

© fiftONE3. Automated tests live in `tests/` (pure C++, no JUCE, no external
framework). They are **written but not yet executed** — running them needs an
approved build:

```bash
cmake -B build-tests -DFRAKTOR_BUILD_PLUGIN=OFF
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

## Automated (implemented)

| Area | Test | File |
|---|---|---|
| Parameter table | normalise/denormalise round trip incl. skew centre; unique IDs; defaults in range; mod targets exist | TestCore |
| FFT | forward + inverse round trip (1024) | TestCore |
| Oversampling | unity DC gain and impulse peak at reported latency for 2x..16x | TestCore |
| Crossover | LR4 3-way sum flat within ±0.1 dB at 60 Hz..9 kHz | TestCore |
| Delay line | integer and fractional reads | TestCore |
| Distortion behaviour | all 7 Classic algorithms finite, non-silent and mutually different; extreme settings bounded | TestEngines |
| Tube | all 4 models finite and non-silent at heavy drive and sag | TestEngines |
| Output safety | ceiling never exceeded with +24 dB output | TestEngines |
| Buffer sizes | full default chain stable for blocks of 1, 17, 64, 480, 2048 | TestEngines |
| Bypass / latency | bypass output equals the dry input delayed by the reported latency | TestEngines |
| FFT processing / spectral latency | neutral spectral module is transparent with latency = FFT size, all 5 sizes | TestModules |
| Feedback stability | impulse + 5 s at maximum feedback/resonance: bounded, no safety reset | TestModules |
| Granular buffer safety | extreme pitch/position/feedback, freeze: bounded, grain pool respected | TestModules |
| Determinism | chaos generators identical for identical seeds | TestModules |
| Module limit | 10 modules on → exactly 6 active, rest flagged; all parameters at max stay finite | TestModules |
| Motion sync | step index follows host ppq; probability decisions repeat on replay; division table | TestMotion |
| Accel/decel | envelope endpoints for linear, smooth, RHF, FHR | TestMotion |
| Modulation | depth applied in normalised space, clamped at range ends | TestMotion |

## Automated (to add after the first build)

* Aliasing: THD+N / alias energy of a 5–15 kHz sweep through every Classic
  and Tube algorithm at 1x vs 4x vs 16x.
* Parameter smoothing: step changes of every gain-type parameter produce no
  sample-to-sample jump above a threshold.
* Mono compatibility: Stereo module with frequency shift / phase modulation
  keeps the mono sum within 0.1 dB of the input mono sum.
* Sample-rate matrix: every test above at 44.1, 48, 88.2, 96, 176.4, 192 kHz.
* CPU: per-module cost at 48 kHz / 64 samples, Eco vs normal.
* Memory: verify no allocation in `process` (malloc hook in the test binary).
* State: JUCE-side round trip of `getStateInformation`/`setStateInformation`
  including motion patterns, module order and locks.

## Host / manual

* `pluginval --strictness-level 10` (all platforms), `auval -v aufx Frkt Ff53` (macOS).
* DAWs: Logic Pro, Ableton Live, Cubase, Reaper, Studio One (Pro Tools only
  with AAX). For each: automation write/read of drive, mix and a motion
  depth; save/reopen project; tempo change during playback; loop playback
  (motion + temporal sync); offline bounce equals real-time playback;
  latency compensation with Spectral on (null test against a dry track);
  buffer size and sample-rate change while the GUI is open.
* GUI: every control moves its parameter (automation lane shows it), 75 / 100
  / 125 / 150 % scaling, tooltips, preset browser search/filter/favourites,
  import/export, A/B, undo/redo, randomize with locks.
