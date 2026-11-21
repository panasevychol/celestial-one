#include "celestial/Cabinet.h"

#include "celestial/Fft.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace celestial {

namespace {

constexpr double kPi = 3.14159265358979323846;

// Guitar: closed-back 4x12, close mic. (Hz, dB)
constexpr double kGuitarTarget[][2] = {
  {20, -45},   {40, -28},   {60, -12},  {80, -3},   {110, 2},   {150, 0},   {300, -1},  {500, -2},
  {800, 0},    {1200, 1},   {1600, 3},  {2000, 1},  {2500, 6},  {3000, 4},  {3500, 5},  {4200, -3},
  {5000, 2},   {5600, -6},  {6500, -18}, {8000, -30}, {10000, -42}, {14000, -55}, {24000, -70},
};

// Bass: a big closed-back cab of 10" speakers without a horn (8x10-like), close mic. Deep and full:
// broad +3..4 dB body from 65 to 150 Hz, flat low mids, a mild 1.3-2.4 kHz presence, steep roll-off
// above 3 kHz (no tweeter). The first version (2026-11-21, more 4x10-like) was 2-3 dB leaner in the
// lows and thin next to the user's reference. (Hz, dB)
constexpr double kBassTarget[][2] = {
  {20, -28},   {30, -12},   {40, -4},   {50, 0},    {65, 2.5},  {85, 3.5},  {110, 4},   {150, 3.5},
  {250, 2},    {400, 0.5},  {600, 0},   {900, 0},   {1300, 1},  {1800, 1.5}, {2400, 0.5}, {3000, -2},
  {3600, -6},  {4500, -14}, {5500, -24}, {7000, -35}, {9000, -46}, {12000, -56}, {24000, -70},
};

template <size_t N>
constexpr int count(const double (&)[N][2]) { return int(N); }

size_t nextPow2(size_t n)
{
  size_t p = 1;
  while (p < n)
    p <<= 1;
  return p;
}

} // namespace

const CabinetCurve kGuitarCabinet{kGuitarTarget, count(kGuitarTarget), 300.0, 600.0, 6000.0, 9000.0, 2048.0 / 48000.0};
const CabinetCurve kBassCabinet{kBassTarget, count(kBassTarget), 200.0, 400.0, 3000.0, 5000.0, 4096.0 / 48000.0};

double cabinetTargetDb(double f, const CabinetCurve& c)
{
  const auto& p = c.points;
  if (f <= p[0][0])
    return p[0][1];
  for (int i = 1; i < c.numPoints; ++i)
    if (f <= p[i][0])
    {
      const double t = (std::log(f) - std::log(p[i - 1][0])) / (std::log(p[i][0]) - std::log(p[i - 1][0]));
      return p[i - 1][1] + t * (p[i][1] - p[i - 1][1]);
    }
  return p[c.numPoints - 1][1];
}

std::vector<float> designCabinetIr(double fs, double rippleDb, unsigned seed, const CabinetCurve& curve)
{
  // Ripple: seeded values on a 1/24-octave grid from rippleStartHz, faded in and out at the ends.
  std::mt19937 rng(seed);
  std::normal_distribution<double> nd(0.0, 1.0);
  std::vector<double> grid(300);
  for (double& g : grid)
    g = nd(rng) * rippleDb;
  auto ripple = [&](double f) {
    if (rippleDb <= 0.0 || f < curve.rippleStartHz || f > curve.rippleEndHz)
      return 0.0;
    const double o = 24.0 * std::log2(f / curve.rippleStartHz);
    const int i = int(o);
    const double t = o - i;
    double w = 1.0;
    if (f < curve.rippleFullHz) w = (f - curve.rippleStartHz) / (curve.rippleFullHz - curve.rippleStartHz);
    if (f > curve.rippleFadeHz) w = std::max(0.0, (curve.rippleEndHz - f) / (curve.rippleEndHz - curve.rippleFadeHz));
    return (grid[size_t(i)] * (1.0 - t) + grid[size_t(i) + 1] * t) * w;
  };

  // Spectral resolution independent of the sample rate (~2.9 Hz bins).
  const size_t n = nextPow2(size_t(16384.0 * fs / 48000.0));
  std::vector<std::complex<double>> c(n);
  for (size_t k = 0; k < n; ++k)
  {
    const size_t kk = k <= n / 2 ? k : n - k;
    const double f = std::max(1.0, double(kk) * fs / double(n));
    c[k] = std::log(std::pow(10.0, (cabinetTargetDb(f, curve) + ripple(f)) / 20.0));
  }
  // Real cepstrum, fold to make it causal (minimum phase), back to the spectrum, exponentiate.
  ifftInPlace(c.data(), n);
  for (size_t i = 1; i < n / 2; ++i)
    c[i] *= 2.0;
  for (size_t i = n / 2 + 1; i < n; ++i)
    c[i] = 0.0;
  fftInPlace(c.data(), n);
  for (auto& v : c)
    v = std::exp(v);
  ifftInPlace(c.data(), n);

  const size_t len = size_t(std::lround(curve.irSeconds * fs));
  const size_t fade = len / 4;
  std::vector<float> ir(len);
  for (size_t i = 0; i < len; ++i)
  {
    const double w = i < len - fade ? 1.0 : 0.5 * (1.0 + std::cos(kPi * double(i - (len - fade)) / double(fade)));
    ir[i] = float(c[i].real() * w);
  }
  // 0 dB at 1 kHz.
  double re = 0, im = 0;
  for (size_t i = 0; i < len; ++i)
  {
    re += ir[i] * std::cos(2 * kPi * 1000.0 * double(i) / fs);
    im -= ir[i] * std::sin(2 * kPi * 1000.0 * double(i) / fs);
  }
  const float g = float(1.0 / std::sqrt(re * re + im * im));
  for (float& v : ir)
    v *= g;
  return ir;
}

