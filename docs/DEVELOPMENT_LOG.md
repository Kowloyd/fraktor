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

## Known limitations / open issues (honest list)

1. **Built and host-tested on Linux only.** macOS/Windows builds, pluginval and DAW tests are pending.
2. **Presets not auditioned.** Values are designed from the DSP, not by ear.
3. Changing **routing mode / engine order** is a structural switch without a
   crossfade → can click while audio plays.
4. Toggling **multiband** crossfades over 25 ms, but the two paths can have
   different latency → short comb effect during the fade.
5. Changing the **spectral FFT size** resets that module (short gap) and
   changes the reported latency. Turning Spectral on/off or changing the
   oversampling factor also changes latency (host re-compensation; some hosts
   only apply it after transport stop).
6. Oversampler latency is fractional; it is rounded for alignment (< 0.5
   sample residual in dry/wet at very high frequencies).
7. Step edits, drawn curves and module order are **not in the undo history**
   (parameter changes, preset loads and randomize are).
8. The drawn curve is shared by the *Custom Curve* shape and the *Custom*
   acceleration envelope of the same channel.
9. Cross-engine feedback uses the previous 64-sample chunk (one chunk delay).
10. The experimental chain runs at base rate except the Wave module (own
    oversampling). Digital aliasing is intentional; Dynamic/Stereo/Chaos
    drive shaping can alias at extreme settings.
11. Mono tracks are processed as dual mono through the stereo core and summed.
12. Four complete routing graphs are allocated (full band + 3 bands):
    roughly 20 MB at 48 kHz, about 80 MB at 192 kHz.
13. Tube/transformer models are physically inspired, real-time
    approximations, not component-level circuit simulations (the Classic
    diode clipper is an actual ODE solve).
14. AAX is configured as an optional target but needs the AAX SDK, a PACE
    licence and signing; it has not been attempted.
15. Accent amount is fixed (+25 %), ratchet repeats max 4.

## Next phase (after approval)

1. First build of the tests only (`-DFRAKTOR_BUILD_PLUGIN=OFF`), run them, fix.
2. First plugin build on one platform, fix compile errors, run `pluginval`
   (and `auval` on macOS).
3. Look at the GUI on screen against the reference image, adjust spacing.
4. Audition and voice the factory presets.
