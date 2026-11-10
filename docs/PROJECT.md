# Celestial One — Project Overview

> Working name. Trademark and plugin-catalog check is required before the first public release (`v0.1.0`).

## 1. What it is

A free, open-source guitar amp emulator: **one amp head + a built-in cabinet**, shipped as a VST3 plugin.

**Philosophy:** free to use, free to build. Minimal scope. **Ship something playable fast, then improve it.**

**Sound target:** natural, dense high-gain with a mid-forward British character. Gain builds across cascaded stages, the tone stack sits *after* the preamp, the power section has a bit of sag. Inspired by classic tube heads, but **not a copy of any specific amp**: our own design, values, control layout and name.

## 2. First release (`v0.1.0`) — the minimum

- **Windows x64:** VST3, shipped as a `.zip` with the `.vst3` bundle and a short README (where to copy it)
- **macOS (universal: Apple Silicon + Intel):** VST3 + AU, shipped as a `.zip` with the bundles and a short README (where to copy them, how to clear the Gatekeeper quarantine)
- Controls: `Input` (trim, ±12 dB), `Gain`, `Bass`, `Mid`, `Treble`, `Presence`, `Master`, `Output`
- `CAB` on/off switch (off = for users with their own cab/IR)
- Mono in, mono (dual-mono) out
- Simple UI: knobs and a switch, basic styling. No custom artwork yet

**Not in v0.1** (see §8 "Later"): installers, Linux build, notarization, standalone app, tuner, IR loading, presets, noise gate, full circuit-level modeling.

## 3. DSP (v0.1)

"Physically inspired", not circuit-accurate. Every block is simple and cheap, and can be replaced by a more accurate model later without changing the rest.

```
Input → input trim + HPF
      → 3–4 gain stages: gain → asymmetric waveshaper (triode-like curve) → interstage HPF/LPF
      → tone stack (Bass/Mid/Treble)
      → power stage: soft clip + sag (envelope-driven gain drop) + Presence (high shelf)
      → Master
      → [Cab: fixed EQ filter bank, bypassable]
      → Output
```

