Celestial One and Celestial Bass — free guitar and bass amp plugins
(VST3 + Audio Unit, macOS, Apple Silicon + Intel)

INSTALL
  Copy "CelestialOne.vst3" and "CelestialBass.vst3"
      into  ~/Library/Audio/Plug-Ins/VST3/
  Copy "CelestialOne.component" and "CelestialBass.component"
      into  ~/Library/Audio/Plug-Ins/Components/
  (In Finder: Go -> Go to Folder... and paste the path.)
  You can install just one of them.

MACOS SECURITY WARNING
  The plugins are not notarized by Apple yet, so macOS blocks files downloaded
  from the internet. After copying, run this once in Terminal:

      xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Celestial*.vst3 ~/Library/Audio/Plug-Ins/Components/Celestial*.component

  Then restart your DAW (Logic: it may need a plugin rescan in Settings -> Plug-in Manager).

USAGE
  Celestial One: guitar amp. Celestial Bass: bass amp. Put one on a mono track
  (or the left channel of a stereo track). The first input channel is processed;
  output is mono or dual-mono.

Source code and issues: https://github.com/panasevychol/celestial-one
License: MIT (see LICENSE.txt). Third-party licenses: THIRD_PARTY_NOTICES.txt
