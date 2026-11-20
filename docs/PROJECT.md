# Celestial One — Project Overview

> Working name. Trademark and plugin-catalog check is required before the first public release (`v0.1.0`).

## 1. What it is

A free, open-source guitar amp emulator: **one amp head + a built-in cabinet**, shipped as a VST3 plugin.

**Philosophy:** free to use, free to build. Minimal scope. **Ship something playable fast, then improve it.**

**Sound target:** natural, dense high-gain with a mid-forward British character. Gain builds across cascaded stages, the tone stack sits *after* the preamp, the power section has a bit of sag. Inspired by classic tube heads, but **not a copy of any specific amp**: our own design, values, control layout and name.

## 2. First release (`v0.1.0`) — the minimum

- **Windows x64:** VST3, shipped as a `.zip` with the `.vst3` bundle and a short README (where to copy it)
- **macOS (universal: Apple Silicon + Intel):** VST3 + AU, shipped as a `.zip` with the bundles and a short README (where to copy them, how to clear the Gatekeeper quarantine)
- Built-in tuner, 8 factory presets and user presets (see §5)
- Controls: `Input` (trim, ±12 dB), `Gain`, `Bass`, `Mid`, `Treble`, `Presence`, `Master`, `Output`
- `CAB` on/off switch (off = for users with their own cab/IR)
- Mono in, mono (dual-mono) out
- Simple UI: knobs and a switch, basic styling. No custom artwork yet

**Not in v0.1** (see §9 "Later"): installers, Linux build, notarization, standalone app, IR loading, presets, noise gate, full circuit-level modeling.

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

