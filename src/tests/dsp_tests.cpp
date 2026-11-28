// DSP unit tests. No framework: each check prints a failure and the process exits non-zero.

#include "celestial/AmpProcessor.h"
#include "celestial/BassProcessor.h"
#include "celestial/Cabinet.h"
#include "celestial/Oversampler.h"
#include "celestial/PitchDetector.h"
#include "celestial/ToneStack.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <random>
#include <string>
#include <utility>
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

#define CHECK_MSG(cond, ...)                                              \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::printf("FAIL %s:%d: %s | ", __FILE__, __LINE__, #cond);        \
      std::printf(__VA_ARGS__);                                           \
      std::printf("\n");                                                  \
      ++gFailures;                                                        \
    }                                                                     \
  } while (0)

using cd = std::complex<double>;

// ---- helpers -------------------------------------------------------------------------------

std::vector<float> sine(double sampleRate, double freq, double seconds, float amp)
{
  std::vector<float> v(static_cast<size_t>(sampleRate * seconds));
  for (size_t i = 0; i < v.size(); ++i)
    v[i] = amp * static_cast<float>(std::sin(2.0 * kPi * freq * i / sampleRate));
  return v;
}

// A few decaying "plucked" partials: closer to a guitar DI than a pure sine.
std::vector<float> pluck(double sampleRate, double seconds)
{
  std::vector<float> v(static_cast<size_t>(sampleRate * seconds));
  const double f0 = 82.4;
  for (size_t i = 0; i < v.size(); ++i)
  {
    const double t = i / sampleRate;
    double x = 0;
    for (int h = 1; h <= 8; ++h)
      x += std::sin(2 * kPi * f0 * h * t) * std::exp(-t * (1.5 + h)) / h;
    v[i] = static_cast<float>(0.4 * x);
  }
  return v;
}

