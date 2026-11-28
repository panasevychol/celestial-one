# Celestial One — Design Notes

The plan, the signal chain, the UI design and the reasoning behind the sound of Celestial One and
Celestial Bass, with the history of how they were tuned. Written for contributors and the curious;
to download and use the plugins, see the [README](../README.md).

Dated entries record decisions made while voicing the amps, mostly by ear on the author's own DI
recordings of guitar and bass. "The author" is Oleh Panasevych (Oppy's).

## 1. What it is

A free, open-source guitar amp emulator: **one amp head + a built-in cabinet**, shipped as a VST3 plugin.

**Second plugin: Celestial Bass** (started 2026-11-21): a bass amp in the same repository and the same installers, built from the same wrapper and UI code (§3b, §5b). Same controls, its own DSP, cab IR, colours and IDs.

**Philosophy:** free to use, free to build. Minimal scope. **Ship something playable fast, then improve it.**

**Sound target:** natural, dense high-gain with a mid-forward British character. Gain builds across cascaded stages, the tone stack sits *after* the preamp, the power section has a bit of sag. Inspired by classic tube heads, but **not a copy of any specific amp**: our own design, values, control layout and name.

## 2. First release (`v1.0.0`) — the minimum

- **Windows x64:** VST3, an Inno Setup installer `CelestialOne-Windows-Setup.exe` (both plugins, each optional; system or per-user VST3 folder)
- **macOS (universal: Apple Silicon + Intel):** VST3 + AU, an installer `CelestialOne-macOS.pkg` (into `/Library/Audio/Plug-Ins`; each plugin and format is an optional choice). Ad-hoc signed, not notarized
- Decided 2026-11-28: installers instead of zips, brand **Oppy's**, a GitHub Pages site (`site/`) with feedback through GitHub Discussions, SHA-256 checksums with each release
- Built-in tuner, 8 factory presets and user presets (see §5)
- Controls: `Input` (trim, ±12 dB), `Gain`, `Bass`, `Mid`, `Treble`, `Presence`, `Master`, `Output`
- `CAB` on/off switch (off = for users with their own cab/IR)
- Mono in, mono (dual-mono) out
- Simple UI: knobs and a switch, basic styling. No custom artwork yet

**Not in v1.0** (see §9 "Later"): Linux build, notarization, standalone app, IR loading, a built-in noise gate (by design: use a separate plugin), full circuit-level modeling.

## 3. DSP (v1.0)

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
- **Tone stack:** our own passive 3-knob circuit (values in `ToneStack.h`). Its 3rd-order transfer function was derived symbolically from nodal analysis (Yeh & Smith's approach) and is checked in the tests against a nodal solve of the circuit; bilinear transform. Bass uses an audio taper. An active EQ after it, on the same knobs (bass: a peak at 250 Hz, Q 0.8, ±11 dB, and the stack's own bass pot fixed at noon since 2026-11-25 — first a 120 Hz shelf, then a 180 Hz peak, but the stack's bass pot kept swinging 63 Hz by up to 24 dB: "still something too low to hear"; now knob 10 vs 0 at noon gain: 63 Hz +2, 125 +8, 250 +12, 500 +6 dB; preset bass settings were scaled ×0.55 towards noon; mid peak 650 Hz ±10 dB, treble shelf 2 kHz ±12 dB, flat at noon), widens the range. Presence is a 2.8 kHz shelf **after** the power-amp saturation, −10 to +12 dB (before the saturation it was squashed and barely audible). Widened on 2026-11-21 ("treble and presence barely audible"); knob 10 minus knob 0 on the author's DI, through amp and cab at noon gain: bass 20 dB at 63 Hz, mid 16 dB at 1 kHz, treble 18 dB at 4 kHz / 22 dB at 8 kHz, presence 12 dB at 4 kHz / 17 dB at 8 kHz (before: 9, 14, 12, 4 dB). Factory preset tone settings were scaled towards noon to keep their sound.
- **A/B experiment, 2026-11-21 (switch removed again):** four preamp architectures (4 soft stages / one hard clipper with full lows / 2 stages / tight mid-hump boost + hard clipper) sounded much the same to the author "in playing feel". On the author's clean DI all of them lose the pick attack the same way (DI: rise 1 ms, punch 10.9 dB, attack +8.4 dB brighter than the body; amp output: punch 4–6 dB, attack ≈ body), so the shared post-preamp chain — especially the EQ-only cabinet — is the main suspect. Follow-up renders of the author's DI: convolution cab clearly better; of several variants the author picked "juicy" ones (built-in mid-hump boost at 600 Hz, Gain 6, Mid 6.5, Treble 4.5, Presence 4, Master 6.5, sag 0.35; the renders also had a gate, which the plugin leaves to a separate plugin) over a drier, brighter one ("sounds like a dry British amp rather than a juicy one"). That is now the default voicing, **centred on the knob scales** so every knob at noon gives it (knob centres in `AmpProcessor.cpp`; factory presets converted to the centred scales, same sound); factory presets re-levelled on the author's DI.
- **Gain (2026-11-24):** Gain 0 is clean now, even with a hot humbucker: stage 1 gain 2.5 → 1.25 and the built-in boost +9 → +3 dB (3 % THD at Gain 0 from −9 dBFS input instead of −24). The 12 dB taken from the front are back on the pot (−50..+40.1 dB, k^0.39), so from about 2 on the dial the cascade gets what it did before (within ~1 dB; on the author's single-coil DI High Gain and Default measure as before). A clean make-up by pot gain (+20.8 dB at Gain 0, fading out by −7.6 dB pot gain) keeps the bottom of the knob about 6 dB below noon. An overall 6 dB cut for humbuckers was tried the same day and **reverted**: the author's humbucker recording at the single-coil's interface gain was 11 dB hotter and clipped in the audio interface (about 36 000 clipped samples), and turned down it sounded right. Matching pickups is the job of the interface gain and the Input knob, as on a real amp; the amp's knobs stay calibrated to the amp. Earlier: the pot spanned −43..+28 dB (k^0.53) with stage gains 2.5 / 7 / 5 / 3 and a +9 dB boost. **Gain arc (2026-11-24, later):** taper 0.39 → 0.552 ("for articulate distortion I turn it down to 3.5–4, even on the single-coil guitar"): noon now gives what 3.75 gave, both ends unchanged; factory preset gains converted (k′ = k^0.7065), so they sound the same. Then (2026-11-25, "a touch too much gain") the pot's top 40.1 → 37.1 dB: −2 dB at noon, −3 dB at 10, the clean bottom unchanged.
- **Distortion character** (target: aggressive British crunch with a firm upper-mid core): four cascaded triode-like stages; bass trimmed before and between them (input 100 Hz, coupling 25/180/100/60 Hz); stages 1–3 nearly symmetric, the last stage cold-biased (even harmonics, rasp); +3 dB shelf from 1.5 kHz and +3 dB at 1.2 kHz into the stages; stage low-passes 12/8/6 kHz and a 2nd-order 6.5 kHz low-pass after the last stage. After the distortion: +1 dB "depth" at 110 Hz, gentle sag, output transformer low-pass 11 kHz. Cabinet: see **Cab** above. Sag 0.35 (30 / 350 ms) for some bloom.
  - **Tuned against real recordings** (2026-11-20, the author's guitar through the plugin, Default and High Gain): the synthetic Karplus-Strong DI is much brighter than a real guitar, so earlier tuning on it left the real sound dark and woolly (125–250 Hz octaves +6 dB above 1 kHz, 4 kHz −10, 8 kHz −26 → "soft, not enough gain"). The changes above were chosen by predicting the shift of those recordings; target (dB rel. 1 kHz octave): 125 ≈ −1, 250 ≈ 0, 500 ≈ +1, 2k ≈ +1, 4k ≈ −4, 8k ≈ −16; predicted after the change: within ~2 dB. Ask for new recordings to confirm.
  - History 2026-11-20: previous version still crackled a little and lacked a "firm metallic core" (too much 6–11 kHz, thin 250–500 Hz).
  - History 2026-11-10: 3 stages with −40..+20 dB linear: too light at 5. −34..+40 dB: too much, "only low-end rumble and crackle", "fat". Lows cut everywhere and 3 stages: "like a broken radio" / blown speaker (no low end after the distortion, sputter from an asymmetric first stage, strong sag).
  - High gain amplifies interface noise: use a separate noise gate plugin (no built-in gate, see below).
- **Cab:** convolution with **our own synthetic IR** (`dsp/Cabinet.*`, since 2026-11-21): target curve of a closed-back 4x12 with a close mic plus seeded cone-break-up ripple (±2.5 dB, 0.6–6 kHz), minimum phase, ~43 ms. Zero-latency convolution (first 64 taps direct, the rest uniformly partitioned FFT). It replaced an 8-biquad EQ cab that sounded "like a radio". A recorded CC0 IR (Brutal Pack, see §9) is the next candidate.
- **Growl (2026-11-24):** "the distortion sounds flat, I want it to growl and rasp on open chords". Variants that only moved the voicing (asymmetry, rasp filters, mid push, sag, dynamic bias shift) changed a roughness measure of the sustained chord by ≤2 dB and were hard to hear; the author picked **fewer, harder stages**: stage 3 gain 5 → 2 and stage 4 a hard knee x/(1+x⁴)^¼ instead of the triode shaper (heard best as a double track). At stage 4 gain 1.5 it played "too light" (10 % THD ~15 dB later, 30 % never), so (2026-11-25) stage 4 gain is 6: the THD-onset map matches the old soft cascade within ~1 dB, with the light stage 3 and the hard final clip kept. Clean make-up re-derived and deliberately partial (+19.2 dB at Gain 0, none above −13 dB pot gain; Gain 0 ~9 dB below noon on the single-coil DI, the low end of the knob 3–5 dB below): it is fixed per knob position, so a full match made a hot input's low-gain sound louder than its high gain, and a fast gain sweep bumped (caught by the parameter-jump test). Presets re-levelled on the single-coil DI.
- **BOOST pedal** (2026-11-22, switch `BOOST`): a tight metal-style drive in front of the amp, replacing the built-in boost while on (crossfaded; with BOOST off the sound is bit-identical to before). Lows cut before the clipper (200 Hz, 4th order; 250 until 2026-11-24, "a touch more lows": +3 dB at 125 Hz), +6 dB at 1 kHz, 15 dB of drive into a hard symmetric clipper x/(1+x⁴)^¼, 6 kHz low-pass (4th order), −4 dB at 700 Hz, unity level (within 0.5 dB of BOOST off at High Gain). Runs at the oversampled rate on its own upsampled copy of the input. Picked by the author from renders on the guitar DI ("tight-drive-15", over 12/18 dB and a classic overdrive boost): a tighter, more focused high gain, 125 Hz ~5 dB lower into the cab. With the amp already saturated at High Gain it changes the character more than the note separation. Factory preset **Tight Metal** = High Gain + BOOST.
- **Built-in boost** in front of the preamp (part of the voicing, bypassed while BOOST is on): half the lows kept, the rest cut below 400 Hz, +6 dB hump at 600 Hz (Q 0.5), top cut at 6 kHz, +9 dB.
- **No noise gate** (decided 2026-11-21): like a real amp, gating is left to a separate plugin in the author's chain. A gate keyed by the input was tried in renders and briefly built in, then removed.
- **Input level assumption:** 0 dBFS ≈ a hot humbucker's peak. The `Input` knob (±12 dB) adapts other interfaces/pickups.
- **Switches** (`CAB`) crossfade over a few ms, no clicks.

## 3b. Celestial Bass DSP

**Sound reference** (author, 2026-11-22): a classic American all-tube bass head into an 8x10 cab: deep, round lows, thick low-mid growl around 400–500 Hz, a smooth top, a power section that compresses and saturates warmly with Master up. Our own design, not a copy (no brand names in code or shipped docs, §6).

One channel, no clean/drive switch; the range comes from the knobs: clean at Gain 0, gritty "clank" around noon (treble up for the punk sound), a fully overdriven, mid-heavy roar at 10 with Master up. Controls: `Input`, **`Gain`** (with `BOOST` on: drive of the built-in pedal; off: the amp's own gain; since 2026-11-22), `Bass`, `Mid`, `Treble`, **`Blend`** (in place of Presence, 2026-11-22), `Master`, `Output`. Same parameter list as Celestial One (`AmpParams`; Blend uses the `presence` slot and is named "Blend" in `src/bass/Brand.h`), so the wrapper is shared. Constants: `voicing` namespace in `src/dsp/src/BassProcessor.cpp`.

```
Input → input trim
  → [8x oversampled]
      → drive pedal, BOOST on (GAIN = its drive, 12..58 dB; fades in over the first quarter of the knob, 0 = bypassed;
        BOOST off: bypassed, and GAIN sets the amp's gain pot instead of the fixed 1.5):
        Linkwitz-Riley split at 250 Hz; high half → +8 dB at 1 kHz, +4 dB shelf from 2.5 kHz →
        clipper x/(1+x⁴)^¼ → LPF 6 kHz (4th order) → −6 dB at 700 Hz → −3 dB;
        plus the dry lows below 150 Hz ×2.5 (the lows never go through the clipper)
      → nearly clean amp: HPF 25 Hz → 3 triode-like stages at a fixed low gain (pot at 1.5)
        with stage-2 coupling 180 Hz, +9 dB bright shelf at 1.5 kHz, +3 dB at 800 Hz, then a +8 dB
        "clank" peak at 2.3 kHz
      → Blend: Linkwitz-Riley crossover at 150 Hz; below it a crossfade from the amp's own lows (0)
        to a clean low-passed copy of its input (10)
      → active EQ: bass shelf 60 Hz ±15 dB, mid peak 450 Hz (Q 0.7) ±12 dB, treble shelf 2.5 kHz ±12 dB
      → power amp: Master (−24..+10 dB), depth +4 dB at 60 Hz (Q 0.7), sag 0.5, soft clip (bias 0.12)
      → make-up: +6 dB while the pedal is bypassed by GAIN; with BOOST off a GAIN-dependent make-up
        (+13 dB at 0 … −0.3 dB at 10) keeps the amp mode near −18 dBFS RMS from noon up
      → output transformer HPF 25 Hz / LPF 10 kHz
  → [downsample]
  → cabinet: synthetic IR of a big closed-back 10" cab without a horn, 8x10-like (~85 ms), bypassable
  → Output level
```

- **Drive pedal into a clean amp** (2026-11-22, the author's live rig: a clean bass amp with a bass overdrive or a metal pedal at low gain in front, "the growl without losing the notes"). The first designs drove the amp itself; at high gain (Full Roar) the notes were "chewed": the level hardly changed between notes (1.2 dB p90-p10 of 50 ms levels, vs 8–9 dB in the DI) and only 19 of the DI's 60 note onsets were detectable. Lowering the amp gain kept the notes but lost the drive ("almost clean"); a transient shaper and a parallel clean path did not convince either. Renders of a pedal stage in front of the nearly clean amp, at rising drive, were compared; the author picked "drive-metal-54" (a metal-pedal style voicing at 54 dB of drive), which is Full Roar now (Gain 9.1). The pedal's dry/wet fade works per band of the 250 Hz split: a plain crossfade notched 250 Hz by 12 dB. Not yet played live (pending).

- **Why Blend:** distorting a bass fundamental makes the lows woolly and intermodulated; heavy modern bass keeps a clean, solid low end under the grind, while a raw rock sound distorts everything. Blend 0 = raw, noon = half and half, 10 = clean lows. It also raises the stage-2 coupling (180 → 280 Hz) so less low end goes into the distortion. The clean copy has the preamp's small-signal gain capped at ×3, so at clean settings Blend barely changes the level.
- **Phase:** both low bands go through the same LR4 low-pass, so the crossfade is phase-coherent. The first two designs (rising high-passes on the distorted path plus a separate clean low-pass, with Gain or Blend setting the amount) cancelled the fundamental: a saturated stage rebuilds it from the harmonics, phase-shifted by the high-passes, and the clean copy came out nearly opposite (41 Hz up to 30 dB below its 3rd harmonic in mid positions). Now the 41 Hz fundamental stays within ±2.5 dB over the whole Blend range at high gain; a test checks it.
- **Tuned on the author's real bass DI** (2026-11-22, after "boomy, no clank" on the first build). The DI is very dark: 63–250 Hz about +20 dB above 1 kHz, 2 kHz −14, 4 kHz −36 (the synthetic DI had 63 Hz −12). All that low end went into the distortion, which saturated on it and crushed the weak top, so Treble hardly showed; and a heavily saturated stage sets its own spectral tilt, so brightness fed into it does little. Changes, picked by the author from renders ("7" and "10", which differ only in Blend 6/8; 2 and 3 had the wanted bite but "cut the ear" with no low end):
  - stage-2 coupling 25 → 180 Hz (Blend raises it to 280 Hz instead of 100), crossover 120 → 150 Hz;
  - bright shelf into the stages 1.2 kHz +2 → 1.5 kHz +9 dB, mid push 500 → 800 Hz +3 dB;
  - a **"clank" peak after the distortion**: +8 dB at 2.3 kHz, Q 1.1 (3 kHz was too harsh);
  - cab: less 150–250 Hz, softer top (3.6 kHz −3, 4.5 kHz −9);
  - output trim so Default plays at about −18 dBFS RMS on the author's DI; presets re-levelled on it. Grind Drive: Blend 7.
  - Result on the DI at Grind Drive (dB rel. 1 kHz): 125 Hz +13 → +7, 250 Hz +10 → +5, 2 kHz −12 → −6.5, 4 kHz −30 → −22.5. Clean (Gain 0) is about 14 dB quieter than noon; Clean Round needs Output +12.
  - Measurement note: steep spectra need steep octave filters (8th order), or 2 kHz energy leaks into the 4 kHz reading.
- **Revoiced toward the reference** (2026-11-22, first pass): mid push 800 → 500 Hz, EQ centres moved (bass 80 → 60 Hz, mid 600 → 450 Hz, treble 2 → 2.5 kHz), more Master range and sag, fuller cab curve (+3..4 dB from 65 to 150 Hz, +2 dB at 250 Hz, a milder 1.8 kHz presence) and a +4 dB 60 Hz depth peak. On the test DI the clean sound through the cab now has about the DI's own low-end balance (63 Hz −13 dB rel. 1 kHz; before −19), 250 Hz +4 dB fuller. Possible later, if wanted: a mid-frequency selector and low/high "ultra" switches, as such heads have.
- **First voicing** (2026-11-21/22) by measurement on a synthetic Karplus-Strong bass DI (`celestial-render --make-bass-di`, peaks −6 dBFS). On it: noon (Blend noon) reaches 30 % THD of a 110 Hz tone at about −15 dBFS (6 on the dial), 10 at −42 dBFS. Tone knobs (knob 10 minus 0): bass 14 dB at 40 Hz, mid 16 dB at 500 Hz, treble about 14 dB at 4 kHz. **To be tuned by ear on the author's real bass DI** (the synthetic guitar DI misled the guitar voicing before).
- Tuner: the shared pitch detector covers bass (tested down to low B, 30.9 Hz).
- Factory presets (`src/bass/FactoryPresets.h`): Default, Clean Round, Warm Thump, Punk Clank, Grind Drive, Full Roar (the picked pedal sound), Scooped Growl (BOOST on); Default, Clean Round, Warm Thump and Tube Growl (BOOST off: the amp drives); loudness-matched on the author's DI (about −18 dBFS RMS).

## 4. Code structure

- `src/dsp/` — the amp DSP as a plain C++ library with **no framework dependency**. Takes a buffer and parameters, returns a buffer. `AmpProcessor` (guitar), `BassProcessor` (bass).
- `src/shared/` — the iPlug2 wrapper and UI shared by both plugins (`AmpPlugin`, controls, background, user presets, fonts). Compiled once per plugin.
- `src/one/` (Celestial One), `src/bass/` (Celestial Bass) — per plugin: `config.h` (identity), `Brand.h` (DSP class, tolex colours, logo text, crest), `FactoryPresets.h`, `resources/` (plists, `main.rc`).
- `src/tools/render` — small CLI: WAV in → amp → WAV out. Used for tests and for listening without a DAW.

Keeping DSP separate makes testing easy and lets us swap the framework or the models later.

## 5. UI design (v1.0)

Agreed with the author through a series of sketches (2026-11-10). Vector only: everything is drawn in code with iPlug2's IGraphics, no bitmaps. Geometry and colours live in `src/shared/ui/Theme.h` (tolex colours per plugin in `Brand.h`).

- **Layout:** the window is the amp stack itself, edge to edge: head on top, cabinet below, **equal heights**. Base size 820×496, scalable (corner resizer). No handle, no feet, no canvas around the stack.
- **Tolex:** "Royal blue" (`#2a4a8c`, highlights `#3a5ca3`, shadows `#1f3a70`). Tried 2026-11-10: "Cobalt night" `#1f3160` (too dark) and "Sapphire" `#2d57a0` (too light on a bright screen) with a fine pebbled texture. Head and cab each have a **flat tolex frame (12 px) and a bevel (14 px)** sloping in to the panel / grille, lit from above (top face in shadow, bottom face catching light, corner seams).
- **Head front panel:** dark (`#101318`) with a star field (~200 stars around the logo plus ~90 fainter ones behind the lettering; a few four-pointed sparkles), thin silver frame.
  - Logo "Celestial One" in **Uncial Antiqua** (SIL OFL), light ivory, vertically centred in the panel area above the controls, sized to end before the preset field.
  - Crest, right, on the same centre line: crescent moon (gold) with three small stars (gold, light blue, pink) on the panel colour, silver ring.
  - **Preset field** directly above the `MASTER OUTPUT` group, same width: `‹ name ›`. Arrows step through presets; clicking the name opens a menu. Shows the matching preset, or the last chosen one with `*` once edited.
- **Control strip:** near-black, grouped in signal order. Each group has a thin outline and its own label band segment in the tolex highlight colour, with gaps between groups. Labels in capitals above each control; a knob's label shows its value while hovered or dragged.
  - Groups: `INPUT GAIN` | `BASS MID TREBLE PRESENCE` | `MASTER OUTPUT` | `BOOST CAB TUNER`. Knobs 68 px apart (74 until 2026-11-22, tightened to fit a 4th switch slot), the three switches spread over the group; the control strip has no outline of its own (dropped 2026-11-22), each group keeps its outline; the tuner strip was narrowed to match.
  - Knobs: black with a knurled skirt and a light pointer; a printed tick scale (11 ticks, longer at the ends) around each knob.
  - Knob mouse: drag or wheel to turn; **double-click** opens a box in the knob's label band to type an exact value (e.g. `6.5`, `-3`); **right-click** resets to the default (noon / 0 dB). Right-click on switches does nothing. To make right-click reach the knobs, iPlug2's host context menu is disabled (`IGRAPHICS_NO_CONTEXT_MENU`).
  - Switches (`BOOST`, `CAB`, `TUNER`, tuner `MUTE`): **chrome bat-handle toggles** (2026-11-22, after the author's reference photo): a double round polished washer (the outer one finely knurled, the inner one with a small notch at 12 o'clock), a large hole with the lever's chrome ball base inside, and a wide bat lever that widens to its rounded end (bright polished chrome with dark reflection bands and specular streaks), up = on; an indicator lamp below (boost: orange, cab: silver, tuner: green, mute: red).
  - `BOOST` (parameter `kParamBoost`, appended 2026-11-22; named HOT at first): Celestial Bass: on = the built-in pedal drives (GAIN = pedal drive, the sound before the switch existed), off = the amp itself drives (GAIN = amp gain), crossfaded. Celestial One (hybrid): on = a tight metal-style pedal at fixed, low settings in front of the amp, replacing the built-in boost; GAIN stays the amp's (see §3). Off by default in both plugins (2026-11-22); factory presets set it (`FactoryPreset::boost`, −1 = the default): rule (author, 2026-11-22): BOOST only where it is needed; if a sound can be had without it, it stays off. Celestial Bass: on for Punk Clank, Grind Drive, Full Roar, Scooped Growl; off for Default, Clean Round (same sound as with BOOST at Gain 0), Warm Thump (Gain 3.5: warmer and fuller than with the pedal) and Tube Growl. Celestial One: on only for Tight Metal.
  - `LEVEL` (2026-11-22): output peak meter as a **horizontal row of small lamps** in a recessed strip above the switch group, level with the preset field: one even row of 14 lamps: 13 from −42 to −1 dBFS (green, amber from −12, red from −3), the last one the clip lamp (any sample ≥ −0.1 dBFS, held 2 s; click clears it). Falls 24 dB/s. Visible in both modes. (Before: a vertical LED column in the switch group.)
  - Value entry boxes (knob value, preset name): band-blue field with light text; selected text is dark so it stays readable on the light system selection highlight (macOS: `ui/TextEntryStyle.mm` styles the field editor, since iPlug2 has one colour for the whole box).
- **Tuner mode** (`TUNER` on): the knob groups are replaced by the tuner; the `BOOST CAB TUNER` group and the level meter stay.
  - `NOTE`: round window with the note name in the logo font.
  - `PITCH`: coarse row of 15 lamps, ±50 cents, ♭ and ♯ at the ends, centre lamp green, ±2 neighbours amber, the rest red. Below it a fine row of 9 small lamps, ±10 cents, active only when close.
  - `MUTE`: switch, on by default; silences the output while tuning.
- **Cabinet:** basket-weave grille cloth (dark base, muted grey strands) with a shadow under the top bevel; raised badge "Celestial One" in the centre with a soft drop shadow.

**Presets:** 8 factory presets with two-word names plus `Default` (every knob at noon = parameter defaults), in `src/one/FactoryPresets.h`, loudness-matched; also listed in the DAW's own preset menu. **User presets:** `Save` (overwrite the current saved preset) and `Save as…` (name typed in the field) write text files to `~/Library/Application Support/CelestialOne/Presets` (macOS) or `%LOCALAPPDATA%\CelestialOne\Presets` (Windows), keyed by parameter name (Celestial Bass: `CelestialBass` instead of `CelestialOne`). The menu is our own drop-down (`PresetMenu`): same width as the field, `FACTORY` / `SAVED` headers not clickable. Not built yet: rename/delete (do it in the file manager for now). Known limitation: choosing a factory preset from the **DAW's own** preset menu also resets the tuner switches (Tuner off, Mute on); the plugin's own preset field never touches them.

- **Revised 2026-11-22** (with the author): the same short head / tall cabinet as Celestial Bass (`kHeadShift = -48`; logo max 30 px; 30 % of the stars), the crescent-moon crest moved off the head onto a **round badge on the cabinet with the name plate under it**, the pair centred and 14 px above the grille's middle, and **knobs with a round skirt and a raised octagonal cap with concave (scalloped) sides** (control point at 0.86 of the mid-side distance; 0.72 was too deep) and a white line (after the author's reference photo; `KnobStyle::Octagon`). The constants are in `src/one/Brand.h`.

### 5b. Celestial Bass UI

The same layout and controls as Celestial One (head with logo, crest and preset field; control strip; cabinet below; tuner, `LEVEL`, `CAB`), with its own look:
- **Tolex "Oxblood"** (`#6b1e28`, highlights `#82303a`, shadows `#4f141d`); label bands use the highlight colour.
- Logo: "Celestial Bass". Crest: a gold **ringed planet** instead of the crescent.
- First colour proposal on 2026-11-21, then revised:
- Revised on 2026-11-21:
  - **Label bands: brushed silver metal** (vertical gradient, fine grain, bright top / dark bottom edge) with **black text**.
  - **Grille:** black cloth with fine silver threads (3 px checker of thread crossings) instead of the basket weave.
  - **Cab badge:** the round planet emblem (same as the crest, smaller), near the top-left corner of the grille, instead of the name plate. Since 2026-11-28 it is **one-tone** like a stamped metal badge: a silver frame and a silver planet (disc + ring, no shading, no coloured stars) on a charcoal field (`color::kBadgeField`).
  - **Knobs** (after the author's reference photo, revised 2026-11-22): a round black base with a thick raised, square-ended **grip bar** across its whole diameter that turns with the value, a white line along the bar's pointer half; shadows and the sides showing below give height; no knurling.
- **Proportions experiment (2026-11-22):** shorter head and taller cabinet. The sky above the controls is only about as tall as the preset field (`kHeadShift`, −56 px at first, −48 since 2026-11-22: "a tiny bit more" head, moves everything in the head below the panel top up), the logo is smaller (max 26 px, 30 px since 2026-11-22), the head crest is gone and only 30% of the stars are drawn (`kStarDensity`; the short sky looked crowded); the planet stays on the cabinet badge.
- All of it is switched by constants in `src/bass/Brand.h` (`kBandMetallic`, `kGrille`, `kBadge`, `kKnobStyle`, `kCrest`, `kHeadShift`, `kLogoMaxSize`); Celestial One keeps its look.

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
- **CI jobs** (`build.yml`):
  - `windows-latest`: build VST3 → tests → **pluginval** → the plugins as a zip artifact, or (release) an Inno Setup installer
  - `macos-latest`: build universal VST3 + AU → tests → **pluginval** + `auval` → ad-hoc signed plugins as a zip artifact, or (release) a `.pkg`
- **Release** (`release.yml`): a release published on GitHub (new tag `vX.Y.Z`, the author's notes, optionally a discussion) → `scripts/set-version.sh` from the tag → `build.yml` on both platforms → both installers and `SHA256SUMS.txt` uploaded into that release, install notes appended. Published as a pre-release, `releases/latest/download/…` keeps serving the previous version while it builds; the workflow then makes it the latest. (Until 2026-11-28 a pushed tag created the release; a release made by hand then clashed with it.) To test the installers without releasing, run Build by hand with "installers" ticked.
- <a id="versioning"></a>**Versioning** (decided 2026-11-28: the first release is **1.0.0**, not 0.1: the plugins are complete and their saved state is already treated as stable). Semantic versioning, with "compatible" meaning *a saved project sounds the same*:
  - **patch** (1.0.x): fixes, no audible change to existing settings;
  - **minor** (1.x): new features, presets or options; existing settings sound the same, or differ so little that the release notes call it out;
  - **major** (2.0): a deliberate re-voicing that changes how existing projects sound.
  Plugin IDs and the parameter order never change in any release (§8). The version lives in the tag; `scripts/set-version.sh` writes it into `config.h`, the plists and `src/CMakeLists.txt`.
- **Website** (`pages.yml`): `site/` → GitHub Pages on pushes to `main` that touch it. Needs Settings → Pages → Source "GitHub Actions"
- **CI triggers:** PR to `main` → Windows (plugins zip to try); manual run → chosen platforms, optionally installers; published release → both + installers into it; plain pushes → nothing. macOS is covered by local builds and the release, basics by the pre-commit hook. The repo is public, so runner minutes are free: macOS can join the PR matrix whenever wanted.
- **Tests (every PR):** render a sine and a guitar DI through `dsp/`; assert no NaN/Inf, bounded output, silence in → silence out, same result at different buffer sizes, stable at 44.1/48/96 kHz.
- **Signing:** Windows unsigned; macOS ad-hoc signed only (required on Apple Silicon), no notarization. The site and the release notes explain the SmartScreen warning and macOS "Open Anyway" for the pkg; files a pkg installs are not quarantined. Later: free Windows signing through SignPath Foundation.

## 8. Real-time rules

- No allocations, locks, I/O or logging on the audio thread
- All parameters smoothed
- Denormals flushed (FTZ/DAZ)
- Plugin names and IDs live in `src/<one|bass>/config.h` and the plists in `src/<one|bass>/resources/` (iPlug2 requires both), and the target name in `src/<one|bass>/CMakeLists.txt`; keep them in sync when renaming
- **Plugin ID:** after the first public release the VST3 UID and manufacturer code must never change. The names are final (§10)

## 9. Roadmap

**v1.0**
1. ✅ **Skeleton:** iPlug2 project with a pass-through + gain plugin. Builds locally on macOS; CI produces zipped Windows VST3 and macOS VST3/AU. *(De-risks the toolchain first.)*
2. ✅ **DSP v1:** the chain from §3 in `dsp/`, plus `tools/render`. First voicing done by measurement; **tuning by ear is ongoing** (constants in `AmpProcessor.cpp`, namespace `voicing`).
3. ✅ **Plugin:** wire parameters, smoothing, basic UI, `CAB` switch. *(basic UI done; check in a DAW)*
4. 🔄 **UI design (before any release):** the design in §5, drawn in code (vector), plus the built-in tuner (YIN pitch detection in `dsp/PitchDetector`, <1 cent on test tones) factory presets and saving user presets. *Checked in a DAW on macOS and Windows. Still to do: rename/delete user presets.*
   - Windows text/fonts: `src/<one|bass>/resources/main.rc` embeds the fonts as Win32 resources.
5. 🔄 **Release:** ✅ installers (macOS `.pkg`, Windows Inno Setup), ✅ release workflow (on a published GitHub release), ✅ website (GitHub Pages), ✅ brand **Oppy's**, ✅ README with screenshots. ✅ repo public, ✅ CI cleaned up. Still to do: publish `v1.0.0` with its installers.

**Later (in rough order)**
- Voicing pass by ear on real DI recordings
- Cab IR (CC0/CC-BY only, attribution in the About screen). Candidate: **Jester's Brutal Pack** by Jester Dyne Productions (15 IRs, 4x12, 44.1/48 kHz, 24-bit). Its handbook (page 3) states CC0: redistribution allowed with no conditions; the website itself only says "free even for commercial use", so keep a copy of the handbook with the files. Tried in renders on 2026-11-21 (first 85 ms of each IR). Compared with our synthetic IR, the real ones carry much more 125–500 Hz body and less 2–4 kHz.
- macOS signing + notarization, Windows signing (SignPath Foundation), Linux build, standalone app, CLAP
- More accurate modeling: WDF triode stages (`chowdsp_wdf`), better power section, output transformer, comparison against ngspice

## 10. Open questions

- Names settled on 2026-11-28: **Celestial One** and **Celestial Bass** by **Oppy's** (no conflicting audio products found). The site and installers say "Celestial One" rather than a bare "Celestial", to stay clear of similar names in the guitar-gear world
- Number of gain stages and the exact voicing (decided by ear in step 2)

## 11. References

- J. Pakarinen, D. Yeh — *A Review of Digital Techniques for Modeling Vacuum-Tube Guitar Amplifiers* (2009)
- D. Yeh, J. Smith — *Discretization of the '59 Fender Bassman Tone Stack* (DAFx 2006)
- N. Koren — *Improved vacuum tube models for SPICE simulations* (2003), for the waveshaper curve shape