- **Oversampling:** 8x around the nonlinear part (preamp, tone stack, power stage): three polyphase IIR half-band stages (8 + 4 + 3 all-pass coefficients). **Reported latency 0**; real low-frequency delay ~8 samples (0.17 ms). History 2026-11-10: linear-phase FIRs (35 samples latency) made REAPER add a whole buffer of lag while monitoring; 4x let aliasing through on high notes at high gain (−59 dB at 1.3 kHz, gain 10), 8x gives about −92 dB.
- **Tone stack:** our own passive 3-knob circuit (values in `ToneStack.h`). Its 3rd-order transfer function was derived symbolically from nodal analysis (Yeh & Smith's approach) and is checked in the tests against a nodal solve of the circuit; bilinear transform. Bass uses an audio taper. An active EQ after it, on the same knobs (bass shelf 120 Hz, mid peak 650 Hz, treble shelf 2.5 kHz, each ±8 dB, flat at noon), widens the range: small-signal ranges are about 30 dB (bass at 60 Hz), 20 dB (mid at 1 kHz), 21 dB (treble at 5 kHz). Presence is a 3.5 kHz shelf from −6 to +10 dB.
- **TEMPORARY A/B voicing switch** (2026-11-21, parameter `Voicing (temp)`, dashed plate on the cabinet). Compares preamp *architectures* by ear; everything after the preamp is shared and the four play at the same loudness (±0.2 dB on the synthetic DI): **A** 4 soft cascaded stages, tight lows (current); **B** one hard diode-style clipper, full lows; **C** 2 stages, full lows (less compression); **D** one hard clipper after a tight mid-hump boost (300 Hz cut, +6 dB at 720 Hz). Why: measurements showed A flattens the note envelope (palm mutes lose punch and decay), sag/bias/filters/knee hardness were ruled out, and the synthetic DI turned out unrepresentative of real mutes. **Before v0.1.0:** keep the winner, then remove the switch (parameter removal is fine only while unreleased) or turn it into a permanent control.
- **Gain:** the gain pot spans −34..+28 dB with a taper (k^0.85); stage gains 2.5 / 7 / 5 / 3. Measured on a 440 Hz sine, cab off: 30% THD starts at about −36 dBFS input at Gain 5 and −64 dBFS at Gain 10.
- **Distortion character** (target: aggressive British crunch with a firm upper-mid core): four cascaded triode-like stages; bass trimmed before and between them (input 100 Hz, coupling 25/180/100/60 Hz); stages 1–3 nearly symmetric, the last stage cold-biased (even harmonics, rasp); +3 dB shelf from 1.5 kHz and +3 dB at 1.2 kHz into the stages; stage low-passes 12/8/6 kHz and a 2nd-order 6.5 kHz low-pass after the last stage. After the distortion: +1 dB "depth" at 110 Hz, gentle sag, output transformer low-pass 11 kHz. Cab EQ: 85 Hz low cut, +1 dB at 105 Hz, −3 dB at 300 Hz, +3 dB at 1.2 kHz, +6.5 dB at 2.8 kHz, −2 dB at 4.2 kHz, low-passes 6 / 7 kHz.
  - **Tuned against real recordings** (2026-11-20, the user's guitar through the plugin, Default and High Gain): the synthetic Karplus-Strong DI is much brighter than a real guitar, so earlier tuning on it left the real sound dark and woolly (125–250 Hz octaves +6 dB above 1 kHz, 4 kHz −10, 8 kHz −26 → "soft, not enough gain"). The changes above were chosen by predicting the shift of those recordings; target (dB rel. 1 kHz octave): 125 ≈ −1, 250 ≈ 0, 500 ≈ +1, 2k ≈ +1, 4k ≈ −4, 8k ≈ −16; predicted after the change: within ~2 dB. Ask for new recordings to confirm.
  - History 2026-11-20: previous version still crackled a little and lacked a "firm metallic core" (too much 6–11 kHz, thin 250–500 Hz).
  - History 2026-11-10: 3 stages with −40..+20 dB linear: too light at 5. −34..+40 dB: too much, "only low-end rumble and crackle", "fat". Lows cut everywhere and 3 stages: "like a broken radio" / blown speaker (no low end after the distortion, sputter from an asymmetric first stage, strong sag).
  - High gain amplifies interface noise: a noise gate is on the "Later" list.
- **Cab:** six biquads (65 Hz low cut, 110 Hz resonance, mild 450 Hz dip, 2.2 kHz peak, steep cut above ~5 kHz). No IR, so no IR licensing issue. A real IR can come later.
- **Input level assumption:** 0 dBFS ≈ a hot humbucker's peak. The `Input` knob (±12 dB) adapts other interfaces/pickups.
- **Switches** (`CAB`) crossfade over a few ms, no clicks.

## 4. Code structure

- `src/dsp/` — the amp DSP as a plain C++ library with **no framework dependency**. Takes a buffer and parameters, returns a buffer.
- `src/plugin/` — thin iPlug2 wrapper: parameters, UI, calls into `dsp/`.
- `src/tools/render` — small CLI: WAV in → amp → WAV out. Used for tests and for listening without a DAW.

Keeping DSP separate makes testing easy and lets us swap the framework or the models later.

## 5. UI design (v0.1)

Agreed with the user through a series of sketches (2026-11-10). Vector only: everything is drawn in code with iPlug2's IGraphics, no bitmaps. Geometry and colours live in `src/plugin/ui/Theme.h`.

- **Layout:** the window is the amp stack itself, edge to edge: head on top, cabinet below, **equal heights**. Base size 820×496, scalable (corner resizer). No handle, no feet, no canvas around the stack.
- **Tolex:** "Royal blue" (`#2a4a8c`, highlights `#3a5ca3`, shadows `#1f3a70`). Tried 2026-11-10: "Cobalt night" `#1f3160` (too dark) and "Sapphire" `#2d57a0` (too light on a bright screen) with a fine pebbled texture. Head and cab each have a **flat tolex frame (12 px) and a bevel (14 px)** sloping in to the panel / grille, lit from above (top face in shadow, bottom face catching light, corner seams).
- **Head front panel:** dark (`#101318`) with a star field (~200 stars around the logo plus ~90 fainter ones behind the lettering; a few four-pointed sparkles), thin silver frame.
  - Logo "Celestial One" in **Uncial Antiqua** (SIL OFL), light ivory, vertically centred in the panel area above the controls, sized to end before the preset field.
  - Crest, right, on the same centre line: crescent moon (gold) with three small stars (gold, light blue, pink) on the panel colour, silver ring.
  - **Preset field** directly above the `MASTER OUTPUT` group, same width: `‹ name ›`. Arrows step through presets; clicking the name opens a menu. Shows the matching preset, or the last chosen one with `*` once edited.
- **Control strip:** near-black, grouped in signal order. Each group has a thin outline and its own label band segment in the tolex highlight colour, with gaps between groups. Labels in capitals above each control; a knob's label shows its value while hovered or dragged.
  - Groups: `INPUT GAIN` | `BASS MID TREBLE PRESENCE` | `MASTER OUTPUT` | `CAB TUNER`.
  - Knobs: black with a knurled skirt and a light pointer; a printed tick scale (11 ticks, longer at the ends) around each knob.
  - Switches (`CAB`, `TUNER`, tuner `MUTE`): toggle lever with an indicator lamp below (cab: silver, tuner: green, mute: red).
- **Tuner mode** (`TUNER` on): the knob groups are replaced by the tuner; the `CAB TUNER` group stays.
  - `NOTE`: round window with the note name in the logo font.
  - `PITCH`: coarse row of 15 lamps, ±50 cents, ♭ and ♯ at the ends, centre lamp green, ±2 neighbours amber, the rest red. Below it a fine row of 9 small lamps, ±10 cents, active only when close.
  - `MUTE`: switch, on by default; silences the output while tuning.
- **Cabinet:** basket-weave grille cloth (dark base, muted grey strands) with a shadow under the top bevel; raised badge "Celestial One" in the centre with a soft drop shadow.

**Presets:** 8 factory presets with two-word names plus `Default` (every knob at noon = parameter defaults), in `src/plugin/FactoryPresets.h`, loudness-matched; also listed in the DAW's own preset menu. **User presets:** `Save` (overwrite the current saved preset) and `Save as…` (name typed in the field) write text files to `~/Library/Application Support/CelestialOne/Presets` (macOS) or `%LOCALAPPDATA%\CelestialOne\Presets` (Windows), keyed by parameter name. The menu is our own drop-down (`PresetMenu`): same width as the field, `FACTORY` / `SAVED` headers not clickable. Not built yet: rename/delete (do it in the file manager for now). Known limitation: choosing a factory preset from the **DAW's own** preset menu also resets the tuner switches (Tuner off, Mute on); the plugin's own preset field never touches them.

## 6. Tech stack and licensing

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

## 7. Development and CI

- Development happens on **macOS**: local builds install straight into `~/Library/Audio/Plug-Ins/` for testing in a DAW, plus `tools/render` for quick listening.
- **CI jobs** (each produces a zip artifact):
  - `windows-latest`: build VST3 → **pluginval** → zip
  - `macos-latest`: build universal VST3 + AU → ad-hoc sign → **pluginval** + `auval` → zip
  - Both zips are uploaded as build artifacts. On tag `v*`, they are attached to a GitHub Release.
- **CI triggers, budget mode while the repo is private** (macOS minutes count x10, Windows x2): PR to `main` → Windows only; manual run → chosen platforms; tag `v*` → both + Release; plain pushes → nothing. macOS is covered by local builds, basics by the pre-commit hook. **After the repo goes public:** run both platforms on every push and PR (TODO in `build.yml`).
- **Tests (every PR):** render a sine and a guitar DI through `dsp/`; assert no NaN/Inf, bounded output, silence in → silence out, same result at different buffer sizes, stable at 44.1/48/96 kHz.
- **Signing:** Windows unsigned; macOS ad-hoc signed only (required on Apple Silicon), no notarization. README explains the SmartScreen warning and the macOS quarantine fix (`xattr -dr com.apple.quarantine <bundle>`).

## 8. Real-time rules

- No allocations, locks, I/O or logging on the audio thread
- All parameters smoothed
- Denormals flushed (FTZ/DAZ)
- Project name and plugin IDs live in `src/CMakeLists.txt`, `src/plugin/config.h` and the plists in `src/plugin/resources/` (iPlug2 requires all three); keep them in sync when renaming
- **Plugin ID:** after the first public release the VST3 UID and manufacturer code must never change. Finalize the name before `v0.1.0`

## 9. Roadmap

**v0.1**
1. ✅ **Skeleton:** iPlug2 project with a pass-through + gain plugin. Builds locally on macOS; CI produces zipped Windows VST3 and macOS VST3/AU. *(De-risks the toolchain first.)*
2. ✅ **DSP v1:** the chain from §3 in `dsp/`, plus `tools/render`. First voicing done by measurement; **tuning by ear is ongoing** (constants in `AmpProcessor.cpp`, namespace `voicing`).
3. ✅ **Plugin:** wire parameters, smoothing, basic UI, `CAB` switch. *(basic UI done; check in a DAW)*
4. 🔄 **UI design (before any release):** the design in §5, drawn in code (vector), plus the built-in tuner (YIN pitch detection in `dsp/PitchDetector`, <1 cent on test tones) factory presets and saving user presets. *Checked by the user in Reaper on macOS. Still to do: check on Windows, rename/delete user presets.*
   - Windows text/fonts: fixed by `src/plugin/resources/main.rc` (fonts embedded as Win32 resources); verify on Windows.
5. **Release:** tests + pluginval green, test on a real Windows machine, name/trademark check, manufacturer name, README with screenshot, tag `v0.1.0`, make the repo public and restore full CI.

**Later (in rough order)**
- Voicing pass by ear on real DI recordings
- Noise gate
- Cab IR (CC0/CC-BY only, attribution in the About screen)
- Installers (Windows `.exe`, macOS `.pkg`), macOS signing + notarization, Linux build, standalone app, CLAP
- More accurate modeling: WDF triode stages (`chowdsp_wdf`), better power section, output transformer, comparison against ngspice

## 10. Open questions

- Final name (Celestial One vs. fallback Amber One): trademark check pending
- Number of gain stages and the exact voicing (decided by ear in step 2)

## 11. References

- J. Pakarinen, D. Yeh — *A Review of Digital Techniques for Modeling Vacuum-Tube Guitar Amplifiers* (2009)
- D. Yeh, J. Smith — *Discretization of the '59 Fender Bassman Tone Stack* (DAFx 2006)
- N. Koren — *Improved vacuum tube models for SPICE simulations* (2003), for the waveshaper curve shape
