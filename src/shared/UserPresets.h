#pragma once

// User presets saved as small text files, one per preset, in a folder per plugin:
//   macOS:   ~/Library/Application Support/<CelestialOne|CelestialBass>/Presets/<name>.c1preset
//   Windows: %LOCALAPPDATA%\<CelestialOne|CelestialBass>\Presets\<name>.c1preset
// Format: a header line, then "Parameter Name=value" lines. Keyed by parameter name (not index)
// so presets keep working when parameters are added. UI thread only.

#include <map>
#include <string>
#include <vector>

class UserPresetStore
{
public:
  using Values = std::map<std::string, double>; // parameter name -> value

  struct Preset
  {
    std::string name;
    Values values;
  };

  explicit UserPresetStore(std::string directory);

  // Re-reads the preset folder (sorted by name, case-insensitive).
  void refresh();
  const std::vector<Preset>& presets() const { return mPresets; }

  // Index of the preset with this name (case-insensitive), or -1.
  int indexOf(const std::string& name) const;

  // Writes (or overwrites) a preset and refreshes. Returns its index, or -1 on failure.
  // Never throws.
  int save(const std::string& name, const Values& values);

  // Name usable as a file name: trimmed, path characters removed, at most kMaxNameBytes bytes
  // (cut on a UTF-8 character boundary).
  static constexpr size_t kMaxNameBytes = 60;
  static std::string sanitize(const std::string& name);

  static std::string defaultDirectory(const char* pluginFolder); // e.g. BUNDLE_NAME

private:
  std::string mDir;
  std::vector<Preset> mPresets;
};