void Convolver::prepare(const std::vector<float>& ir)
{
  const size_t len = std::max<size_t>(ir.size(), kBlock);
  mPartitions = int((len + kBlock - 1) / kBlock);
  mHead.assign(kBlock, 0.f);
  for (size_t i = 0; i < size_t(kBlock) && i < ir.size(); ++i)
    mHead[i] = ir[i];

  const int bins = kBlock + 1;
  mWork.assign(2 * kBlock, 0.0);
  mTailSpectra.assign(size_t(std::max(0, mPartitions - 1)) * bins, 0.0);
  for (int p = 1; p < mPartitions; ++p)
  {
    std::fill(mWork.begin(), mWork.end(), 0.0);
    for (int i = 0; i < kBlock; ++i)
    {
      const size_t idx = size_t(p) * kBlock + size_t(i);
      mWork[size_t(i)] = idx < ir.size() ? ir[idx] : 0.f;
    }
    fftInPlace(mWork.data(), mWork.size());
    std::copy(mWork.begin(), mWork.begin() + bins, mTailSpectra.begin() + size_t(p - 1) * bins);
  }
  mInputSpectra.assign(size_t(mPartitions) * bins, 0.0);
  mHistory.assign(2 * kBlock, 0.f);
  mLastTwoBlocks.assign(2 * kBlock, 0.f);
  mTail.assign(kBlock, 0.f);
  reset();
}

void Convolver::reset()
{
  std::fill(mInputSpectra.begin(), mInputSpectra.end(), 0.0);
  std::fill(mHistory.begin(), mHistory.end(), 0.f);
  std::fill(mLastTwoBlocks.begin(), mLastTwoBlocks.end(), 0.f);
  std::fill(mTail.begin(), mTail.end(), 0.f);
  mSpectrumPos = 0;
  mHistoryPos = 0;
  mPos = 0;
}

void Convolver::processBlockTail()
{
  // Spectrum of the last two blocks (overlap-save input), stored in the ring.
  const int bins = kBlock + 1;
  for (int i = 0; i < 2 * kBlock; ++i)
    mWork[size_t(i)] = mLastTwoBlocks[size_t(i)];
  fftInPlace(mWork.data(), mWork.size());
  mSpectrumPos = (mSpectrumPos + 1) % mPartitions;
  std::copy(mWork.begin(), mWork.begin() + bins, mInputSpectra.begin() + size_t(mSpectrumPos) * bins);

  // Partitions 1..P-1 only use complete past blocks, so their output for the coming block is ready now.
  std::fill(mWork.begin(), mWork.end(), 0.0);
  for (int p = 1; p < mPartitions; ++p)
  {
    const int s = (mSpectrumPos - (p - 1) + mPartitions) % mPartitions;
    const std::complex<double>* x = &mInputSpectra[size_t(s) * bins];
    const std::complex<double>* h = &mTailSpectra[size_t(p - 1) * bins];
    for (int k = 0; k < bins; ++k)
      mWork[size_t(k)] += x[k] * h[k];
  }
  for (int k = 1; k < kBlock; ++k) // real signal: mirror the upper half
    mWork[size_t(2 * kBlock - k)] = std::conj(mWork[size_t(k)]);
  ifftInPlace(mWork.data(), mWork.size());
  for (int i = 0; i < kBlock; ++i)
    mTail[size_t(i)] = float(mWork[size_t(kBlock + i)].real());
}

float Convolver::process(float x)
{
  // Direct head: the first kBlock taps.
  mHistoryPos = (mHistoryPos == 0) ? kBlock - 1 : mHistoryPos - 1;
  mHistory[size_t(mHistoryPos)] = x;
  mHistory[size_t(mHistoryPos + kBlock)] = x;
  const float* hist = &mHistory[size_t(mHistoryPos)];
  float y = 0.f;
  for (int i = 0; i < kBlock; ++i)
    y += mHead[size_t(i)] * hist[i];
  y += mTail[size_t(mPos)];

  mLastTwoBlocks[size_t(kBlock + mPos)] = x;
  if (++mPos == kBlock)
  {
    mPos = 0;
    if (mPartitions > 1)
      processBlockTail();
    std::copy(mLastTwoBlocks.begin() + kBlock, mLastTwoBlocks.end(), mLastTwoBlocks.begin());
  }
  return y;
}

} // namespace celestial
