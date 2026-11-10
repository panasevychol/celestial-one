#include "celestial/PitchDetector.h"

#include <algorithm>
#include <cmath>

namespace celestial {

namespace {
constexpr double kTargetRate = 12000.0;
constexpr float kYinThreshold = 0.15f;
constexpr float kMinRms = 0.001f; // about -60 dBFS: below this the tuner shows nothing
constexpr float kMinHz = 30.f, kMaxHz = 1500.f;
} // namespace

NoteInfo noteFromHz(float hz, float referenceHz)
{
  NoteInfo n;
  if (!(hz > 0.f))
    return n;
  const double semis = 12.0 * std::log2(double(hz) / referenceHz) + 69.0;
  n.midi = int(std::lround(semis));
  n.cents = float((semis - n.midi) * 100.0);
  n.pitchClass = ((n.midi % 12) + 12) % 12;
  n.octave = n.midi / 12 - 1;
  return n;
}

const char* pitchClassName(int pc)
{
  static const char* kNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  return kNames[((pc % 12) + 12) % 12];
}

void PitchDetector::prepare(double sampleRate)
{
  mDecimation = std::max(1, int(std::lround(sampleRate / kTargetRate)));
  mRate = sampleRate / mDecimation;
  // Guitar fundamentals stay below ~1.3 kHz; cut well under the decimated Nyquist.
  const double cutoff = std::min(2500.0, 0.4 * mRate);
  mAntiAlias1.design(Biquad::Type::LowPass, cutoff, 0.54, 0.0, sampleRate);
  mAntiAlias2.design(Biquad::Type::LowPass, cutoff, 1.31, 0.0, sampleRate);
  reset();
}

void PitchDetector::reset()
{
  mAntiAlias1.reset();
  mAntiAlias2.reset();
  mBuffer.fill(0.f);
  mWrite = mFilled = mSinceAnalysis = mPhase = 0;
  mLatest = {};
}

bool PitchDetector::process(const float* in, int numSamples)
{
  bool updated = false;
  for (int i = 0; i < numSamples; ++i)
  {
    const double x = mAntiAlias2.process(mAntiAlias1.process(in[i]));
    if (++mPhase < mDecimation)
      continue;
    mPhase = 0;

    mBuffer[mWrite] = float(x);
    mWrite = (mWrite + 1) % kBufferSize;
    mFilled = std::min(mFilled + 1, kBufferSize);
    if (++mSinceAnalysis >= kHop && mFilled == kBufferSize)
    {
      mSinceAnalysis = 0;
      analyse();
      updated = true;
    }
  }
  return updated;
}

void PitchDetector::analyse()
{
  // Most recent kWindow + kMaxLag samples, oldest first: x[t] = buffer[start + t].
  constexpr int kSpan = kWindow + kMaxLag;
  const int start = (mWrite - kSpan + kBufferSize) % kBufferSize;
  auto x = [&](int t) { return mBuffer[(start + t) % kBufferSize]; };

  double energy = 0;
  for (int t = 0; t < kWindow; ++t)
  {
    mFrame[t] = x(t);
    energy += double(mFrame[t]) * mFrame[t];
  }
  PitchEstimate est;
  if (std::sqrt(energy / kWindow) < kMinRms)
  {
    mLatest = est;
    return;
  }

  // Difference function and its cumulative-mean-normalised form (YIN steps 2-3).
  mDiff[0] = 1.f;
  double running = 0;
  for (int tau = 1; tau <= kMaxLag; ++tau)
  {
    double d = 0;
    for (int t = 0; t < kWindow; ++t)
    {
      const double delta = double(mFrame[t]) - x(t + tau);
      d += delta * delta;
    }
    mRawDiff[tau] = d;
    running += d;
    mDiff[tau] = running > 0 ? float(d * tau / running) : 1.f;
  }

  // Absolute threshold (step 4): first dip below the threshold, then walk to its minimum.
  const int minLag = int(mRate / kMaxHz), maxLag = std::min(kMaxLag - 1, int(mRate / kMinHz));
  int tau = -1;
  for (int t = std::max(2, minLag); t < maxLag; ++t)
  {
    if (mDiff[t] < kYinThreshold)
    {
      while (t + 1 < maxLag && mDiff[t + 1] < mDiff[t])
        ++t;
      tau = t;
      break;
    }
  }
  if (tau < 0)
  {
    mLatest = est;
    return;
  }

  // Parabolic interpolation (step 5) on the raw difference: the normalised curve is skewed and
  // biases short periods (high notes) by several cents.
  const double a = mRawDiff[tau - 1], b = mRawDiff[tau], c = mRawDiff[tau + 1];
  const double denom = a - 2 * b + c;
  const double shift = std::fabs(denom) > 1e-12 ? 0.5 * (a - c) / denom : 0.0;
  const double period = tau + std::clamp(shift, -1.0, 1.0);

  est.valid = true;
  est.hz = float(mRate / period);
  est.confidence = float(std::clamp(1.0 - mDiff[tau], 0.0, 1.0));
  mLatest = est;
}

} // namespace celestial
