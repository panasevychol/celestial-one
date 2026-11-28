# Celestial One

**Free, open-source guitar and bass amp plugins.** VST3 for Windows and macOS, plus Audio Unit on macOS.

**🌙 Website, sound demos and downloads: <https://panasevychol.github.io/celestial-one/>**

<p align="center">
  <img src="site/img/celestial-one.jpg" alt="Celestial One, the guitar amp" width="49%">
  <img src="site/img/celestial-bass.jpg" alt="Celestial Bass, the bass amp" width="49%">
</p>

Two plugins, each an amp head with a built-in cabinet:

- **Celestial One** (guitar): from glassy cleans to tight high gain on one Gain knob. **BOOST** puts a tight drive pedal in front for modern metal.
- **Celestial Bass** (bass): a round, clean bass amp that growls when pushed. With **BOOST** on, Gain drives a built-in pedal, and **Blend** keeps the clean low end under the dirt.

Both have Input, Gain, Bass, Mid, Treble, Presence (Blend on the bass), Master and Output, a cabinet you can switch off to use your own impulse responses, a built-in tuner with mute, a level meter, and factory and user presets. Zero latency, mono in, mono or dual-mono out.

Made by **Oleh Panasevych** ([@panasevychol](https://github.com/panasevychol)), releasing as **Oppy's**.

> **Version 1.0:** the first release, ready for recording and playing live. Updates follow [semantic versioning](docs/PROJECT.md#versioning): your projects keep sounding the same within 1.x. Feedback is very welcome.

## Download

Installers for both plugins; choose which plugins (and on macOS, which formats) to install:

- **macOS** (Apple Silicon + Intel, VST3 + AU): [`CelestialOne-macOS.pkg`](https://github.com/panasevychol/celestial-one/releases/latest/download/CelestialOne-macOS.pkg)
- **Windows** (64-bit, VST3): [`CelestialOne-Windows-Setup.exe`](https://github.com/panasevychol/celestial-one/releases/latest/download/CelestialOne-Windows-Setup.exe)

The installers are not notarized by Apple or code-signed for Windows yet, so the system warns the first time you open them:

- **macOS:** open **System Settings → Privacy & Security**, scroll down and click **Open Anyway** (older macOS: right-click the file → **Open**).
- **Windows:** in the SmartScreen dialog, click **More info → Run anyway**.

Every [release](https://github.com/panasevychol/celestial-one/releases) lists SHA-256 checksums of the files. More install notes are on the [website](https://panasevychol.github.io/celestial-one/#install).

## Feedback

Questions, ideas, or something you made with the plugins: [GitHub Discussions](https://github.com/panasevychol/celestial-one/discussions). Bugs: post them in [Q&A](https://github.com/panasevychol/celestial-one/discussions/categories/q-a), with your OS, DAW and plugin version.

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
scripts/set-version.sh 1.2.3            # write a version into both plugins (CI does this from the release tag)
```

A release starts on GitHub: publish a release with a new tag `vMAJOR.MINOR.PATCH` (ideally as a pre-release, so the download links keep pointing at the previous version while it builds). `.github/workflows/release.yml` then writes the version from the tag, builds and validates both platforms, uploads the installers and `SHA256SUMS.txt` into that release, appends the install notes and makes it the latest release.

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
| `docs/` | [Design notes](docs/PROJECT.md): signal chain, UI design, how the sound was tuned |
| `external/iPlug2/` | iPlug2 framework (git submodule) |

## Contributing

Ideas and bug reports go to [Discussions](https://github.com/panasevychol/celestial-one/discussions). If you want to contribute code, start a discussion first. A few rules keep the project free to share:

- Write DSP from papers and your own math; never copy code from GPL projects.
- No third-party amp brand names, logos or model names in code, UI or docs.
- New third-party code or assets need a permissive license (MIT, BSD, zlib, Apache; CC0 or CC-BY for assets) and an entry in [THIRD_PARTY_NOTICES.txt](src/packaging/THIRD_PARTY_NOTICES.txt).
- The audio thread never allocates, locks or logs, and output must not depend on the host's block size: the tests check this.

[docs/PROJECT.md](docs/PROJECT.md) explains the design; [CLAUDE.md](CLAUDE.md) holds the project rules in short form (it doubles as instructions for AI coding assistants).

## Credits and license

Built with [iPlug2](https://github.com/iPlug2/iPlug2) (zlib-style license) and the Steinberg VST3 SDK (MIT). Fonts: Uncial Antiqua (SIL OFL) and Roboto (Apache 2.0). Full notices: [THIRD_PARTY_NOTICES.txt](src/packaging/THIRD_PARTY_NOTICES.txt).

Celestial One and Celestial Bass are released under the [MIT License](LICENSE), © 2026 Oleh Panasevych.

VST is a registered trademark of Steinberg Media Technologies GmbH. Audio Unit is a trademark of Apple Inc.
