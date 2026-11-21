# Celestial One

Free, open-source amp plugins: **Celestial One** (guitar) and **Celestial Bass** (bass), each one amp head with a built-in cabinet. VST3 for Windows and macOS, plus Audio Unit on macOS. Both come in the same zip.

> **Status:** first playable version: Input, Gain, Bass, Mid, Treble, Presence, Master, Output, a Cab switch, a built-in tuner, factory and user presets, with the custom amp-stack UI. Not released yet (see [docs/PROJECT.md](docs/PROJECT.md)).

## Download

Builds come from CI as zip files: see the latest [GitHub Release](https://github.com/panasevychol/celestial-one/releases) or the artifacts of the latest **Build** workflow run. Each zip contains a `README.txt` with install steps.

## Building from source

### Requirements

- CMake 3.20+ and Git
- **macOS:** Xcode Command Line Tools, Ninja (`brew install cmake ninja`)
- **Windows:** Visual Studio 2022 or newer with "Desktop development with C++", and Git Bash

### Steps

```bash
git clone --recurse-submodules https://github.com/panasevychol/celestial-one.git
cd celestial-one
scripts/setup-sdks.sh            # downloads the VST3 SDK (MIT)
```

macOS:

```bash
cmake -S src -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The build copies the plugin to `~/Library/Audio/Plug-Ins/VST3` and `~/Library/Audio/Plug-Ins/Components`, so you can open it in your DAW right away. Add `-DIPLUG_DEPLOY_PLUGINS=OFF` to skip that.

Windows:

```bash
cmake -S src -B build -A x64
cmake --build build --config Release
```

### Tests and tools

```bash
ctest --test-dir build -C Release --output-on-failure
build/tools/render/celestial-render in.wav out.wav --gain 7 --mid 8 --cab on
build/tools/render/celestial-render --make-di di.wav   # synthetic guitar DI for quick tests
build/tools/render/celestial-render bass-di.wav out.wav --amp bass --gain 6   # Celestial Bass
build/tools/render/celestial-render --make-bass-di bass-di.wav
```

`celestial-render` runs a WAV file through the amp DSP offline, without a DAW. Knobs use the 0..10 scale; it also prints the peak level and CPU load.

### Git hooks

Light pre-commit checks (whitespace/conflict markers, files over 1 MB, build output, plugin IDs unchanged). Enable once per clone:

```bash
git config core.hooksPath scripts/hooks
```

### Packaging

```bash
scripts/package.sh macos build dist     # or: windows
```

## Project layout

| Path | What |
|---|---|
| `src/CMakeLists.txt` | Top-level CMake project |
| `src/dsp/` | Amp DSP as plain C++, no framework dependency (guitar and bass) |
| `src/shared/` | iPlug2 wrapper and UI shared by both plugins |
| `src/one/`, `src/bass/` | Per plugin: identity (`config.h`), look and DSP choice (`Brand.h`), factory presets, resources |
| `src/tools/render/` | Offline WAV renderer |
| `src/tests/` | DSP unit tests |
| `src/packaging/` | Files that go into the release zips |
| `scripts/` | SDK setup, packaging, git hooks |
| `external/iPlug2/` | iPlug2 framework (git submodule) |

## License

MIT, see [LICENSE](LICENSE). Third-party components: [src/packaging/THIRD_PARTY_NOTICES.txt](src/packaging/THIRD_PARTY_NOTICES.txt).