// The amp tests run on both processors (same interface): Celestial One and Celestial Bass.
template <class Amp = AmpProcessor>
std::vector<float> render(const std::vector<float>& in, double sampleRate, AmpParams params, int blockSize = 256)
{
  Amp amp;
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

// Amplitude of one frequency over [start, end), Goertzel.
double toneAmplitude(const std::vector<float>& v, double sampleRate, double freq, size_t start, size_t end)
{
  const double w = 2 * kPi * freq / sampleRate;
  const double c = 2 * std::cos(w);
  double s1 = 0, s2 = 0;
  for (size_t i = start; i < end; ++i)
  {
    const double s0 = v[i] + c * s1 - s2;
    s2 = s1;
    s1 = s0;
  }
  const double re = s1 - s2 * std::cos(w), im = s2 * std::sin(w);
  return 2.0 * std::sqrt(re * re + im * im) / double(end - start);
}

double thd(const std::vector<float>& v, double sampleRate, double f0, size_t start, size_t end)
{
  const double fund = toneAmplitude(v, sampleRate, f0, start, end);
  double harm = 0;
  for (int h = 2; h <= 10; ++h)
  {
    const double a = toneAmplitude(v, sampleRate, f0 * h, start, end);
    harm += a * a;
  }
  return std::sqrt(harm) / std::max(fund, 1e-12);
}

double db(double x) { return 20.0 * std::log10(std::max(x, 1e-12)); }

double maxStep(const std::vector<float>& v, size_t start, size_t end)
{
  double m = 0;
  for (size_t i = std::max<size_t>(start, 1); i < end; ++i)
    m = std::max(m, double(std::fabs(v[i] - v[i - 1])));
  return m;
}

// Complex Gaussian elimination with partial pivoting.
std::vector<cd> solve(std::vector<std::vector<cd>> A, std::vector<cd> b)
{
  const size_t n = b.size();
  for (size_t c = 0; c < n; ++c)
  {
    size_t p = c;
    for (size_t r = c + 1; r < n; ++r)
      if (std::abs(A[r][c]) > std::abs(A[p][c])) p = r;
    std::swap(A[c], A[p]);
    std::swap(b[c], b[p]);
    for (size_t r = 0; r < n; ++r)
    {
      if (r == c) continue;
      const cd f = A[r][c] / A[c][c];
      for (size_t k = c; k < n; ++k) A[r][k] -= f * A[c][k];
      b[r] -= f * b[c];
    }
  }
  for (size_t i = 0; i < n; ++i) b[i] /= A[i][i];
  return b;
}

// Tone stack output voltage for 1 V input, by nodal analysis of the circuit drawn in ToneStack.h.
cd toneStackByNodalAnalysis(double t, double l, double m, double freq)
{
  const ToneStack::Components c;
  const cd s(0.0, 2 * kPi * freq);
  // Unknown nodes: 0=T (treble top), 1=O (out), 2=B, 3=M, 4=A. Input node is driven at 1 V.
  std::vector<std::vector<cd>> G(5, std::vector<cd>(5, 0.0));
  std::vector<cd> rhs(5, 0.0);
  const int IN = -1, GND = -2;
  auto add = [&](int a, int b, cd y) {
    auto stamp = [&](int i, int j, cd v) {
      if (i >= 0 && j >= 0) G[i][j] += v;
    };
    stamp(a, a, y); stamp(b, b, y); stamp(a, b, -y); stamp(b, a, -y);
    if (a == IN && b >= 0) rhs[b] += y; // known 1 V source on node a
    if (b == IN && a >= 0) rhs[a] += y;
    (void)GND;
  };
  auto R = [](double r) { return cd(1.0 / std::max(r, 1e-3), 0.0); };
  add(IN, 0, s * c.C1);
  add(0, 1, R((1 - t) * c.R1));
  add(1, 2, R(t * c.R1));
  add(IN, 4, R(c.R4));
  add(4, 2, s * c.C2);
  add(4, 3, s * c.C3);
  add(2, 3, R(l * c.R2));
  add(3, GND, R(m * c.R3));
  return solve(G, rhs)[1];
}

cd evalAnalog(const ToneStack::Analog& h, double freq)
{
  const cd s(0.0, 2 * kPi * freq);
  const cd num = h.b[0] + s * (h.b[1] + s * (h.b[2] + s * h.b[3]));
  const cd den = h.a[0] + s * (h.a[1] + s * (h.a[2] + s * h.a[3]));
  return num / den;
}

// ---- tests ---------------------------------------------------------------------------------

void testToneStackMatchesCircuit()
{
  double worst = 0;
  for (double t : {0.05, 0.5, 0.95})
    for (double l : {0.05, 0.5, 0.95})
      for (double m : {0.05, 0.5, 0.95})
        for (double f : {40.0, 200.0, 1000.0, 5000.0, 15000.0})
        {
          const cd a = evalAnalog(ToneStack::analogCoefficients(t, l, m), f);
          const cd b = toneStackByNodalAnalysis(t, l, m, f);
          worst = std::max(worst, std::abs(a - b) / std::abs(b));
        }
  CHECK_MSG(worst < 1e-9, "max relative error %g", worst);
}

void testToneStackDigitalMatchesAnalog()
{
  const double fs = 192000.0;
  for (double f : {100.0, 1000.0, 5000.0})
  {
    ToneStack ts;
    ts.prepare(fs);
    ts.setPositions(0.6, 0.3, 0.6);
    const auto in = sine(fs, f, 0.5, 0.5f);
    std::vector<float> out(in.size());
    for (size_t i = 0; i < in.size(); ++i)
      out[i] = static_cast<float>(ts.process(in[i]));
    const double measured = toneAmplitude(out, fs, f, in.size() / 2, in.size()) / 0.5;
    const double expected = std::abs(evalAnalog(ToneStack::analogCoefficients(0.6, 0.3, 0.6), f));
    CHECK_MSG(std::fabs(db(measured) - db(expected)) < 0.1, "f=%g measured %.2f dB expected %.2f dB", f,
              db(measured), db(expected));
  }
}

void testOversamplerRoundTrip()
{
  // Flat pass band: up + down keeps the level (the phase may shift, it's an IIR).
  const double fs = 48000.0;
  for (double f : {100.0, 1000.0, 10000.0, 18000.0})
  {
    Oversampler os;
    const auto in = sine(fs, f, 0.2, 0.5f);
    std::vector<double> hi(in.size() * Oversampler::kFactor);
    std::vector<float> out(in.size());
    os.upsample(in.data(), hi.data(), int(in.size()));
    os.downsample(hi.data(), out.data(), int(in.size()));
    const double gain = toneAmplitude(out, fs, f, in.size() / 2, in.size()) / 0.5;
    CHECK_MSG(std::fabs(db(gain)) < 0.05, "f=%g gain %.3f dB", f, db(gain));
  }
  CHECK(AmpProcessor::kLatencySamples == 0);
}

void testOversamplerRejectsImagesAndAliases()
{
  const double fs = 48000.0, fsHi = Oversampler::kFactor * fs;
  // Upsampling a 15 kHz tone must not leave its image at 33 kHz in the oversampled signal.
  {
    Oversampler os;
    const auto in = sine(fs, 15000.0, 0.2, 0.5f);
    std::vector<double> hi(in.size() * Oversampler::kFactor);
    os.upsample(in.data(), hi.data(), int(in.size()));
    const std::vector<float> hf(hi.begin(), hi.end());
    const double tone = toneAmplitude(hf, fsHi, 15000.0, hf.size() / 2, hf.size());
    const double image = toneAmplitude(hf, fsHi, 33000.0, hf.size() / 2, hf.size());
    CHECK_MSG(db(image / tone) < -60.0, "image %.1f dB", db(image / tone));
  }
  // Downsampling: a 30 kHz tone in the oversampled signal (above the base Nyquist) must not fold to 18 kHz.
  {
    Oversampler os;
    std::vector<double> hi(size_t(fsHi * 0.2));
    for (size_t i = 0; i < hi.size(); ++i)
      hi[i] = 0.5 * std::sin(2 * kPi * 30000.0 * i / fsHi);
    std::vector<float> out(hi.size() / Oversampler::kFactor);
    os.downsample(hi.data(), out.data(), int(out.size()));
    const double alias = toneAmplitude(out, fs, 18000.0, out.size() / 2, out.size()) / 0.5;
    CHECK_MSG(db(alias) < -60.0, "alias %.1f dB", db(alias));
  }
}

template <class Amp>
void testFiniteAndBounded()
{
  AmpParams lo, hi, def;
  lo.gain = lo.bass = lo.mid = lo.treble = lo.presence = lo.master = 0.f;
  hi.gain = hi.bass = hi.mid = hi.treble = hi.presence = hi.master = 1.f;
  hi.outputDb = Amp::kMaxOutputDb;
  hi.inputDb = Amp::kMaxInputDb;

  std::mt19937 rng(1);
  std::uniform_real_distribution<float> uni(-1.f, 1.f);

  for (double sr : {44100.0, 48000.0, 96000.0, 192000.0})
  {
    std::vector<float> noise(static_cast<size_t>(sr * 0.3));
    for (float& x : noise) x = uni(rng);
    const auto hot = sine(sr, 110.0, 0.3, 2.0f); // +6 dBFS

    for (const AmpParams& p : {lo, hi, def})
      for (const std::vector<float>* in : {static_cast<const std::vector<float>*>(&noise), &hot})
      {
        const auto out = render<Amp>(*in, sr, p, 128);
        CHECK_MSG(allFinite(out), "sr=%g", sr);
        // Extreme settings (all knobs max, Input and Output +12 dB) legitimately reach ~+18 dBFS;
        // this bound only has to catch instability, which shows up as NaN or far larger values.
        CHECK_MSG(peak(out) < 16.f, "sr=%g peak=%g", sr, peak(out));
      }
  }
}

template <class Amp>
void testSilenceInSilenceOut()
{
  const std::vector<float> silence(48000, 0.f);
  AmpParams p;
  p.gain = 1.f;
  CHECK(peak(render<Amp>(silence, 48000.0, p, 64)) == 0.f);
}

template <class Amp>
void testBlockSizeIndependence()
{
  const auto in = pluck(48000.0, 0.5);
  const auto ref = render<Amp>(in, 48000.0, AmpParams{}, 1);
  for (int bs : {16, 64, 333, 1024, 4096})
    CHECK_MSG(render<Amp>(in, 48000.0, AmpParams{}, bs) == ref, "block size %d", bs);
}

void testGainAddsDistortionGradually()
{
  const double fs = 48000.0;
  // Quiet input (-46 dBFS): loud enough to distort, not so loud that every setting saturates
  // (the built-in boost adds 9 dB before the preamp).
  const auto in = sine(fs, 220.0, 0.5, 0.005f);
  double prev = -1;
  for (float g : {0.f, 0.5f, 1.f})
  {
    AmpParams p;
    p.gain = g;
    p.cabEnabled = false;
    const double d = thd(render(in, fs, p), fs, 220.0, in.size() / 2, in.size());
    CHECK_MSG(d > prev, "gain=%g thd=%g prev=%g", g, d, prev);
    prev = d;
  }
}

void testToneControls()
{
  const double fs = 48000.0;
  auto level = [&](double freq, auto setKnob, float value) {
    AmpParams p;
    p.gain = 0.f; // keep it nearly linear
    p.cabEnabled = false;
    setKnob(p, value);
    const auto in = sine(fs, freq, 0.5, 0.05f);
    return db(toneAmplitude(render(in, fs, p), fs, freq, in.size() / 2, in.size()));
  };
  struct Case { const char* name; double freq; void (*set)(AmpParams&, float); };
  const Case cases[] = {
    {"bass", 100.0, [](AmpParams& p, float v) { p.bass = v; }},
    {"mid", 700.0, [](AmpParams& p, float v) { p.mid = v; }},
    {"treble", 3000.0, [](AmpParams& p, float v) { p.treble = v; }},
    {"presence", 6000.0, [](AmpParams& p, float v) { p.presence = v; }},
  };
  for (const Case& c : cases)
  {
    const double low = level(c.freq, c.set, 0.f), high = level(c.freq, c.set, 1.f);
    CHECK_MSG(high - low > 3.0, "%s: %.1f dB -> %.1f dB at %g Hz", c.name, low, high, c.freq);
  }
}

template <class Amp>
void testInputTrimDrivesHarder()
{
  // +12 dB input must distort more than -12 dB at the same Gain (it drives the first stages).
  const double fs = 48000.0;
  const auto in = sine(fs, 220.0, 0.5, 0.1f);
  AmpParams lo, hi;
  lo.gain = hi.gain = 0.05f; // low gain: at higher settings both ends are already saturated
  lo.cabEnabled = hi.cabEnabled = false;
  lo.inputDb = Amp::kMinInputDb;
  hi.inputDb = Amp::kMaxInputDb;
  const size_t a = in.size() / 2, b = in.size();
  const double dLo = thd(render<Amp>(in, fs, lo), fs, 220.0, a, b), dHi = thd(render<Amp>(in, fs, hi), fs, 220.0, a, b);
  CHECK_MSG(dHi > 2 * dLo, "thd at -12 dB %g, at +12 dB %g", dLo, dHi);
}

void testCabinetRollsOffHighs()
{
  const double fs = 48000.0;
  const auto in = sine(fs, 8000.0, 0.3, 0.05f);
  AmpParams on, off;
  on.gain = off.gain = 0.f;
  off.cabEnabled = false;
  const size_t a = in.size() / 2, b = in.size();
  const double dOn = db(toneAmplitude(render(in, fs, on), fs, 8000.0, a, b));
  const double dOff = db(toneAmplitude(render(in, fs, off), fs, 8000.0, a, b));
  CHECK_MSG(dOff - dOn > 8.0, "cab on %.1f dB, off %.1f dB", dOn, dOff);
}

template <class Amp>
void testParameterJumpsAreSmooth()
{
  // A steady tone; one control jumps mid-way. The sample-to-sample step right after the jump must
  // not be much larger than in the steady states around it (no clicks or zipper noise).
  const double fs = 48000.0;
  const size_t n = size_t(fs);
  const auto in = sine(fs, 220.0, 1.0, 0.3f);

  struct Jump { const char* name; void (*apply)(AmpParams&); };
  const Jump jumps[] = {
    {"gain", [](AmpParams& p) { p.gain = 1.f; }},
    {"master", [](AmpParams& p) { p.master = 1.f; }},
    {"bass", [](AmpParams& p) { p.bass = 1.f; }},
    {"treble", [](AmpParams& p) { p.treble = 1.f; }},
    {"presence", [](AmpParams& p) { p.presence = 1.f; }},
    {"input", [](AmpParams& p) { p.inputDb = Amp::kMaxInputDb; }},
    {"output", [](AmpParams& p) { p.outputDb = Amp::kMaxOutputDb; }},
    {"cab", [](AmpParams& p) { p.cabEnabled = false; }},
    {"boost", [](AmpParams& p) { p.boost = Amp::kBoostDefault ? 0 : 1; }},
  };
  for (const Jump& j : jumps)
  {
    AmpParams p;
    p.gain = 0.f;
    p.bass = p.treble = p.presence = 0.f;
    p.master = 0.3f;
    Amp amp;
    amp.setParams(p);
    amp.prepare(fs);
    std::vector<float> out(n);
    amp.process(in.data(), out.data(), int(n / 2));
    j.apply(p);
    amp.setParams(p);
    amp.process(in.data() + n / 2, out.data() + n / 2, int(n / 2));

    const double before = maxStep(out, n / 4, n / 2);
    const double during = maxStep(out, n / 2, n / 2 + size_t(fs * 0.2));
    const double after = maxStep(out, n - size_t(fs * 0.2), n);
    CHECK_MSG(during <= 1.5 * std::max(before, after) + 1e-4, "%s: before %g during %g after %g", j.name, before,
              during, after);
  }
}

// ---- bass amp ------------------------------------------------------------------------------

void testBassGainAddsDistortionGradually()
{
  // Gain drives the pedal, which works above ~250 Hz (the lows stay clean by design): a 330 Hz tone.
  const double fs = 48000.0;
  const auto in = sine(fs, 330.0, 0.6, 0.05f);
  double prev = -1;
  for (float g : {0.f, 0.5f, 1.f})
  {
    AmpParams p;
    p.boost = 1; // the pedal
    p.gain = g;
    p.cabEnabled = false;
    const double d = thd(render<BassProcessor>(in, fs, p), fs, 330.0, in.size() / 2, in.size());
    CHECK_MSG(d > prev, "gain=%g thd=%g prev=%g", g, d, prev);
    prev = d;
  }
  // Gain 0 (pedal bypassed) stays clean at a normal playing level, lows included.
  AmpParams clean;
  clean.boost = 1;
  clean.gain = 0.f;
  clean.cabEnabled = false;
  for (double f : {55.0, 330.0})
  {
    const auto played = sine(fs, f, 0.6, 0.2f);
    const double d0 = thd(render<BassProcessor>(played, fs, clean), fs, f, played.size() / 2, played.size());
    CHECK_MSG(d0 < 0.03, "gain 0, %g Hz: thd=%g", f, d0);
  }
}

void testBassAmpModeWhenBoostOff()
{
  // BOOST off: GAIN drives the amp itself. Distortion still rises with it, Gain 0 stays clean, and
  // extreme settings stay finite and bounded.
  const double fs = 48000.0;
  const auto in = sine(fs, 330.0, 0.6, 0.05f);
  double prev = -1;
  for (float g : {0.f, 0.5f, 1.f})
  {
    AmpParams p;
    p.boost = 0;
    p.gain = g;
    p.cabEnabled = false;
    const double d = thd(render<BassProcessor>(in, fs, p), fs, 330.0, in.size() / 2, in.size());
    CHECK_MSG(d > prev, "boost off, gain=%g thd=%g prev=%g", g, d, prev);
    prev = d;
  }
  AmpParams clean;
  clean.boost = 0;
  clean.gain = 0.f;
  clean.cabEnabled = false;
  const auto played = sine(fs, 110.0, 0.6, 0.2f);
  const double d0 = thd(render<BassProcessor>(played, fs, clean), fs, 110.0, played.size() / 2, played.size());
  CHECK_MSG(d0 < 0.03, "boost off, gain 0: thd=%g", d0);

  AmpParams hi;
  hi.boost = 0;
  hi.gain = hi.bass = hi.mid = hi.treble = hi.presence = hi.master = 1.f;
  hi.inputDb = BassProcessor::kMaxInputDb;
  hi.outputDb = BassProcessor::kMaxOutputDb;
  const auto out = render<BassProcessor>(sine(fs, 55.0, 0.3, 2.0f), fs, hi, 128);
  CHECK(allFinite(out));
  CHECK_MSG(peak(out) < 16.f, "peak=%g", peak(out));
}

void testGuitarGainZeroIsClean()
{
  // A hot humbucker peaks near 0 dBFS: Gain 0 must stay clean at -10 dBFS (it was a light
  // overdrive before 2026-11-24).
  const double fs = 48000.0;
  const auto in = sine(fs, 220.0, 0.5, 0.316f);
  AmpParams p;
  p.gain = 0.f;
  p.cabEnabled = false;
  const double d = thd(render<AmpProcessor>(in, fs, p), fs, 220.0, in.size() / 2, in.size());
  CHECK_MSG(d < 0.03, "gain 0 at -10 dBFS: thd=%g", d);
}

void testGuitarBoost()
{
  // BOOST on puts the tight pedal in front of the amp: the low end into the amp is cut (less at
  // 80 Hz relative to 1 kHz) and the level stays within a few dB of BOOST off.
  const double fs = 48000.0;
  auto levels = [&](int boost) {
    AmpParams p;
    p.boost = boost;
    p.gain = 0.f;
    p.cabEnabled = false;
    const auto lo = render<AmpProcessor>(sine(fs, 80.0, 0.5, 0.02f), fs, p);
    const auto hi = render<AmpProcessor>(sine(fs, 1000.0, 0.5, 0.02f), fs, p);
    return std::make_pair(db(toneAmplitude(lo, fs, 80.0, lo.size() / 2, lo.size())),
                          db(toneAmplitude(hi, fs, 1000.0, hi.size() / 2, hi.size())));
  };
  const auto off = levels(0), on = levels(1);
  CHECK_MSG(on.first - on.second < off.first - off.second - 10.0, "80 Hz rel. 1 kHz: off %.1f dB, on %.1f dB",
            off.first - off.second, on.first - on.second);
}

void testBassKeepsLowsWhenDriven()
{
  // At high gain the fundamental of a low E (41 Hz) must stay the strongest part of the output
  // (the clean low path keeps it; it once cancelled against the distorted path's copy).
  const double fs = 48000.0;
  const auto in = sine(fs, 41.2, 0.8, 0.3f);
  for (float g : {0.7f, 1.f})
  {
    AmpParams p;
    p.boost = 1; // the pedal
    p.gain = g;
    p.cabEnabled = false;
    const auto out = render<BassProcessor>(in, fs, p);
    const size_t a = out.size() / 2, b = out.size();
    const double fund = toneAmplitude(out, fs, 41.2, a, b);
    for (int h = 2; h <= 6; ++h)
    {
      const double harm = toneAmplitude(out, fs, 41.2 * h, a, b);
      CHECK_MSG(fund > harm, "gain %g: fundamental %.1f dB, H%d %.1f dB", g, db(fund), h, db(harm));
    }
  }
}

void testBassToneControls()
{
  const double fs = 48000.0;
  auto level = [&](double freq, auto setKnob, float value) {
    AmpParams p;
    p.gain = 0.f;
    p.cabEnabled = false;
    setKnob(p, value);
    const auto in = sine(fs, freq, 0.5, 0.02f);
    return db(toneAmplitude(render<BassProcessor>(in, fs, p), fs, freq, in.size() / 2, in.size()));
  };
  struct Case { const char* name; double freq; void (*set)(AmpParams&, float); };
  const Case cases[] = {
    {"bass", 50.0, [](AmpParams& p, float v) { p.bass = v; }},
    {"mid", 600.0, [](AmpParams& p, float v) { p.mid = v; }},
    {"treble", 4000.0, [](AmpParams& p, float v) { p.treble = v; }},
  };
  for (const Case& c : cases)
  {
    const double low = level(c.freq, c.set, 0.f), high = level(c.freq, c.set, 1.f);
    CHECK_MSG(high - low > 12.0, "%s: %.1f dB -> %.1f dB at %g Hz", c.name, low, high, c.freq);
  }
}

void testBassBlendKeepsTheFundamental()
{
  // Low E (41 Hz), driven, at every Blend position: the fundamental stays the strongest component
  // (a phase cancellation between the two low bands once made it 30 dB weaker in mid positions).
  const double fs = 48000.0;
  const auto in = sine(fs, 41.2, 0.8, 0.3f);
  for (float g : {0.5f, 0.9f})
    for (float b : {0.f, 0.25f, 0.5f, 0.75f, 1.f})
    {
      AmpParams p;
      p.boost = 1; // the pedal
    p.gain = g;
      p.presence = b; // Blend
      p.cabEnabled = false;
      const auto out = render<BassProcessor>(in, fs, p);
      const size_t a = out.size() / 2, e = out.size();
      const double fund = toneAmplitude(out, fs, 41.2, a, e);
      for (int h = 2; h <= 6; ++h)
        CHECK_MSG(fund > toneAmplitude(out, fs, 41.2 * h, a, e), "gain %g blend %g: H%d above the fundamental", g, b, h);
    }
}

void testBassCabinetIrFollowsTarget()
{
  for (double fs : {44100.0, 48000.0, 96000.0})
  {
    const auto ir = designCabinetIr(fs, 0.0, 7, kBassCabinet);
    CHECK(allFinite(ir));
    for (double f : {50.0, 110.0, 400.0, 1000.0, 1800.0, 3000.0, 4500.0})
    {
      double re = 0, im = 0;
      for (size_t i = 0; i < ir.size(); ++i)
      {
        re += ir[i] * std::cos(2 * kPi * f * double(i) / fs);
        im -= ir[i] * std::sin(2 * kPi * f * double(i) / fs);
      }
      const double got = db(std::sqrt(re * re + im * im));
      const double want = cabinetTargetDb(f, kBassCabinet) - cabinetTargetDb(1000.0, kBassCabinet);
      CHECK_MSG(std::fabs(got - want) < 1.5, "fs=%g f=%g: %.1f dB, target %.1f dB", fs, f, got, want);
    }
  }
}

// ---- tuner ---------------------------------------------------------------------------------

PitchEstimate detect(const std::vector<float>& in, double fs)
{
  PitchDetector pd;
  pd.prepare(fs);
  pd.process(in.data(), int(in.size()));
  return pd.latest();
}

void testNoteFromHz()
{
  const NoteInfo a4 = noteFromHz(440.f);
  CHECK(a4.midi == 69 && a4.pitchClass == 9 && a4.octave == 4 && std::fabs(a4.cents) < 1e-3f);
  const NoteInfo e2 = noteFromHz(82.4069f);
  CHECK(e2.midi == 40 && std::string(pitchClassName(e2.pitchClass)) == "E" && e2.octave == 2);
  const NoteInfo sharp = noteFromHz(440.f * std::pow(2.f, 20.f / 1200.f));
  CHECK_MSG(std::fabs(sharp.cents - 20.f) < 0.01f, "cents %g", sharp.cents);
  CHECK(!noteFromHz(0.f).midi);
}

void testPitchDetectorOnSines()
{
  for (double fs : {44100.0, 48000.0, 96000.0})
    for (double f : {30.87, 41.20, 55.0, 73.42, 82.41, 110.0, 146.83, 196.0, 246.94, 329.63, 440.0, 987.77}) // from bass low B
    {
      const PitchEstimate e = detect(sine(fs, f, 0.3, 0.3f), fs);
      const double cents = e.valid ? 1200.0 * std::log2(e.hz / f) : 999.0;
      CHECK_MSG(e.valid && std::fabs(cents) < 1.0, "fs=%g f=%g -> valid=%d hz=%g (%.2f cents)", fs, f, e.valid, e.hz,
                cents);
    }
}

void testPitchDetectorOnPluckedString()
{
  // Strong 2nd harmonic and a decaying envelope: must still report the fundamental, not the octave.
  const double fs = 48000.0, f0 = 82.41;
  std::vector<float> v(size_t(fs * 0.5));
  for (size_t i = 0; i < v.size(); ++i)
  {
    const double t = i / fs;
    v[i] = float(std::exp(-2.0 * t) *
                 (0.3 * std::sin(2 * kPi * f0 * t) + 0.45 * std::sin(2 * kPi * 2 * f0 * t + 0.3) +
                  0.2 * std::sin(2 * kPi * 3 * f0 * t + 1.1) + 0.1 * std::sin(2 * kPi * 4 * f0 * t)));
  }
  const PitchEstimate e = detect(v, fs);
  const double cents = e.valid ? 1200.0 * std::log2(e.hz / f0) : 999.0;
  CHECK_MSG(e.valid && std::fabs(cents) < 3.0, "valid=%d hz=%g", e.valid, e.hz);
}

void testPitchDetectorRejectsSilenceAndNoise()
{
  const double fs = 48000.0;
  CHECK(!detect(std::vector<float>(size_t(fs * 0.3), 0.f), fs).valid);
  std::mt19937 rng(3);
  std::uniform_real_distribution<float> uni(-0.3f, 0.3f);
  std::vector<float> noise(size_t(fs * 0.3));
  for (float& x : noise) x = uni(rng);
  CHECK(!detect(noise, fs).valid);
}


// ---- cabinet -------------------------------------------------------------------------------

void testConvolverMatchesDirectConvolution()
{
  std::mt19937 rng(9);
  std::uniform_real_distribution<float> uni(-1.f, 1.f);
  for (size_t irLen : {size_t(1), size_t(64), size_t(100), size_t(2048)})
  {
    std::vector<float> ir(irLen), x(5000);
    for (float& v : ir) v = uni(rng) * 0.1f;
    for (float& v : x) v = uni(rng);
    Convolver conv;
    conv.prepare(ir);
    double worst = 0;
    for (size_t n = 0; n < x.size(); ++n)
    {
      double ref = 0;
      for (size_t k = 0; k < irLen && k <= n; ++k)
        ref += double(ir[k]) * x[n - k];
      worst = std::max(worst, std::fabs(double(conv.process(x[n])) - ref));
    }
    CHECK_MSG(worst < 1e-4, "IR length %zu: max error %g", irLen, worst);
  }
}

void testCabinetIrFollowsTarget()
{
  for (double fs : {44100.0, 48000.0, 96000.0})
  {
    const auto ir = designCabinetIr(fs, 0.0);
    CHECK(allFinite(ir));
    for (double f : {100.0, 500.0, 1000.0, 2500.0, 5000.0, 8000.0})
    {
      double re = 0, im = 0;
      for (size_t i = 0; i < ir.size(); ++i)
      {
        re += ir[i] * std::cos(2 * kPi * f * double(i) / fs);
        im -= ir[i] * std::sin(2 * kPi * f * double(i) / fs);
      }
      const double got = db(std::sqrt(re * re + im * im));
      const double want = cabinetTargetDb(f) - cabinetTargetDb(1000.0);
      CHECK_MSG(std::fabs(got - want) < 1.5, "fs=%g f=%g: %.1f dB, target %.1f dB", fs, f, got, want);
    }
  }
}


} // namespace

