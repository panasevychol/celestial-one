// DSP unit tests. No framework: each check prints a failure and the process exits non-zero.

#include "celestial/AmpProcessor.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace celestial;

namespace {

int gFailures = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);         \
      ++gFailures;                                                        \
    }                                                                     \
  } while (0)

constexpr double kPi = 3.14159265358979323846;

std::vector<float> sine(double sampleRate, double freq, double seconds, float amp)
{
  std::vector<float> v(static_cast<size_t>(sampleRate * seconds));
  for (size_t i = 0; i < v.size(); ++i)
    v[i] = amp * static_cast<float>(std::sin(2.0 * kPi * freq * i / sampleRate));
  return v;
}

std::vector<float> render(const std::vector<float>& in, double sampleRate, AmpParams params, int blockSize)
{
  AmpProcessor amp;
  amp.setParams(params);
  amp.prepare(sampleRate);
  std::vector<float> out(in.size());
  for (size_t pos = 0; pos < in.size(); pos += blockSize)
  {
    const int n = static_cast<int>(std::min<size_t>(blockSize, in.size() - pos));
    amp.process(in.data() + pos, out.data() + pos, n);
  }
  return out;
}

bool allFinite(const std::vector<float>& v)
{
  return std::all_of(v.begin(), v.end(), [](float x) { return std::isfinite(x); });
}

float peak(const std::vector<float>& v)
{
  float p = 0.f;
  for (float x : v)
    p = std::max(p, std::fabs(x));
  return p;
}

void testFiniteAndBounded()
{
  for (double sr : {44100.0, 48000.0, 96000.0, 192000.0})
  {
    for (float outDb : {AmpProcessor::kMinOutputDb, 0.f, AmpProcessor::kMaxOutputDb})
    {
      AmpParams p;
      p.outputDb = outDb;
      const auto out = render(sine(sr, 440.0, 0.5, 1.0f), sr, p, 128);
      CHECK(allFinite(out));
      CHECK(peak(out) <= 10.f); // generous bound: +12 dB on a full-scale input is ~4x
    }
  }
}

void testSilenceInSilenceOut()
{
  const std::vector<float> silence(48000, 0.f);
  const auto out = render(silence, 48000.0, AmpParams{}, 64);
  CHECK(peak(out) == 0.f);
}

void testUnityAtZeroDb()
{
  const auto in = sine(48000.0, 440.0, 0.2, 0.5f);
  const auto out = render(in, 48000.0, AmpParams{}, 64);
  float maxDiff = 0.f;
  for (size_t i = 0; i < in.size(); ++i)
    maxDiff = std::max(maxDiff, std::fabs(in[i] - out[i]));
  CHECK(maxDiff < 1e-6f);
}

void testBlockSizeIndependence()
{
  const auto in = sine(48000.0, 110.0, 0.5, 0.8f);
  AmpParams p;
  p.outputDb = -6.f;
  const auto ref = render(in, 48000.0, p, 1);
  for (int bs : {16, 64, 333, 1024, 4096})
  {
    const auto out = render(in, 48000.0, p, bs);
    CHECK(out == ref);
  }
}

void testParameterJumpIsSmooth()
{
  // A constant input with an abrupt Output change must not step by more than a small amount per sample.
  AmpProcessor amp;
  amp.prepare(48000.0);
  std::vector<float> in(4800, 0.5f), out(4800);
  amp.process(in.data(), out.data(), 2400);
  AmpParams p;
  p.outputDb = AmpProcessor::kMaxOutputDb;
  amp.setParams(p);
  amp.process(in.data() + 2400, out.data() + 2400, 2400);

  float maxStep = 0.f;
  for (size_t i = 1; i < out.size(); ++i)
    maxStep = std::max(maxStep, std::fabs(out[i] - out[i - 1]));
  CHECK(maxStep < 0.01f);
}

} // namespace

int main()
{
  testFiniteAndBounded();
  testSilenceInSilenceOut();
  testUnityAtZeroDb();
  testBlockSizeIndependence();
  testParameterJumpIsSmooth();

  if (gFailures == 0)
    std::printf("all DSP tests passed\n");
  return gFailures == 0 ? 0 : 1;
}
