#!/usr/bin/env bash
# Builds the installer for one platform from built plugins.
#
#   scripts/package.sh <macos|windows> <build-dir> <dist-dir>
#
# macOS:   <dist>/CelestialOne-macOS.pkg          (VST3 + AU of both plugins, each an optional choice)
# Windows: <dist>/CelestialOne-Windows-Setup.exe  (VST3 of both plugins, each an optional component)
# The file names are stable on purpose: the website links releases/latest/download/<name>.
# The version comes from src/*/config.h (scripts/set-version.sh writes it; CI sets it from the tag).
set -euo pipefail

PLATFORM="$1"
BUILD_DIR="$(cd "$2" && pwd)"
mkdir -p "$3"
DIST_DIR="$(cd "$3" && pwd)"

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PACKAGING="$ROOT/src/packaging"
PLUGINS=(CelestialOne CelestialBass)
VERSION="$("$ROOT/scripts/set-version.sh" --check)"

# iPlug2 puts bundles in <build>/out (single-config) or <build>/out/<Config> (multi-config).
FIRST="$(find "$BUILD_DIR/out" -maxdepth 2 -type d -name "${PLUGINS[0]}.vst3" | head -1)"
if [ -z "$FIRST" ]; then
  echo "no ${PLUGINS[0]}.vst3 found under $BUILD_DIR/out" >&2
  exit 1
fi
OUT_DIR="$(dirname "$FIRST")"

WORK="$DIST_DIR/.installer-work"
rm -rf "$WORK"
mkdir -p "$WORK"
# The license page shows our license and the third-party notices.
{ cat "$ROOT/LICENSE"; printf '\n\n'; cat "$PACKAGING/THIRD_PARTY_NOTICES.txt"; } > "$WORK/license.txt"

case "$PLATFORM" in
  macos)
    # pkgbuild component: <id-suffix> <bundle> <install folder> [scripts dir]
    component() {
      local name="$1" bundle="$2" location="$3" scripts="${4:-}"
      local root="$WORK/root-$name"
      mkdir -p "$root"
      cp -R "$OUT_DIR/$bundle" "$root/"
      # Ad-hoc signature: required for arm64 code to load; no paid certificate involved.
      codesign --force --deep --sign - "$root/$bundle"
      # Not relocatable: otherwise Installer "upgrades" a copy of the bundle found elsewhere on disk
      # (e.g. a dev build) instead of installing into the plug-in folder.
      pkgbuild --analyze --root "$root" "$WORK/$name.plist" >/dev/null
      plutil -replace 0.BundleIsRelocatable -bool NO "$WORK/$name.plist"
      local args=(--root "$root" --component-plist "$WORK/$name.plist" --install-location "$location"
        --identifier "com.oppys.celestial.${name/-/.}" --version "$VERSION")
      [ -n "$scripts" ] && args+=(--scripts "$scripts")
      pkgbuild "${args[@]}" "$WORK/pkgs/$name.pkg" >/dev/null
    }
    mkdir -p "$WORK/pkgs" "$WORK/resources"
    component one-vst3  CelestialOne.vst3       /Library/Audio/Plug-Ins/VST3
    component one-au    CelestialOne.component  /Library/Audio/Plug-Ins/Components "$PACKAGING/macos/scripts-au"
    component bass-vst3 CelestialBass.vst3      /Library/Audio/Plug-Ins/VST3
    component bass-au   CelestialBass.component /Library/Audio/Plug-Ins/Components "$PACKAGING/macos/scripts-au"

    cp "$PACKAGING/macos/welcome.txt" "$WORK/license.txt" "$WORK/resources/"
    sed "s/@VERSION@/$VERSION/g" "$PACKAGING/macos/distribution.xml" > "$WORK/distribution.xml"
    OUT="$DIST_DIR/CelestialOne-macOS.pkg"
    rm -f "$OUT"
    productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK/pkgs" \
      --resources "$WORK/resources" --version "$VERSION" "$OUT" >/dev/null
    ;;
  windows)
    ISCC="$(command -v iscc || command -v ISCC || true)"
    for candidate in "/c/Program Files (x86)/Inno Setup 6/ISCC.exe" "/c/Program Files/Inno Setup 6/ISCC.exe"; do
      [ -z "$ISCC" ] && [ -f "$candidate" ] && ISCC="$candidate"
    done
    if [ -z "$ISCC" ]; then
      echo "Inno Setup 6.6+ (ISCC.exe) not found; install it with: choco upgrade innosetup" >&2
      exit 1
    fi
    win() { cygpath -w "$1"; }
    OUT="$DIST_DIR/CelestialOne-Windows-Setup.exe"
    rm -f "$OUT"
    # MSYS would rewrite the /D... switches as paths; keep them as they are.
    MSYS2_ARG_CONV_EXCL='*' "$ISCC" /Q \
      "/DAppVersion=$VERSION" "/DOutDir=$(win "$OUT_DIR")" "/DLicense=$(win "$WORK/license.txt")" \
      "/DOutputDir=$(win "$DIST_DIR")" "$(win "$PACKAGING/windows/installer.iss")"
    ;;
  *)
    echo "unknown platform: $PLATFORM" >&2
    exit 2
    ;;
esac

rm -rf "$WORK"
echo "Created $OUT (version $VERSION)"
