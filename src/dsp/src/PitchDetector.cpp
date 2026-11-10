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
  mNextLag = 0;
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

    // Keep any analysis in progress moving: a few lags per decimated sample, so the work is
    // spread evenly over time instead of landing in one audio callback.
    if (mNextLag > 0 && advanceAnalysis())
      updated = true;

    if (++mSinceAnalysis >= kHop && mFilled == kBufferSize)
    {
      mSinceAnalysis = 0;
      if (startAnalysis())
        updated = true; // silence: result is immediate
    }
  }
  return updated;
}

bool PitchDetector::startAnalysis()
{
  // Snapshot the most recent kSpan samples, oldest first, into a contiguous array.
  const int start = (mWrite - kSpan + kBufferSize) % kBufferSize;
  for (int t = 0; t < kSpan; ++t)
    mSpan[t] = mBuffer[(start + t) % kBufferSize];

  double energy = 0;
  for (int t = 0; t < kWindow; ++t)
    energy += double(mSpan[t]) * mSpan[t];
  if (std::sqrt(energy / kWindow) < kMinRms)
  {
    mLatest = {};
    mNextLag = 0;
    return true;
  }
  mDiff[0] = 1.f;
  mRunning = 0.0;
  mNextLag = 1;
  return false;
}

bool PitchDetector::advanceAnalysis()
{
  // Difference function and its cumulative-mean-normalised form (YIN steps 2-3).
  for (int step = 0; step < kLagsPerSample && mNextLag <= kMaxLag; ++step, ++mNextLag)
  {
    const int tau = mNextLag;
    const float* a = mSpan.data();
    const float* b = mSpan.data() + tau;
    float d = 0.f; // contiguous float loop: vectorises
    for (int t = 0; t < kWindow; ++t)
    {
      const float delta = a[t] - b[t];
      d += delta * delta;
    }
    mRawDiff[tau] = d;
    mRunning += d;
    mDiff[tau] = mRunning > 0 ? float(double(d) * tau / mRunning) : 1.f;
  }
  if (mNextLag <= kMaxLag)
    return false;
  mNextLag = 0;
  finishAnalysis();
  return true;
}

void PitchDetector::finishAnalysis()
{
  PitchEstimate est;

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
