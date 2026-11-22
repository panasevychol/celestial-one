// celestial-render: run a WAV file through the amp, offline.
//
//   celestial-render in.wav out.wav [options]
//   celestial-render --make-di out.wav          writes a synthetic guitar DI riff for quick tests
//   celestial-render --make-bass-di out.wav     same for bass
//
// Options (knobs use the UI scale 0..10):
//   --amp guitar|bass   (default guitar: Celestial One; bass: Celestial Bass)
//   --gain N  --bass N  --mid N  --treble N  --presence N (bass: --blend N)  --master N
//   --input <dB>   --output <dB>   --cab on|off   --boost on|off (default: guitar off, bass on)
//
// Uses the first channel of the input (a DI) and writes a mono float WAV.

#include "WavFile.h"

#include "celestial/AmpProcessor.h"
#include "celestial/BassProcessor.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using namespace celestial;

namespace {

// Karplus-Strong plucked strings: a short palm-muted riff and a chord. Only for testing.
tools::WavData makeDi(int sampleRate)
{
  struct Note { double start, dur, freq; };
  const Note notes[] = {
    {0.00, 0.20, 82.41}, {0.25, 0.20, 82.41}, {0.50, 0.20, 82.41}, {0.75, 0.20, 98.00},
    {1.00, 0.20, 82.41}, {1.25, 0.20, 82.41}, {1.50, 0.20, 110.0}, {1.75, 0.20, 98.00},
    // E5 power chord, let ring
    {2.00, 2.0, 82.41}, {2.00, 2.0, 123.47}, {2.00, 2.0, 164.81},
    // single-note line
    {4.20, 0.30, 329.63}, {4.50, 0.30, 392.00}, {4.80, 0.30, 440.00}, {5.10, 0.90, 493.88},
  };
  tools::WavData d;
  d.sampleRate = sampleRate;
  d.numChannels = 1;
  d.samples.assign(size_t(6.5 * sampleRate), 0.f);
  std::mt19937 rng(7);
  std::uniform_real_distribution<float> uni(-1.f, 1.f);

  for (const Note& n : notes)
  {
    const int period = std::max(2, int(sampleRate / n.freq));
    std::vector<float> line(period);
    for (float& x : line) x = uni(rng);
    const size_t start = size_t(n.start * sampleRate);
    const size_t len = size_t((n.dur + 0.15) * sampleRate);
    const size_t muteAt = size_t(n.dur * sampleRate);
    float prev = 0.f;
    for (size_t i = 0; i < len && start + i < d.samples.size(); ++i)
    {
      const int k = int(i % period);
      const float damp = i < muteAt ? 0.996f : 0.90f; // muted after the note length
      const float y = damp * 0.5f * (line[k] + prev);
      prev = line[k];
      line[k] = y;
      d.samples[start + i] += 0.25f * y;
    }
  }
  return d;
}

// Karplus-Strong bass: a picked eighth-note line on E1/A1/D2 and a sustained low note.
tools::WavData makeBassDi(int sampleRate)
{
  struct Note { double start, dur, freq; };
  const Note notes[] = {
    {0.00, 0.22, 41.20}, {0.25, 0.22, 41.20}, {0.50, 0.22, 82.41}, {0.75, 0.22, 41.20},
    {1.00, 0.22, 55.00}, {1.25, 0.22, 55.00}, {1.50, 0.22, 110.0}, {1.75, 0.22, 49.00},
    {2.00, 0.22, 73.42}, {2.25, 0.22, 73.42}, {2.50, 0.22, 65.41}, {2.75, 0.22, 61.74},
    {3.00, 2.20, 41.20}, // let ring
    {5.40, 0.40, 98.00}, {5.80, 0.40, 110.0}, {6.20, 0.90, 146.83},
  };
  tools::WavData d;
  d.sampleRate = sampleRate;
  d.numChannels = 1;
  d.samples.assign(size_t(7.4 * sampleRate), 0.f);
  std::mt19937 rng(11);
  std::uniform_real_distribution<float> uni(-1.f, 1.f);
  for (const Note& n : notes)
  {
    const int period = std::max(2, int(sampleRate / n.freq));
    std::vector<float> line(period);
    // Pick attack: noise, slightly smoothed (a pick on a round-wound string, not a click).
    float s = 0.f;
    for (float& x : line) x = s = 0.8f * s + 0.2f * uni(rng);
    const size_t start = size_t(n.start * sampleRate);
    const size_t len = size_t((n.dur + 0.12) * sampleRate);
    const size_t muteAt = size_t(n.dur * sampleRate);
    float prev = 0.f;
    for (size_t i = 0; i < len && start + i < d.samples.size(); ++i)
    {
      const int k = int(i % period);
      const float damp = i < muteAt ? 0.9985f : 0.95f;
      const float y = damp * 0.5f * (line[k] + prev);
      prev = line[k];
      line[k] = y;
      d.samples[start + i] += 0.6f * y;
    }
  }
  return d;
}

template <class Amp>
void runAmp(const AmpParams& params, int sampleRate, std::vector<float>& samples)
{
  Amp amp;
  amp.setParams(params);
  amp.prepare(sampleRate);
  constexpr int kBlock = 256; // render in blocks, like a host would
  for (size_t pos = 0; pos < samples.size(); pos += kBlock)
  {
    const int n = static_cast<int>(std::min<size_t>(kBlock, samples.size() - pos));
    amp.process(samples.data() + pos, samples.data() + pos, n);
  }
}

bool parseKnob(const char* v, float& out)
{
  char* end = nullptr;
  const float x = std::strtof(v, &end);
  if (end == v || x < 0.f || x > 10.f)
    return false;
  out = x / 10.f;
  return true;
}

} // namespace

