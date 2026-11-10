// celestial-render: run a WAV file through the amp, offline.
//
//   celestial-render in.wav out.wav [--output <dB>]
//
// Uses the first channel of the input (a guitar DI) and writes a mono float WAV.

#include "WavFile.h"

#include "celestial/AmpProcessor.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace celestial;

int main(int argc, char** argv)
{
  if (argc < 3)
  {
    std::fprintf(stderr, "usage: %s in.wav out.wav [--output <dB>]\n", argv[0]);
    return 2;
  }

  AmpParams params;
  for (int i = 3; i + 1 < argc; i += 2)
  {
    if (std::strcmp(argv[i], "--output") == 0)
      params.outputDb = std::strtof(argv[i + 1], nullptr);
    else
    {
      std::fprintf(stderr, "unknown option %s\n", argv[i]);
      return 2;
    }
  }

  tools::WavData in;
  if (auto err = tools::readWav(argv[1], in); !err.empty())
  {
    std::fprintf(stderr, "error: %s\n", err.c_str());
    return 1;
  }

  const size_t frames = in.samples.size() / in.numChannels;
  tools::WavData out;
  out.sampleRate = in.sampleRate;
  out.numChannels = 1;
  out.samples.resize(frames);
  for (size_t i = 0; i < frames; ++i)
    out.samples[i] = in.samples[i * in.numChannels];

  AmpProcessor amp;
  amp.setParams(params);
  amp.prepare(in.sampleRate);

  constexpr int kBlock = 256; // render in blocks, like a host would
  for (size_t pos = 0; pos < frames; pos += kBlock)
  {
    const int n = static_cast<int>(std::min<size_t>(kBlock, frames - pos));
    amp.process(out.samples.data() + pos, out.samples.data() + pos, n);
  }

  if (auto err = tools::writeWav(argv[2], out); !err.empty())
  {
    std::fprintf(stderr, "error: %s\n", err.c_str());
    return 1;
  }
  std::printf("rendered %zu frames at %d Hz -> %s\n", frames, in.sampleRate, argv[2]);
  return 0;
}
