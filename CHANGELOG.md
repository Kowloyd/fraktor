# FRAKTOR — Changelog

© fiftONE3

## 0.2.0 — 2026-12-23

Source-only release. **Not compiled, built or tested** (by request): the
changes below were written without running a compiler. Build and run the
tests before using it (see README, or start the manual GitHub Actions
workflow).

### Added
- Undo / redo for step-pattern edits, drawn curves, pattern randomize, motion
  presets and experimental module order (same history as parameters).
  Preset loads now also restore the step patterns on undo.
- Separate drawn curve for the *Custom* acceleration/deceleration envelope
  (DRAW page: SHAPE CURVE / ENV CURVE). Older states load the shape curve
  into both.
- Manual-only GitHub Actions workflow (`.github/workflows/build.yml`):
  macOS universal, Windows x64, Linux x64 — build, unit tests, pluginval,
  auval. It never runs on push.
- Tests for click-free switching and pattern snapshots (`tests/TestSwitching.cpp`).

### Changed
- Routing mode / engine order / custom links switch click-free (8 ms dip,
  switch at silence, fade in).
- Multiband on/off uses the same dip instead of a crossfade: two paths with
  different latency are never mixed (no comb filtering). The path that
  becomes audible starts from a clean state.
- Spectral FFT size changes are click-free (fade, switch at silence, fade in).
- macOS: universal-binary / deployment-target settings are applied before
  `project()`.
- A new plugin instance starts with an empty undo history.

### Fixed
- Unused private fields reported by Clang (`ChoiceButtons`, `RoutingStrip`).

## 0.1.0 — 2026-12-21

First complete source, built and host-tested on Linux x64 (VST3 +
Standalone); DSP tests 22 / 22 with GCC 13 and Clang 18. Includes the fixes
found by that build: missing include in `ModuleViews.h`, editor opening at
75 % instead of the saved scale, macOS architecture settings before `project()`.
