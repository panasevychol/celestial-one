# Celestial One

A free, open-source guitar amp plugin: one amp head and a built-in cabinet. VST3 for Windows and macOS, plus Audio Unit on macOS.

> **Status:** early skeleton. The plugin currently passes audio through with an `Output` level control. The amp sound comes next (see [docs/PROJECT.md](docs/PROJECT.md)).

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
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The build copies the plugin to `~/Library/Audio/Plug-Ins/VST3` and `~/Library/Audio/Plug-Ins/Components`, so you can open it in your DAW right away. Add `-DIPLUG_DEPLOY_PLUGINS=OFF` to skip that.

Windows:

```bash
cmake -S . -B build -A x64
cmake --build build --config Release
```

### Tests and tools

```bash
ctest --test-dir build -C Release --output-on-failure
build/tools/render/celestial-render in.wav out.wav --output -6
```

`celestial-render` runs a WAV file through the amp DSP offline, without a DAW.

### Packaging

```bash
scripts/package.sh macos build dist     # or: windows
```

## Project layout

| Path | What |
|---|---|
| `dsp/` | Amp DSP as plain C++, no framework dependency |
| `plugin/` | iPlug2 wrapper: parameters, UI, plugin identity (`config.h`) |
| `tools/render/` | Offline WAV renderer |
| `tests/` | DSP unit tests |
| `packaging/` | Files that go into the release zips |
| `scripts/` | SDK setup and packaging |
| `external/iPlug2/` | iPlug2 framework (git submodule) |

## License

MIT, see [LICENSE](LICENSE). Third-party components: [packaging/THIRD_PARTY_NOTICES.txt](packaging/THIRD_PARTY_NOTICES.txt).
