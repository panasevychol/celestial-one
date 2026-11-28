# Celestial One

Free, open-source amp plugins: **Celestial One** (guitar) and **Celestial Bass** (bass), each one amp head with a built-in cabinet. VST3 for Windows and macOS, plus Audio Unit on macOS. Made by **Oppy's**. Website: <https://panasevychol.github.io/celestial-one/>.

> **Status:** first playable version: Input, Gain, Bass, Mid, Treble, Presence, Master, Output, a Cab switch, a built-in tuner, factory and user presets, with the custom amp-stack UI. Not released yet (see [docs/PROJECT.md](docs/PROJECT.md)).

## Download

Installers for both plugins (pick which ones to install):

- **macOS** (Apple Silicon + Intel, VST3 + AU): [`CelestialOne-macOS.pkg`](https://github.com/panasevychol/celestial-one/releases/latest/download/CelestialOne-macOS.pkg)
- **Windows** (64-bit, VST3): [`CelestialOne-Windows-Setup.exe`](https://github.com/panasevychol/celestial-one/releases/latest/download/CelestialOne-Windows-Setup.exe)

They are not notarized (macOS) or code-signed (Windows) yet, so the OS warns the first time: see the install notes on the [website](https://panasevychol.github.io/celestial-one/#install) or the [release page](https://github.com/panasevychol/celestial-one/releases), which also lists SHA-256 checksums.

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

### Installers and releases

```bash
scripts/package.sh macos build dist     # dist/CelestialOne-macOS.pkg (Windows: CelestialOne-Windows-Setup.exe, needs Inno Setup 6)
scripts/set-version.sh 1.2.3            # write a version into both plugins (CI does this from the tag)
```

A release is a pushed tag `vMAJOR.MINOR.PATCH`: `.github/workflows/release.yml` writes the version from the tag, builds and validates both platforms, and publishes a GitHub Release with the installers and `SHA256SUMS.txt`.

### Website

`site/` is a static page, published by `.github/workflows/pages.yml`. Preview it locally with `python3 -m http.server -d site 8000` and open <http://localhost:8000>. See [site/README.md](site/README.md).

## Project layout

| Path | What |
|---|---|
| `src/CMakeLists.txt` | Top-level CMake project |
| `src/dsp/` | Amp DSP as plain C++, no framework dependency (guitar and bass) |
| `src/shared/` | iPlug2 wrapper and UI shared by both plugins |
| `src/one/`, `src/bass/` | Per plugin: identity (`config.h`), look and DSP choice (`Brand.h`), factory presets, resources |
| `src/tools/render/` | Offline WAV renderer |
| `src/tests/` | DSP unit tests |
| `src/packaging/` | Installer definitions (macOS pkg, Windows Inno Setup), release notes, third-party notices |
| `site/` | Website (GitHub Pages) |
| `scripts/` | SDK setup, installers, version, git hooks |
| `external/iPlug2/` | iPlug2 framework (git submodule) |

## License

MIT, see [LICENSE](LICENSE). Third-party components: [src/packaging/THIRD_PARTY_NOTICES.txt](src/packaging/THIRD_PARTY_NOTICES.txt).
