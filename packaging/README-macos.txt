Celestial One — free guitar amp plugin (VST3 + Audio Unit, macOS, Apple Silicon + Intel)

INSTALL
  Copy "CelestialOne.vst3"      into  ~/Library/Audio/Plug-Ins/VST3/
  Copy "CelestialOne.component" into  ~/Library/Audio/Plug-Ins/Components/
  (In Finder: Go -> Go to Folder... and paste the path.)

MACOS SECURITY WARNING
  The plugin is not notarized by Apple yet, so macOS blocks files downloaded
  from the internet. After copying, run this once in Terminal:

      xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/CelestialOne.vst3 ~/Library/Audio/Plug-Ins/Components/CelestialOne.component

  Then restart your DAW (Logic: it may need a plugin rescan in Settings -> Plug-in Manager).

USAGE
  Put it on a mono guitar track (or the left channel of a stereo track).
  The first input channel is processed; output is mono or dual-mono.

Source code and issues: https://github.com/panasevychol/celestial-one
License: MIT (see LICENSE.txt). Third-party licenses: THIRD_PARTY_NOTICES.txt