int main()
{
  testToneStackMatchesCircuit();
  testToneStackDigitalMatchesAnalog();
  testOversamplerRoundTrip();
  testOversamplerRejectsImagesAndAliases();
  testFiniteAndBounded<AmpProcessor>();
  testSilenceInSilenceOut<AmpProcessor>();
  testBlockSizeIndependence<AmpProcessor>();
  testGainAddsDistortionGradually();
  testToneControls();
  testInputTrimDrivesHarder<AmpProcessor>();
  testCabinetRollsOffHighs();
  testParameterJumpsAreSmooth<AmpProcessor>();

  testFiniteAndBounded<BassProcessor>();
  testSilenceInSilenceOut<BassProcessor>();
  testBlockSizeIndependence<BassProcessor>();
  testInputTrimDrivesHarder<BassProcessor>();
  testParameterJumpsAreSmooth<BassProcessor>();
  testBassGainAddsDistortionGradually();
  testBassKeepsLowsWhenDriven();
  testBassToneControls();
  testBassBlendKeepsTheFundamental();
  testBassAmpModeWhenBoostOff();
  testGuitarBoost();
  testGuitarGainZeroIsClean();
  testBassCabinetIrFollowsTarget();
  testConvolverMatchesDirectConvolution();
  testCabinetIrFollowsTarget();
  testNoteFromHz();
  testPitchDetectorOnSines();
  testPitchDetectorOnPluckedString();
  testPitchDetectorRejectsSilenceAndNoise();

  if (gFailures == 0)
    std::printf("all DSP tests passed\n");
  return gFailures == 0 ? 0 : 1;
}
