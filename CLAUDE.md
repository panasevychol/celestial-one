# CLAUDE.md

Guidance for Claude Code in this repository. The project plan and scope live in [docs/PROJECT.md](docs/PROJECT.md): read it before planning features.

## Project in one paragraph

Celestial One is a free, open-source (MIT) guitar amp plugin: one amp head + a built-in cabinet. **Celestial Bass** is its bass sibling (since 2026-11-21): same repo, same installers, same wrapper/UI code, its own DSP, IR, colours and IDs. Targets for v1.0 (the first release, decided 2026-11-28): **VST3 on Windows x64** and **VST3 + AU on macOS (universal)**, distributed as installers built by CI (macOS `.pkg`, Windows Inno Setup `.exe`). Priority is a playable result fast, then iteration. Keep scope minimal; anything outside docs/PROJECT.md §2 needs the user's OK.

## Git: hands off

**The user does all git operations themselves** (commit, push, branch, tag, merge, stash, reset, submodule updates that change the pinned commit). Never run state-changing git commands. Read-only commands (`git status`, `git diff`, `git log`, `git describe`) and read-only `gh` (viewing PRs, checks, run logs) are fine; never comment, review, merge or edit on GitHub. When work is done, say what changed and let the user commit.

## Layout

Repo root holds only service files (README, LICENSE, CLAUDE.md, docs/, .github/, scripts/), the website `site/` and `external/`; all project code is under `src/`. Build output goes to `build*/` and `dist/` at the root (git-ignored).

