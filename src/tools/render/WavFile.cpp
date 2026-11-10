#include "WavFile.h"

#include <cstring>
#include <fstream>

namespace celestial::tools {

namespace {

uint32_t readU32(const unsigned char* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24); }
uint16_t readU16(const unsigned char* p) { return uint16_t(p[0] | (p[1] << 8)); }

void writeU32(std::ofstream& f, uint32_t v)
{
  const unsigned char b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)};
  f.write(reinterpret_cast<const char*>(b), 4);
}

void writeU16(std::ofstream& f, uint16_t v)
{
  const unsigned char b[2] = {uint8_t(v), uint8_t(v >> 8)};
  f.write(reinterpret_cast<const char*>(b), 2);
}

} // namespace

std::string readWav(const std::string& path, WavData& out)
{
  std::ifstream f(path, std::ios::binary);
  if (!f)
    return "cannot open " + path;

  std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  if (bytes.size() < 12 || std::memcmp(bytes.data(), "RIFF", 4) != 0 || std::memcmp(bytes.data() + 8, "WAVE", 4) != 0)
    return "not a RIFF/WAVE file";

  uint16_t format = 0, channels = 0, bits = 0;
  uint32_t rate = 0;
  const unsigned char* data = nullptr;
  uint32_t dataSize = 0;

  size_t pos = 12;
  while (pos + 8 <= bytes.size())
  {
    const unsigned char* chunk = bytes.data() + pos;
    const uint32_t size = readU32(chunk + 4);
    const size_t body = pos + 8;
    if (body + size > bytes.size())
      return "truncated chunk";

    if (std::memcmp(chunk, "fmt ", 4) == 0 && size >= 16)
    {
      format = readU16(chunk + 8);
      channels = readU16(chunk + 10);
      rate = readU32(chunk + 12);
      bits = readU16(chunk + 22);
      if (format == 0xFFFE && size >= 40) // WAVE_FORMAT_EXTENSIBLE: real format is in the sub-format GUID
        format = readU16(chunk + 32);
    }
    else if (std::memcmp(chunk, "data", 4) == 0)
    {
      data = bytes.data() + body;
      dataSize = size;
    }
    pos = body + size + (size & 1);
  }

  if (!data || channels == 0)
    return "missing fmt or data chunk";

  const bool isFloat = format == 3 && bits == 32;
  const bool isPcm = format == 1 && (bits == 16 || bits == 24 || bits == 32);
  if (!isFloat && !isPcm)
    return "unsupported WAV format (need PCM 16/24/32 or float 32)";

  const int bytesPerSample = bits / 8;
  const size_t count = dataSize / bytesPerSample;
  out.sampleRate = static_cast<int>(rate);
  out.numChannels = channels;
  out.samples.resize(count);

  for (size_t i = 0; i < count; ++i)
  {
    const unsigned char* p = data + i * bytesPerSample;
    float v = 0.f;
    if (isFloat)
      std::memcpy(&v, p, 4);
    else if (bits == 16)
      v = int16_t(readU16(p)) / 32768.f;
    else if (bits == 24)
      v = (int32_t(uint32_t(p[0] << 8) | uint32_t(p[1] << 16) | (uint32_t(p[2]) << 24)) >> 8) / 8388608.f;
    else
      v = float(int32_t(readU32(p)) / 2147483648.0);
    out.samples[i] = v;
  }
  return {};
}

std::string writeWav(const std::string& path, const WavData& data)
{
  std::ofstream f(path, std::ios::binary);
  if (!f)
    return "cannot write " + path;

  const uint32_t dataSize = static_cast<uint32_t>(data.samples.size() * sizeof(float));
  const uint16_t channels = static_cast<uint16_t>(data.numChannels);

  f.write("RIFF", 4);
  writeU32(f, 36 + dataSize);
  f.write("WAVE", 4);
  f.write("fmt ", 4);
  writeU32(f, 16);
  writeU16(f, 3); // IEEE float
  writeU16(f, channels);
  writeU32(f, static_cast<uint32_t>(data.sampleRate));
  writeU32(f, static_cast<uint32_t>(data.sampleRate) * channels * 4);
  writeU16(f, uint16_t(channels * 4));
  writeU16(f, 32);
  f.write("data", 4);
  writeU32(f, dataSize);
  f.write(reinterpret_cast<const char*>(data.samples.data()), dataSize); // little-endian hosts only

  return f ? std::string{} : "write failed";
}

} // namespace celestial::tools