int main(int argc, char** argv)
{
  if (argc == 3 && (std::strcmp(argv[1], "--make-di") == 0 || std::strcmp(argv[1], "--make-bass-di") == 0))
  {
    const bool bass = std::strcmp(argv[1], "--make-bass-di") == 0;
    if (auto err = tools::writeWav(argv[2], bass ? makeBassDi(48000) : makeDi(48000)); !err.empty())
    {
      std::fprintf(stderr, "error: %s\n", err.c_str());
      return 1;
    }
    std::printf("wrote synthetic DI -> %s\n", argv[2]);
    return 0;
  }

  if (argc < 3)
  {
    std::fprintf(stderr,
                 "usage: %s in.wav out.wav [--amp guitar|bass] [--gain N --bass N --mid N --treble N --presence N"
                 " --master N (0..10)] [--input dB] [--output dB] [--cab on|off] [--boost on|off]\n"
                 "       %s --make-di out.wav | --make-bass-di out.wav\n",
                 argv[0], argv[0]);
    return 2;
  }

  AmpParams params;
  bool bassAmp = false;
  for (int i = 3; i < argc; i += 2)
  {
    if (i + 1 >= argc)
    {
      std::fprintf(stderr, "missing value for %s\n", argv[i]);
      return 2;
    }
    const std::string opt = argv[i];
    const char* v = argv[i + 1];
    bool ok = true;
    if (opt == "--amp")
    {
      ok = std::strcmp(v, "bass") == 0 || std::strcmp(v, "guitar") == 0;
      bassAmp = std::strcmp(v, "bass") == 0;
    }
    else if (opt == "--gain") ok = parseKnob(v, params.gain);
    else if (opt == "--bass") ok = parseKnob(v, params.bass);
    else if (opt == "--mid") ok = parseKnob(v, params.mid);
    else if (opt == "--treble") ok = parseKnob(v, params.treble);
    else if (opt == "--presence" || opt == "--blend") ok = parseKnob(v, params.presence); // blend: bass
    else if (opt == "--master") ok = parseKnob(v, params.master);
    else if (opt == "--input") params.inputDb = std::strtof(v, nullptr);
    else if (opt == "--output") params.outputDb = std::strtof(v, nullptr);
    else if (opt == "--cab") params.cabEnabled = std::strcmp(v, "off") != 0;
    else if (opt == "--boost") params.boost = std::strcmp(v, "off") != 0 ? 1 : 0;
    else
    {
      std::fprintf(stderr, "unknown option %s\n", opt.c_str());
      return 2;
    }
    if (!ok)
    {
      std::fprintf(stderr, "bad value for %s: %s\n", opt.c_str(), v);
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

  const auto t0 = std::chrono::steady_clock::now();
  if (bassAmp)
    runAmp<BassProcessor>(params, in.sampleRate, out.samples);
  else
    runAmp<AmpProcessor>(params, in.sampleRate, out.samples);
  const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

  static_assert(AmpProcessor::kLatencySamples == 0 && BassProcessor::kLatencySamples == 0,
                "compensate the latency here if it is ever non-zero");

  float pk = 0.f;
  for (float x : out.samples)
    pk = std::max(pk, std::fabs(x));

  if (auto err = tools::writeWav(argv[2], out); !err.empty())
  {
    std::fprintf(stderr, "error: %s\n", err.c_str());
    return 1;
  }
  const double audioSecs = double(frames) / in.sampleRate;
  std::printf("rendered %.2f s at %d Hz -> %s | peak %.1f dBFS | %.1fx real-time (%.1f%% of one core)\n", audioSecs,
              in.sampleRate, argv[2], 20.0 * std::log10(std::max(pk, 1e-9f)), audioSecs / secs,
              100.0 * secs / audioSecs);
  return 0;
}
