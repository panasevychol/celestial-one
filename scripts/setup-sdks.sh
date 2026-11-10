#!/usr/bin/env bash
# Downloads the third-party SDKs that are not stored in git (VST3 SDK, MIT).
# Run once after cloning, from any directory.
set -euo pipefail

VST3_SDK_TAG="v3.8.0_build_66"

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IPLUG_DEPS="$ROOT/external/iPlug2/Dependencies/IPlug"

if [ ! -f "$ROOT/external/iPlug2/iPlug2.cmake" ]; then
  git -C "$ROOT" submodule update --init external/iPlug2
fi

if [ -f "$IPLUG_DEPS/VST3_SDK/pluginterfaces/vst/ivstaudioprocessor.h" ]; then
  echo "VST3 SDK already present."
else
  echo "Downloading VST3 SDK $VST3_SDK_TAG..."
  (cd "$IPLUG_DEPS" && ./download-vst3-sdk.sh "$VST3_SDK_TAG")
fi
