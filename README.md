# FRAKTOR

**Advanced Distortion, Saturation & Sound Destruction Processor** — by **fiftONE3**

*CONTROLLED DESTRUCTION. CREATIVE TRANSFORMATION. COMPLETE SONIC FREEDOM.*

FRAKTOR is a modular audio effect plugin: three engines (CLASSIC, TUBE,
EXPERIMENTAL with ten destruction modules), four routing topologies, a
three-band multiband processor, the four-channel MOTION Rhythmic Designer,
a global output section and a factory/user preset system.

> **Status — v0.2.0 (source).** v0.1.0 was built and host-tested on Linux
> x64 (VST3 + Standalone, DSP tests 22/22 with GCC and Clang). The v0.2.0
> completion changes (click-free switching, extended undo, envelope curve,
> CI) were written **without compiling** — run a build and the tests first.
> See `CHANGELOG.md` and `docs/DEVELOPMENT_LOG.md`.

### Building in the cloud (manual)

`.github/workflows/build.yml` builds macOS (universal), Windows and Linux,
runs the unit tests, pluginval and auval, and uploads the plugins. It runs
**only when started by hand**: GitHub → *Actions* → *FRAKTOR build* →
*Run workflow*.

---

## Universal / cross-platform design

* C++17, JUCE 8 (also written to compile on JUCE 7), CMake ≥ 3.22.
* **One code base for every target**: the complete signal path lives in the
  framework-independent `FraktorDSP` static library (`Source/Core`,
  `Source/Engines`, `Source/Routing`, `Source/Multiband`, `Source/Global`,
  `Source/Motion`, `Source/Modulation`, `Source/Parameters`). It uses only the
  C++ standard library — own FFT, own oversampler, own filters — so the sound
  is bit-for-bit the same design on macOS, Windows and Linux.
* JUCE is used only for the host wrapper, state, GUI and preset files.
* No OS-specific code in the DSP core.

| Target            | Formats                  | Notes                                           |
|-------------------|--------------------------|-------------------------------------------------|
| macOS (Intel+ARM) | VST3, AU, Standalone     | universal binary `arm64;x86_64` (default ON)    |
| Windows x64       | VST3, Standalone         | MSVC 2022                                       |
| Linux x64         | VST3, Standalone         | GCC ≥ 9 / Clang ≥ 10, JUCE Linux dependencies   |
| Optional          | AAX                      | `-DFRAKTOR_ENABLE_AAX=ON -DFRAKTOR_AAX_SDK_PATH=…` (SDK + licence required) |

## Project layout

```
FRAKTOR/
├─ CMakeLists.txt              universal build script (not run)
├─ Resources/                  fraktor_logo.png (GUI), fraktor_logo_original.png
├─ Source/
│  ├─ Parameters/              ParamTable (single source of truth, 356 stable IDs), ParamSnapshot
│  ├─ Core/                    DSP utilities, FFT, Oversampler, Hilbert, filters, FraktorCore
│  ├─ Engines/Classic/         7 algorithms + engine
│  ├─ Engines/Tube/            Triode, Pentode, Transformer, Tube Compression + engine
│  ├─ Engines/Experimental/    module interface, engine (chain, 6-active limit)
│  │  └─ Modules/              the 10 destruction modules
│  ├─ Routing/                 EngineNode (oversampling wrapper), RoutingGraph
│  ├─ Multiband/               LR4 3-band processor
│  ├─ Global/                  input/output, tone, cuts, width, auto gain, delta, limiter, ceiling, bypass
│  ├─ Motion/                  pattern, channel, designer, 10 motion presets
│  ├─ Modulation/              modulation matrix
│  ├─ Presets/                 factory table (153, generated), PresetManager (JUCE)
│  ├─ Plugin/                  JUCE processor, editor, parameter layout
│  └─ GUI/                     look & feel and all views (logo top-left, "fiftONE3" footer)
├─ tests/                      dependency-free unit tests for the DSP core
├─ tools/                      factory preset generator + validator (Python 3)
└─ docs/                       ARCHITECTURE.md, DEVELOPMENT_LOG.md, TESTING_PLAN.md
```

## Build (ONLY after approval)

JUCE is fetched automatically (tag 8.0.4) or taken from a local checkout with
`-DFRAKTOR_JUCE_PATH=/path/to/JUCE`.

```bash
# macOS (universal binary arm64 + x86_64; needs Xcode 14+, CMake 3.22+, git)
cmake -B build -G Xcode
cmake --build build --config Release
#   -> build/FRAKTOR_artefacts/Release/{VST3/FRAKTOR.vst3, AU/FRAKTOR.component, Standalone/FRAKTOR.app}
# install for testing:
cp -R build/FRAKTOR_artefacts/Release/AU/FRAKTOR.component ~/Library/Audio/Plug-Ins/Components/
cp -R build/FRAKTOR_artefacts/Release/VST3/FRAKTOR.vst3   ~/Library/Audio/Plug-Ins/VST3/
auval -v aufx Frkt Ff53          # Logic Pro requires this to pass
# distribution to other Macs additionally needs Developer ID signing + notarization

# Windows x64 (Visual Studio 2022)
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release

# Linux x64
sudo apt install libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev \
                 libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
                 libxrandr-dev libxrender-dev libgl1-mesa-dev
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# DSP tests only (no JUCE needed)
cmake -B build-tests -DFRAKTOR_BUILD_PLUGIN=OFF
cmake --build build-tests && ctest --test-dir build-tests --output-on-failure
```

## Presets

* 153 factory presets in 18 categories — generated from
  `tools/generate_factory_presets.py`, checked by `tools/validate_presets.py`
  (every ID, choice text and modulation target is validated against
  `ParamTable.h`). They are designed from the DSP ranges and **not yet
  auditioned** (impossible before a build).
* User presets: `<user app data>/fiftONE3/FRAKTOR/Presets/*.fraktorpreset`
  (XML). Favourites in `favourites.txt` in the same folder.

## Parameter ID policy

All automatable parameter IDs live in `Source/Parameters/ParamTable.h` and are
**permanent**. Add new parameters only at the end of a group, never rename or
remove one, and keep choice lists append-only. The modulation-target list is
derived from the table and is append-only as well (see the header comment).

---
© fiftONE3 — FRAKTOR