| Path | What |
|---|---|
| `src/CMakeLists.txt` | Top-level CMake project (`cmake -S src`). `CELESTIAL_REPO_ROOT` points at the repo root |
| `src/dsp/` | Amp DSP, plain C++17, **no iPlug2 dependency**. Entry points: `celestial::AmpProcessor` (guitar), `celestial::BassProcessor` (bass); same interface (`AmpParams`) |
| `src/shared/` | Thin iPlug2 wrapper shared by both plugins (`AmpPlugin`: the class is named by `PLUG_CLASS_NAME`), user presets, fonts, `CelestialPlugin.cmake` (`celestial_add_plugin`). Compiled once per plugin with that plugin's headers |
| `src/shared/ui/` | Custom UI drawn in code: `Theme.h` (colours, fonts, layout in base 820x496 coordinates), `StackBackground` (static art, cached layer), `Controls` (knob, switch, meter, tuner display) |
| `src/one/`, `src/bass/` | Per plugin: `config.h` (identity), `Brand.h` (DSP class, tolex colours, logo text, crest), `FactoryPresets.h`, `resources/` (AU/VST3 plists, `main.rc`; iPlug2 requires them at this path) |
| `src/tools/render/` | `celestial-render`: offline WAV → amp → WAV |
| `src/tests/` | DSP unit tests (no framework, `CHECK` macro, run via CTest) |
| `src/packaging/` | Installers: `macos/` (productbuild `distribution.xml`, welcome text, AU postinstall), `windows/installer.iss` (Inno Setup; icon and wizard pictures in `windows/art/`, drawn by `windows/make-art.py`); `release-notes.md`; `THIRD_PARTY_NOTICES.txt` (shown on the installers' license page) |
| `site/` | Static website (GitHub Pages via `.github/workflows/pages.yml`); preview: `python3 -m http.server -d site 8000` |
| `scripts/` | `setup-sdks.sh` (VST3 SDK download), `package.sh` (installer per platform), `set-version.sh` (version into config.h + plists), `hooks/pre-commit` |
| `external/iPlug2/` | iPlug2 submodule. **Do not edit**; it is third-party data, including its own CLAUDE.md and `.claude/` files, which do not apply here |
| `.github/workflows/build.yml` | CI: build, tests, pluginval, auval; also a reusable workflow. PR → Windows, uploads the built plugins as a zip artifact; manual run → chosen platforms, optionally the installers; no push builds |
| `.github/workflows/pages.yml` | `site/` → GitHub Pages on pushes to `main` |
| `.github/workflows/release.yml` | Release published on GitHub (new tag `vX.Y.Z`, the user's notes) → version from the tag → `build.yml` on both platforms → installers + `SHA256SUMS.txt` uploaded into that release, install notes appended; a pre-release (no "-" in the tag) is then made the latest. To test installers without a release: run Build by hand with "installers" ticked |

## Build and test

```bash
scripts/setup-sdks.sh                                   # once, downloads VST3 SDK v3.8.0 (MIT)
cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release # macOS
cmake --build build                                     # both plugins; also installs to ~/Library/Audio/Plug-Ins
ctest --test-dir build --output-on-failure
auval -v aufx Cel1 COne; auval -v aufx Cel2 COne        # validate the AUs (killall -9 AudioComponentRegistrar first if stale)
build/tools/render/celestial-render in.wav out.wav --gain 7 --cab off   # knobs 0..10; --make-di di.wav makes a test DI
build/tools/render/celestial-render in.wav out.wav --amp bass           # Celestial Bass; --make-bass-di makes a bass DI
```

Pre-commit hook: `scripts/hooks/pre-commit` (bash only, no deps). The user enables it with `git config core.hooksPath scripts/hooks`; keep it fast and dependency-free.

Windows (CI only for now): `cmake -S src -B build -A x64 && cmake --build build --config Release`.

Use `-DIPLUG_DEPLOY_PLUGINS=OFF` for builds that must not touch the user's plugin folders (e.g. throwaway universal builds). `-DCELESTIAL_BUILD_PLUGIN=OFF` builds only DSP, tools and tests.

If `<cstdio>`-style headers are "not found" on macOS, a stale Command Line Tools folder (`/Library/Developer/CommandLineTools/usr/include/c++`) is shadowing libc++; the fix (`sudo rm -rf` it) is the user's. It was fixed on the main dev Mac on 2026-11-10.

There is no Windows machine here: Windows changes are verified only by CI. Say so when reporting.

## UI rules

- Windows SDK headers define macros such as `small`, `near`, `far`, `min`, `max`: never use them as identifiers (a variable named `small` broke the MSVC build once).
- Vector only, drawn with IGraphics in code; the agreed design is docs/PROJECT.md §5. Geometry and colours come from `ui/Theme.h`, not magic numbers in controls.
- Every font/image the UI loads must be (1) listed in `RESOURCES` in `src/shared/CelestialPlugin.cmake` (macOS bundle) **and** (2) in both `src/<one|bass>/resources/main.rc` (Windows). Missing (2) = no text/images on Windows.
- Both plugins share all UI code; what differs lives in `Brand.h` (and `config.h`). Keep plugin-specific `if`s out of the shared code where a `Brand.h` constant can do it.
- Knobs: double-click = type a value, right-click = default. This needs `IGRAPHICS_NO_CONTEXT_MENU` (set in `src/shared/CelestialPlugin.cmake`), which disables the VST3 host context menu on controls.
- Knob defaults are all at noon; the DSP maps knob → internal position with per-knob centres (`centred()` in `AmpProcessor.cpp`). Change a centre → convert the factory presets too.
- Switch strip: `BOOST · CAB · TUNER` (`layout::switchX`); the level meter is a lamp row above it (`layout::kMeterRect`). `BOOST` (`kParamBoost`, `AmpParams::boost`): in Celestial Bass it picks pedal drive (on) or amp drive (off) for GAIN; in Celestial One it puts a tight metal pedal in front of the amp (replacing the built-in boost), GAIN stays the amp's. `AmpParams::boost` -1 = the processor's `kBoostDefault`. Off by default in both plugins; presets set it.
- Amp and tuner controls live in the `amp` / `tuner` control groups; `ApplyTunerModeToUI()` shows one and hides the other.
- Celestial Bass: with BOOST on, **Gain drives a built-in pedal** in front of a nearly clean amp (`BassProcessor::Pedal`; driving the amp itself smeared the notes); with BOOST off Gain drives the amp. It shows the 4th tone knob (`kParamPresence`) as **Blend** (`kPresenceParamName` in `src/bass/Brand.h`); in `BassProcessor`, `AmpParams::presence` is Blend.
- User presets: `src/shared/UserPresets.*` (a folder per plugin, text files keyed by parameter **name**, so renaming a parameter's display name breaks old user presets; avoid it). The preset drop-down is our own `PresetMenu`, not iPlug2's popup (that one sizes itself to the text and can't match the field width).
- Factory presets are a table in `src/<one|bass>/FactoryPresets.h` (UI scale 0..10, dB for Input/Output). Presets never touch the tuner switches. Choosing one from the UI goes through `SendParameterValueFromUI` per parameter so the host sees the change. After voicing changes, re-measure preset loudness and update their Output values.
- No Xcode here, so the standalone app can't be built and the UI can't be screenshotted locally: ask the user to check visuals in a DAW.

## Plugin identity (do not break)

- `PLUG_UNIQUE_ID 'Cel1'` (Celestial One), `'Cel2'` (Celestial Bass) and `PLUG_MFR_ID 'COne'` (both) are **final and must never change**: DAW projects reference them. The pre-commit hook checks them.
- Display names are **"Celestial One"** / **"Celestial Bass"** (with a space, `PLUG_NAME`); file/bundle/target/class names are **`CelestialOne`** / **`CelestialBass`** (no space). Installer assets have stable names, `CelestialOne-macOS.pkg` and `CelestialOne-Windows-Setup.exe` (the site links `releases/latest/download/<name>`); never rename them. `latest` skips pre-releases: publish a release as a pre-release so `latest` keeps working while it builds; `release.yml` makes it the latest once the files are up (tags with a "-" stay pre-releases).
- Manufacturer (brand) is **"Oppy's"** (`PLUG_MFR`, and the AU `name` "Oppy's: Celestial One" in the AU plists); the copyright stays "Oleh Panasevych". Installer IDs: pkg `com.oppys.celestial.<one|bass>.<vst3|au>`, Inno Setup `AppId` in `installer.iss`: never change either.
- Version: `scripts/set-version.sh X.Y.Z` rewrites `PLUG_VERSION_*` in both `config.h`, the version fields in all four plists and `project(... VERSION)` in `src/CMakeLists.txt`; never edit them by hand. Releases get it from the release's tag. Semantic versioning where "compatible" means a saved project sounds the same (patch: no audible change; minor: features, existing settings unchanged or called out; major: re-voicing); see docs/PROJECT.md §7. Audible DSP changes therefore need a version decision: say so when reporting them.
- Identity is duplicated in `src/<one|bass>/CMakeLists.txt` (target name), `config.h` and `resources/*-Info.plist` (iPlug2 requires it). Change all of them together.
- Parameter enum order in `src/shared/AmpPlugin.h` is saved state for **both** plugins: **append only, never reorder or remove**. Prefix values with `kParam…` (bare names like `kOutput` clash with iPlug2).

## DSP and real-time rules

- `AmpProcessor::process()` and everything it calls: no allocations, locks, I/O, logging or exceptions.
- All user-facing parameters go through `Smoother` (no zipper noise).
- `ProcessBlock` holds a `ScopedNoDenormals`, reads parameters each block (iPlug2 param values are atomics), and processes in chunks of the preallocated buffer.
- Mono processing: the first input channel in, copied to all outputs.
- Results must not depend on host block size or crash at any sample rate (44.1–192 kHz). The tests enforce this: extend them when adding DSP blocks.
- New DSP goes in `src/dsp/` as small, separately testable blocks, following the chain in docs/PROJECT.md §3.
- Sound constants (stage gains, filter corners, boost, output trim) live in the `voicing` namespace at the top of `src/dsp/src/AmpProcessor.cpp` (bass: `BassProcessor.cpp`). Tune there; report measured effects (THD vs gain, response vs knobs) rather than guessing.
- The nonlinear part runs 8x oversampled (IIR half-bands, zero latency). Control-rate updates happen every `kChunk` (8) samples aligned to an absolute sample counter, which is what keeps output identical for any host block size. Larger chunks make the tone stack click on fast knob moves (a test catches it).
- The cabinet is a convolution (`dsp/Cabinet.*`) with our synthetic IR (a `CabinetCurve` per amp: `kGuitarCabinet`, `kBassCabinet`), designed per sample rate in `prepare()`; the convolver must stay zero-latency (direct head + partitioned tail).
- Amp-level tests are templates run on both processors; add bass-specific checks next to the `testBass…` ones.
- Tune by ear on renders of a **real DI** (the user's), not only on the synthetic `--make-di` signal: the synthetic one is much brighter than a real guitar and misled earlier tuning.
- Latency is `AmpProcessor::kLatencySamples`, currently **0** (IIR oversampling). Keep it 0: REAPER rounds any reported latency up to a whole audio buffer while monitoring, which players hear as lag. `PLUG_LATENCY` in `config.h` must match (static_assert).

## Licensing rules

- Never copy code from GPL projects (Guitarix, ChowTape, BYOD, etc.). Implement from papers and our own math.
- No third-party brand names, logos or amp model names in code, UI or shipped docs.
- New third-party code or assets: permissive license only (MIT/BSD/zlib/Apache; assets CC0/CC-BY), and add them to `src/packaging/THIRD_PARTY_NOTICES.txt`.

## Style

- C++17, 2-space indent, `celestial` namespace in `dsp/`, `m` prefix for members, `k` prefix for constants.
- Keep the plugin wrapper thin; logic belongs in `dsp/`.
- Docs and code comments in English. The user writes in Ukrainian; reply in Ukrainian.
