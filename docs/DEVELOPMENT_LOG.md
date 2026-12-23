# FRAKTOR — Development Log

© fiftONE3

## Session 1 — complete source code, no build

**Request:** universal source code; build and compile only after approval;
FRAKTOR logo in the GUI; "fiftONE3" in the lower part of the interface.

**Methodology note.** The specification asks for phase-by-phase delivery
with a review before Phase 1. On request, all phases were written as one
coherent code base, but in the phase structure below, so each phase can be
reviewed, built and tested separately. Nothing has been compiled.

### What was done to validate without building

* `g++ 13 -std=c++17 -fsyntax-only -Wall -Wextra` on every file of the
  framework-independent DSP core and on all tests: **0 errors, 0 warnings**.
  (`-fsyntax-only` parses and type-checks; it writes no object file and no
  binary.)
* Factory presets: `tools/validate_presets.py` — 153 presets, 0 errors.
* JUCE layer (Plugin/, GUI/, PresetManager): manual API review only. JUCE is
  not present in the authoring environment, so these files have **never been
  compiled**. Expect a small number of compile fixes at the first approved
  build.
* Unit tests were written (`tests/`), **not executed** (that requires
  building the test binary).

### Phase status

| Phase | Content | Code | Verified |
|---|---|---|---|
| 1 Foundation | CMake, plugin architecture, parameter table (356 IDs), state, global section, bypass, I/O | written | DSP syntax-checked; JUCE layer unbuilt |
| 2 Classic | 7 algorithms, tone section | written | syntax-checked; tests written |
| 3 Tube | triode, pentode, transformer, tube compression, sag | written | syntax-checked; tests written |
| 4 Experimental | 10 modules, chain, 6-active limit, order | written | syntax-checked; tests written |
| 5 Routing & multiband | 4 modes, custom links, latency alignment, LR4 3-band | written | syntax-checked; tests written |
| 6 Motion | 4 × 32 steps, sync, shapes, accel/decel, polyrhythm, evolution, 8 destinations | written | syntax-checked; tests written |
| 7 GUI | 1200×820, 75–150 %, logo, fiftONE3 footer, all sections | written | not compiled, not seen on screen |
| 8 Presets | 153 factory, 10 motion presets, user presets, favourites, import/export, locks, A/B, undo | written | data validated; not auditioned |
| 9 QA | testing plan, automated tests | written | not run |

### Files

See README "Project layout". 98 files, ≈ 10 400 lines of C++.

### Logo and branding

* `Resources/fraktor_logo.png` — derived from the supplied logo: the grey
  gradient was converted to a cream/aluminium alpha mask so it reads on the
  dark anthracite GUI. The untouched original is
  `Resources/fraktor_logo_original.png`. Both are embedded with
  `juce_add_binary_data`.
* Header (top-left): logo + "FRAKTOR" + product subtitle.
* Footer (bottom strip of the window): centred **fiftONE3** wordmark between
  aluminium rules; company name in the plugin metadata is "fiftONE3".

## Session 2 — approved: DSP build, tests, audio demo (Linux x64, workspace only)

* `cmake -DFRAKTOR_BUILD_PLUGIN=OFF`: FraktorDSP + FraktorTests built with
  GCC 13, Release — 0 errors, 0 warnings.
* **22 / 22 test cases pass, 0 failed checks** (first run, no fixes needed).
* `tools/demo/RenderDemo.cpp` renders synthetic guitar / bass / drums / pad
  through 14 factory presets with the real DSP core (host-synced 120 BPM),
  dry vs. FRAKTOR, loudness-matched. Measured: no NaN, no clicks (2nd
  difference metric below the dry source), negligible DC.
* Voicing change from the demo: Guitars (+ high cut 7 kHz, low cut 70 Hz)
  and Fuzz (+ high cut 8 kHz) categories, standing in for a cabinet.
* GUI render (`FRAKTOR_GUI_mockup.png`) drawn from the coded layout exposed 3
  overlaps, fixed in code: EXPERIMENTAL title, small-knob labels, compact
  routing diagram (now a one-line path), global meters.
* Still not built: the JUCE plugin (VST3/AU/Standalone).

## Session 3 — approved: first Linux x64 plugin build

* JUCE 8.0.4, GCC 13, Release. Formats: VST3 + Standalone.
* First compile of the JUCE layer: **1 error** (missing include in
  ModuleViews.h), fixed. Final build: 0 errors; only `-Wfloat-equal` notes
  from JUCE's recommended warnings (two intentional exact comparisons).
* Build environment limits (not code issues): no ALSA/JACK headers here, so
  this build uses `JUCE_ALSA=0 JUCE_JACK=0` (Standalone has no audio device;
  VST3 is unaffected). X11 extension headers came from the freedesktop
  mirrors (Xrandr, Xcomposite, Xfixes) or minimal API declarations (Xinerama,
  Xcursor) — JUCE loads those libraries dynamically at run time.
