#pragma once

// Minimal WAV reader/writer for offline tools. Not used on the audio thread.
// Reads PCM 16/24/32-bit and float 32-bit; writes float 32-bit.

#include <cstdint>
#include <string>
#include <vector>

namespace celestial::tools {

struct WavData
{
  int sampleRate = 48000;
  int numChannels = 1;
  std::vector<float> samples; // interleaved
};

// Returns an empty string on success, otherwise an error message.
std::string readWav(const std::string& path, WavData& out);
std::string writeWav(const std::string& path, const WavData& data);

} // namespace celestial::tools
