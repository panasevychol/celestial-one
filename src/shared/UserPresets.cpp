#include "UserPresets.h"

#include "IPlugPaths.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace {
constexpr const char* kExtension = ".c1preset";
constexpr const char* kHeader = "Celestial One preset v1";

std::string lower(std::string s)
{
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return char(std::tolower(c)); });
  return s;
}

fs::path toPath(const std::string& utf8)
{
#if defined(_WIN32)
  return fs::u8path(utf8);
#else
  return fs::path(utf8);
#endif
}

std::string fromPath(const fs::path& p)
{
#if defined(_WIN32)
  return p.u8string();
#else
  return p.string();
#endif
}
} // namespace

UserPresetStore::UserPresetStore(std::string directory)
: mDir(std::move(directory))
{
  refresh();
}

std::string UserPresetStore::defaultDirectory(const char* pluginFolder)
{
  try
  {
    WDL_String base;
    iplug::AppSupportPath(base);
    return fromPath(toPath(base.Get()) / pluginFolder / "Presets");
  }
  catch (...)
  {
    return {}; // no folder: user presets are simply unavailable
  }
}

std::string UserPresetStore::sanitize(const std::string& name)
{
  std::string out;
  for (char c : name)
  {
    if (std::string("/\\:*?\"<>|").find(c) != std::string::npos || static_cast<unsigned char>(c) < 32)
      continue;
    out += c;
  }
  const auto first = out.find_first_not_of(" .");
  const auto last = out.find_last_not_of(" .");
  out = first == std::string::npos ? std::string() : out.substr(first, last - first + 1);
  if (out.size() > kMaxNameBytes)
  {
    // Cut on a UTF-8 character boundary (never inside a multi-byte letter, e.g. Cyrillic).
    size_t n = kMaxNameBytes;
    while (n > 0 && (static_cast<unsigned char>(out[n]) & 0xC0) == 0x80)
      --n;
    out.resize(n);
    const auto end = out.find_last_not_of(" .");
    out.resize(end == std::string::npos ? 0 : end + 1);
  }
  return out;
}

int UserPresetStore::indexOf(const std::string& name) const
{
  // Case-insensitive, like the macOS and Windows file systems.
  const std::string key = lower(name);
  for (size_t i = 0; i < mPresets.size(); ++i)
    if (lower(mPresets[i].name) == key)
      return int(i);
  return -1;
}

void UserPresetStore::refresh()
{
  mPresets.clear();
  if (mDir.empty())
    return;
  try
  {
    std::error_code ec;
    const fs::path dir = toPath(mDir);
    if (!fs::is_directory(dir, ec))
      return;

    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
    {
      const fs::directory_entry& entry = *it;
      if (!entry.is_regular_file(ec) || entry.path().extension() != kExtension)
        continue;
      std::ifstream in(entry.path());
      std::string line;
      if (!std::getline(in, line) || line.rfind(kHeader, 0) != 0)
        continue;

      Preset p;
      p.name = fromPath(entry.path().stem());
      while (std::getline(in, line))
      {
        const auto eq = line.find('=');
        if (eq == std::string::npos)
          continue;
        // Parse with the classic locale: std::stod would read "0,5" in some locales.
        std::istringstream num(line.substr(eq + 1));
        num.imbue(std::locale::classic());
        double v = 0.0;
        if (num >> v)
          p.values[line.substr(0, eq)] = v;
      }
      mPresets.push_back(std::move(p));
    }
  }
  catch (...)
  {
    // A broken file name or a file system error must never take the host down; keep what we read.
  }
  std::sort(mPresets.begin(), mPresets.end(),
            [](const Preset& a, const Preset& b) { return lower(a.name) < lower(b.name); });
}

int UserPresetStore::save(const std::string& rawName, const Values& values)
{
  std::string name = sanitize(rawName);
  if (name.empty() || mDir.empty())
    return -1;
  // Saving "lead" over an existing "Lead" overwrites that file (same file on macOS/Windows),
  // so keep its spelling.
  if (const int existing = indexOf(name); existing >= 0)
    name = mPresets[size_t(existing)].name;

  try
  {
    std::error_code ec;
    const fs::path dir = toPath(mDir);
    fs::create_directories(dir, ec);
    std::ofstream out(dir / toPath(name + kExtension), std::ios::trunc);
    if (!out)
      return -1;
    out << kHeader << "\n";
    std::ostringstream num;
    num.imbue(std::locale::classic());
    for (const auto& [param, value] : values)
    {
      num.str("");
      num << value;
      out << param << "=" << num.str() << "\n";
    }
    out.close();
    if (!out)
      return -1;
  }
  catch (...)
  {
    return -1;
  }

  refresh();
  return indexOf(name);
}
