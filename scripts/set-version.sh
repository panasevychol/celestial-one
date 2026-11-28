#!/usr/bin/env bash
# Writes a release version into both plugins: config.h (PLUG_VERSION_STR / _HEX), the AU and
# VST3 Info.plists, and the CMake project version (src/CMakeLists.txt). CI runs it with the version from the release's tag (v1.2.3 -> 1.2.3).
#
#   scripts/set-version.sh 1.2.3       # rewrite the files
#   scripts/set-version.sh --check     # print the version and fail if the files disagree
#
# The hex form is iPlug2's: major << 16 | minor << 8 | patch (1.0.0 -> 0x00010000 = 65536), so each
# part must be 0..255 (major up to 65535).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PLUGINS=("one:CelestialOne" "bass:CelestialBass")

if [ "${1:-}" = "--check" ]; then
  versions=""
  for p in "${PLUGINS[@]}"; do
    dir="${p%%:*}"; name="${p#*:}"
    v=$(sed -n 's/^#define PLUG_VERSION_STR "\(.*\)"/\1/p' "$ROOT/src/$dir/config.h")
    versions="$versions $v"
    for plist in "$ROOT/src/$dir/resources/$name-AU-Info.plist" "$ROOT/src/$dir/resources/$name-VST3-Info.plist"; do
      grep -q "<string>$v</string>" "$plist" || { echo "version $v (config.h) not in $plist" >&2; exit 1; }
    done
  done
  first=$(echo $versions | awk '{print $1}')
  for v in $versions; do
    [ "$v" = "$first" ] || { echo "plugins disagree on the version:$versions" >&2; exit 1; }
  done
  echo "$first"
  exit 0
fi

VERSION="${1:?usage: set-version.sh <major.minor.patch> | --check}"
VERSION="${VERSION#v}"
if ! [[ "$VERSION" =~ ^([0-9]+)\.([0-9]+)\.([0-9]+)$ ]]; then
  echo "version must be major.minor.patch, got '$VERSION'" >&2
  exit 2
fi
MAJOR=${BASH_REMATCH[1]}; MINOR=${BASH_REMATCH[2]}; PATCH=${BASH_REMATCH[3]}
if [ "$MAJOR" -gt 65535 ] || [ "$MINOR" -gt 255 ] || [ "$PATCH" -gt 255 ]; then
  echo "version parts out of range (major <= 65535, minor and patch <= 255)" >&2
  exit 2
fi
INT=$(( (MAJOR << 16) | (MINOR << 8) | PATCH ))
HEX=$(printf '0x%08x' "$INT")

for p in "${PLUGINS[@]}"; do
  dir="${p%%:*}"; name="${p#*:}"
  config="$ROOT/src/$dir/config.h"
  sed -i.bak \
    -e "s/^#define PLUG_VERSION_HEX .*/#define PLUG_VERSION_HEX $HEX/" \
    -e "s/^#define PLUG_VERSION_STR .*/#define PLUG_VERSION_STR \"$VERSION\"/" \
    "$config"
  for kind in AU VST3; do
    plist="$ROOT/src/$dir/resources/$name-$kind-Info.plist"
    # CFBundleShortVersionString / CFBundleVersion: the line after the key.
    sed -i.bak \
      -e "/<key>CFBundleShortVersionString<\/key>/{n;s/<string>.*<\/string>/<string>$VERSION<\/string>/;}" \
      -e "/<key>CFBundleVersion<\/key>/{n;s/<string>.*<\/string>/<string>$VERSION<\/string>/;}" \
      -e "s/\(<string>$name v\)[0-9.]*\( \)/\1$VERSION\2/" \
      -e "/<key>AudioUnit Version<\/key>/{n;s/<string>.*<\/string>/<string>$HEX<\/string>/;}" \
      -e "/<key>version<\/key>/{n;s/<integer>.*<\/integer>/<integer>$INT<\/integer>/;}" \
      "$plist"
  done
done
sed -i.bak -E "s/^(project\(CelestialOne VERSION )[0-9.]+/\1$VERSION/" "$ROOT/src/CMakeLists.txt"
find "$ROOT/src" -maxdepth 1 -name 'CMakeLists.txt.bak' -delete
find "$ROOT/src/one" "$ROOT/src/bass" -name '*.bak' -delete

"$0" --check >/dev/null
echo "version $VERSION ($HEX) written"