- **Oversampling:** 4x around the nonlinear part (preamp, tone stack, power stage): two linear-phase half-band FIR stages. Latency 35 samples, reported to the host. Worst-case aliasing about −57 dB (max gain, treble, presence, 4.3 kHz sine, cab on).
- **Tone stack:** our own passive 3-knob circuit (values in `ToneStack.h`). Its 3rd-order transfer function was derived symbolically from nodal analysis (Yeh & Smith's approach) and is checked in the tests against a nodal solve of the circuit; bilinear transform. Bass uses an audio taper.
- **Cab:** six biquads (65 Hz low cut, 110 Hz resonance, mild 450 Hz dip, 2.2 kHz peak, steep cut above ~5 kHz). No IR, so no IR licensing issue. A real IR can come later.
- **Input level assumption:** 0 dBFS ≈ a hot humbucker's peak. The `Input` knob (±12 dB) adapts other interfaces/pickups.
- **Switches** (`CAB`) crossfade over a few ms, no clicks.

## 4. Code structure

- `src/dsp/` — the amp DSP as a plain C++ library with **no framework dependency**. Takes a buffer and parameters, returns a buffer.
- `src/plugin/` — thin iPlug2 wrapper: parameters, UI, calls into `dsp/`.
- `src/tools/render` — small CLI: WAV in → amp → WAV out. Used for tests and for listening without a DAW.

Keeping DSP separate makes testing easy and lets us swap the framework or the models later.

## 5. Tech stack and licensing

| Item | Choice | Note |
|---|---|---|
| Project license | **MIT** | |
| Plugin framework | **iPlug2** | Permissive license, VST3 out of the box. JUCE excluded (AGPL/commercial) |
| VST3 SDK | MIT | |
| Build | CMake: Visual Studio (Windows), Ninja + Command Line Tools (macOS) | Xcode not required |
| CI | GitHub Actions | Free for public repos |

**Licensing rules**
1. Do not copy code from GPL projects (Guitarix, ChowTape, BYOD, etc.). Reading them to learn is fine.
2. No third-party brand names, logos or model names in code, UI or shipped docs.

## 6. Development and CI

- Development happens on **macOS**: local builds install straight into `~/Library/Audio/Plug-Ins/` for testing in a DAW, plus `tools/render` for quick listening.
- **CI jobs** (each produces a zip artifact):
  - `windows-latest`: build VST3 → **pluginval** → zip
  - `macos-latest`: build universal VST3 + AU → ad-hoc sign → **pluginval** + `auval` → zip
  - Both zips are uploaded as build artifacts. On tag `v*`, they are attached to a GitHub Release.
- **CI triggers, budget mode while the repo is private** (macOS minutes count x10, Windows x2): PR to `main` → Windows only; manual run → chosen platforms; tag `v*` → both + Release; plain pushes → nothing. macOS is covered by local builds, basics by the pre-commit hook. **After the repo goes public:** run both platforms on every push and PR (TODO in `build.yml`).
- **Tests (every PR):** render a sine and a guitar DI through `dsp/`; assert no NaN/Inf, bounded output, silence in → silence out, same result at different buffer sizes, stable at 44.1/48/96 kHz.
- **Signing:** Windows unsigned; macOS ad-hoc signed only (required on Apple Silicon), no notarization. README explains the SmartScreen warning and the macOS quarantine fix (`xattr -dr com.apple.quarantine <bundle>`).

## 7. Real-time rules

- No allocations, locks, I/O or logging on the audio thread
- All parameters smoothed
- Denormals flushed (FTZ/DAZ)
- Project name and plugin IDs live in `src/CMakeLists.txt`, `src/plugin/config.h` and the plists in `src/plugin/resources/` (iPlug2 requires all three); keep them in sync when renaming
- **Plugin ID:** after the first public release the VST3 UID and manufacturer code must never change. Finalize the name before `v0.1.0`

## 8. Roadmap

**v0.1**
1. ✅ **Skeleton:** iPlug2 project with a pass-through + gain plugin. Builds locally on macOS; CI produces zipped Windows VST3 and macOS VST3/AU. *(De-risks the toolchain first.)*
2. ✅ **DSP v1:** the chain from §3 in `dsp/`, plus `tools/render`. First voicing done by measurement; **tuning by ear is ongoing** (constants in `AmpProcessor.cpp`, namespace `voicing`).
3. ✅ **Plugin:** wire parameters, smoothing, basic UI, `CAB` switch. *(basic UI done; check in a DAW)*
4. **UI design (before any release):** custom UI from §5 — grapefruit-colored tolex, dark control panel, cream knobs, "Celestial One" wordmark. Built from SVG/PNG assets in iPlug2.
   - **Known bug to fix here:** on Windows the UI shows no text. iPlug2's CMake build embeds fonts/images into the Windows VST3 only via a `.rc` resource file, which it wires up for the standalone app but not for plugin targets; we have no `.rc` at all. Fix: add `src/plugin/resources/main.rc` listing every font/image (`ROBOTO_FN TTF "Roboto-Regular.ttf"` etc.) and add it to the `-vst3` target on `WIN32` in `src/plugin/CMakeLists.txt`. macOS is unaffected (resources go into the bundle).
5. **Release:** tests + pluginval green, test on a real Windows machine, name/trademark check, manufacturer name, README with screenshot, tag `v0.1.0`, make the repo public and restore full CI.

**Later (in rough order)**
- UI extras: `POWER` jewel light, `TUNER` button swapping the knob row
- Voicing pass by ear on real DI recordings
- Noise gate
- Built-in tuner (swaps the knob row for the tuner display)
- Cab IR (CC0/CC-BY only, attribution in the About screen)
- Installers (Windows `.exe`, macOS `.pkg`), macOS signing + notarization, Linux build, standalone app, CLAP
- More accurate modeling: WDF triode stages (`chowdsp_wdf`), better power section, output transformer, comparison against ngspice

## 9. Open questions

- Final name (Celestial One vs. fallback Amber One): trademark check pending
- Number of gain stages and the exact voicing (decided by ear in step 2)

## 10. References

- J. Pakarinen, D. Yeh — *A Review of Digital Techniques for Modeling Vacuum-Tube Guitar Amplifiers* (2009)
- D. Yeh, J. Smith — *Discretization of the '59 Fender Bassman Tone Stack* (DAFx 2006)
- N. Koren — *Improved vacuum tube models for SPICE simulations* (2003), for the waveshaper curve shape
