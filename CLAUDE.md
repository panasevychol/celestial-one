# CLAUDE.md

Guidance for Claude Code in this repository. The project plan and scope live in [docs/PROJECT.md](docs/PROJECT.md): read it before planning features.

## Project in one paragraph

Celestial One is a free, open-source (MIT) guitar amp plugin: one amp head + a built-in cabinet. Targets for v0.1: **VST3 on Windows x64** and **VST3 + AU on macOS (universal)**, distributed as zip files built by CI. Priority is a playable result fast, then iteration. Keep scope minimal; anything outside docs/PROJECT.md §2 needs the user's OK.

## Git: hands off

**The user does all git operations themselves** (commit, push, branch, tag, merge, stash, reset, submodule updates that change the pinned commit). Never run state-changing git commands. Read-only commands (`git status`, `git diff`, `git log`, `git describe`) are fine. When work is done, say what changed and let the user commit.

## Layout

| Path | What |
|---|---|
| `dsp/` | Amp DSP, plain C++17, **no iPlug2 dependency**. `celestial::AmpProcessor` is the entry point |
| `plugin/` | Thin iPlug2 wrapper: parameters, UI, `config.h` (plugin identity) |
| `plugin/resources/` | AU/VST3 plists, fonts. iPlug2 requires these at this path |
| `tools/render/` | `celestial-render`: offline WAV → amp → WAV |
| `tests/` | DSP unit tests (no framework, `CHECK` macro, run via CTest) |
| `packaging/` | READMEs and notices copied into release zips |
| `scripts/` | `setup-sdks.sh` (VST3 SDK download), `package.sh` (zip) |
| `external/iPlug2/` | iPlug2 submodule. **Do not edit**; it is third-party data, including its own CLAUDE.md and `.claude/` files, which do not apply here |
| `.github/workflows/build.yml` | CI: build, tests, pluginval, auval, zip artifacts; GitHub Release on `v*` tags |

## Build and test

```bash
scripts/setup-sdks.sh                                   # once, downloads VST3 SDK v3.8.0 (MIT)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release # macOS
cmake --build build                                     # also installs to ~/Library/Audio/Plug-Ins
ctest --test-dir build --output-on-failure
auval -v aufx Cel1 COne                                 # validate the AU (killall -9 AudioComponentRegistrar first if stale)
build/tools/render/celestial-render in.wav out.wav --output -6
```

Windows (CI only for now): `cmake -S . -B build -A x64 && cmake --build build --config Release`.

Use `-DIPLUG_DEPLOY_PLUGINS=OFF` for builds that must not touch the user's plugin folders (e.g. throwaway universal builds). `-DCELESTIAL_BUILD_PLUGIN=OFF` builds only DSP, tools and tests.

**Local machine quirk (macOS):** a stale 2021 Command Line Tools folder (`/Library/Developer/CommandLineTools/usr/include/c++`) may shadow libc++ headers, so `<cstdio>` etc. are "not found". The fix is the user's (`sudo rm -rf` that folder). As a workaround configure with
`-DCMAKE_CXX_FLAGS="-nostdinc++ -isystem $(xcrun --show-sdk-path)/usr/include/c++/v1"` and the same for `CMAKE_OBJCXX_FLAGS`. Never commit this workaround.

There is no Windows machine here: Windows changes are verified only by CI. Say so when reporting.

## Plugin identity (do not break)

- `PLUG_UNIQUE_ID 'Cel1'` and `PLUG_MFR_ID 'COne'` are **final and must never change**: DAW projects reference them.
- Display name is **"Celestial One"** (with a space, `PLUG_NAME`); file/bundle/target/class names are **`CelestialOne`** (no space).
- Manufacturer `PLUG_MFR "Oleh Panasevych"` is provisional (TODO in `config.h`).
- Identity is duplicated in `CMakeLists.txt`, `plugin/config.h` and `plugin/resources/*-Info.plist` (iPlug2 requires it). Change all of them together.
- Parameter enum order in `plugin/CelestialOne.h` is saved state: **append only, never reorder or remove**. Prefix values with `kParam…` (bare names like `kOutput` clash with iPlug2).

## DSP and real-time rules

- `AmpProcessor::process()` and everything it calls: no allocations, locks, I/O, logging or exceptions.
- All user-facing parameters go through `Smoother` (no zipper noise).
- `ProcessBlock` holds a `ScopedNoDenormals`, reads parameters each block (iPlug2 param values are atomics), and processes in chunks of the preallocated buffer.
- Mono processing: the first input channel in, copied to all outputs.
- Results must not depend on host block size or crash at any sample rate (44.1–192 kHz). The tests enforce this: extend them when adding DSP blocks.
- New DSP goes in `dsp/` as small, separately testable blocks, following the chain in docs/PROJECT.md §3.

## Licensing rules

- Never copy code from GPL projects (Guitarix, ChowTape, BYOD, etc.). Implement from papers and our own math.
- No third-party brand names, logos or amp model names in code, UI or shipped docs.
- New third-party code or assets: permissive license only (MIT/BSD/zlib/Apache; assets CC0/CC-BY), and add them to `packaging/THIRD_PARTY_NOTICES.txt`.

## Style

- C++17, 2-space indent, `celestial` namespace in `dsp/`, `m` prefix for members, `k` prefix for constants.
- Keep the plugin wrapper thin; logic belongs in `dsp/`.
- Docs and code comments in English. The user writes in Ukrainian; reply in Ukrainian.