* Host test (`hosttest/`, JUCE VST3 hosting): plugin scans (FRAKTOR /
  fiftONE3 / Fx|Distortion), 356 parameters, audio at 44.1/48/96/192 kHz with
  blocks 64/512/1024, all modules + 16x stress (latency 2129 reported
  correctly), state save/restore with 0 mismatching parameters, bypass
  parameter exposed, editor opens at 1200x820. **PASSED, 0 failures.**
* Bug found by the host test and fixed: the editor opened at 75 %
  (setResizeLimits triggered resized() which overwrote the saved scale).
* Real screenshot of the Standalone GUI taken under Xvfb.
* Not done yet: pluginval, real DAW tests, macOS/Windows builds.

## Session 4 — macOS readiness check (from Linux)

* Full plugin + tests rebuilt with **Clang 18** (same front end as Apple
  Clang): 0 errors; warnings are cosmetic (int->float in GUI coordinates,
  unused private fields). Tests: 22 / 22 pass with Clang as well.
* Fixed: `CMAKE_OSX_ARCHITECTURES` / `CMAKE_OSX_DEPLOYMENT_TARGET` were set
  after `project()` — moved before it so the universal binary is honoured.
* Not verifiable from Linux: AU wrapper compile, Xcode generator, auval,
  code signing / notarization, Logic Pro.

## Session 5 — completion pass, v0.2.0 (no compile, no build — by request)

* Click-free routing topology changes, multiband toggle (dip instead of
  crossfade, removes the comb effect) and spectral FFT size changes.
* Undo / redo for patterns, curves, randomize, motion presets, module order;
  preset loads restore patterns on undo; empty history on a new instance.
* Separate envelope curve per motion channel (state stays backwards compatible).
* Removed unused fields flagged by Clang; version 0.2.0.
* Manual-only CI workflow for macOS / Windows / Linux (build, tests,
  pluginval, auval). Not run.
* New tests in `tests/TestSwitching.cpp` (5 cases). Not run.
* **None of this session's code has been compiled.** The first build (local or
  CI) is the verification step; expect possible small compile fixes.

## Session 6 — approved: Windows x64 build (GitHub Actions, MSVC / VS 2022)

* First MSVC compile of the whole code base, v0.2.0 included: **builds
  without errors** (VST3 + Standalone + tests).
* Unit tests: the first run failed 2 of 27 (new switching tests). Real
  finding: after a structural switch the fade-in could finish before the
  restarted path's audio arrived (its latency), so the restart was audible.
  Fixed: hold silence for the new path latency, then fade in (routing,
  multiband, spectral). Second run: **all unit tests pass**.
* **pluginval strictness 8: SUCCESS** — scan, open cold/warm, info, programs,
  editor, editor while processing, audio processing, non-releasing
  processing, state, state restoration, automation, editor automation,
  automatable parameters.
* Windows plugin uploaded as the workflow artifact `FRAKTOR-Windows`.
* CI fix: pluginval is extracted with 7-Zip on Windows.

## Known limitations / open issues (honest list)

1. **Built and validated on Windows (CI, pluginval 8) and Linux (v0.1.0).**
   macOS build / auval and DAW tests are pending (the manual CI workflow
   covers the macOS build, tests, pluginval and auval).
2. **Presets not auditioned.** Values are designed from the DSP, not by ear.
3. Structural switches (routing, multiband, FFT size) are click-free by a
   short 8 ms dip — audible as a tiny gap if changed on every beat.
4. Turning Spectral on/off, changing its FFT size or the oversampling factor
   changes the reported latency (host re-compensation; some hosts apply it
   only after transport stop).
5. Oversampler latency is fractional; it is rounded for alignment (< 0.5
   sample residual in dry/wet at very high frequencies).
6. Cross-engine feedback uses the previous 64-sample chunk (one chunk delay).
7. The experimental chain runs at base rate except the Wave module (own
   oversampling). Digital aliasing is intentional; Dynamic/Stereo/Chaos
   drive shaping can alias at extreme settings.
8. Mono tracks are processed as dual mono through the stereo core and summed.
9. Four complete routing graphs are allocated (full band + 3 bands):
   roughly 20 MB at 48 kHz, about 80 MB at 192 kHz.
10. Tube/transformer models are physically inspired, real-time
    approximations, not component-level circuit simulations (the Classic
    diode clipper is an actual ODE solve).
11. AAX is configured as an optional target but needs the AAX SDK, a PACE
    licence and signing; it has not been attempted.
12. Distribution on macOS needs Developer ID signing + notarization (not set up).
13. Accent amount is fixed (+25 %), ratchet repeats max 4.

## Next phase (after approval)

1. First build of the tests only (`-DFRAKTOR_BUILD_PLUGIN=OFF`), run them, fix.
2. First plugin build on one platform, fix compile errors, run `pluginval`
   (and `auval` on macOS).
3. Look at the GUI on screen against the reference image, adjust spacing.
4. Audition and voice the factory presets.
