#!/usr/bin/env bash
# Packages built plugins into a zip for distribution.
#
#   scripts/package.sh <macos|windows> <build-dir> <dist-dir>
#
# One zip with both plugins (Celestial One and Celestial Bass).
# macOS: ad-hoc signs the bundles (required on Apple Silicon), then zips VST3 + AU.
# Windows: zips the VST3 bundles.
set -euo pipefail

PLATFORM="$1"
BUILD_DIR="$2"
mkdir -p "$3"
DIST_DIR="$(cd "$3" && pwd)"

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
NAME="CelestialOne"                  # package (zip and folder) name
PLUGINS=(CelestialOne CelestialBass) # bundles in it
VERSION="$(git -C "$ROOT" describe --tags --always --dirty 2>/dev/null || echo dev)"
VERSION="${VERSION#v}"

# iPlug2 puts bundles in <build>/out (single-config) or <build>/out/<Config> (multi-config).
VST3_BUNDLE="$(find "$BUILD_DIR/out" -maxdepth 2 -type d -name "$NAME.vst3" | head -1)"
if [ -z "$VST3_BUNDLE" ]; then
  echo "no $NAME.vst3 found under $BUILD_DIR/out" >&2
  exit 1
fi
OUT_DIR="$(dirname "$VST3_BUNDLE")"
STAGE="$DIST_DIR/$NAME"
rm -rf "$STAGE"
mkdir -p "$STAGE"

cp "$ROOT/LICENSE" "$STAGE/LICENSE.txt"
cp "$ROOT/src/packaging/THIRD_PARTY_NOTICES.txt" "$STAGE/"

case "$PLATFORM" in
  macos)
    for plugin in "${PLUGINS[@]}"; do
      for bundle in "$plugin.vst3" "$plugin.component"; do
        codesign --force --deep --sign - "$OUT_DIR/$bundle"
        cp -R "$OUT_DIR/$bundle" "$STAGE/"
      done
    done
    cp "$ROOT/src/packaging/README-macos.txt" "$STAGE/README.txt"
    ZIP="$DIST_DIR/$NAME-$VERSION-macos.zip"
    rm -f "$ZIP"
    (cd "$DIST_DIR" && ditto -c -k --norsrc --noextattr --noacl --keepParent "$NAME" "$ZIP")
    ;;
  windows)
    for plugin in "${PLUGINS[@]}"; do
      cp -R "$OUT_DIR/$plugin.vst3" "$STAGE/"
    done
    cp "$ROOT/src/packaging/README-windows.txt" "$STAGE/README.txt"
    ZIP="$DIST_DIR/$NAME-$VERSION-windows-x64.zip"
    rm -f "$ZIP"
    (cd "$DIST_DIR" && 7z a -tzip -bso0 "$(basename "$ZIP")" "$NAME")
    ;;
  *)
    echo "unknown platform: $PLATFORM" >&2
    exit 2
    ;;
esac

rm -rf "$STAGE"
echo "Created $ZIP"
