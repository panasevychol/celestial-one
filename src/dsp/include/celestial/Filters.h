#pragma once

// Basic linear filters. All real-time safe; coefficients may be recomputed at any time.

#include <algorithm>
#include <cmath>

namespace celestial {

constexpr double kPi = 3.14159265358979323846;

// Keeps a cutoff safely below Nyquist so designs stay stable at any sample rate.
inline double clampCutoff(double hz, double sampleRate)
{
  return std::clamp(hz, 1.0, 0.45 * sampleRate);
}

// One-pole (6 dB/oct) low-pass / high-pass, topology-preserving transform (stable under modulation).
class OnePole
{
public:
  void setCutoff(double hz, double sampleRate)
  {
    const double g = std::tan(kPi * clampCutoff(hz, sampleRate) / sampleRate);
    mG = g / (1.0 + g);
  }

  void reset() { mS = 0.0; }

  double lowpass(double x)
  {
    const double v = (x - mS) * mG;
    const double lp = v + mS;
    mS = lp + v;
    return lp;
  }

  double highpass(double x) { return x - lowpass(x); }

private:
  double mG = 0.0;
  double mS = 0.0;
};

// Second-order section, transposed direct form II. Designs from the RBJ Audio EQ Cookbook.
class Biquad
{
public:
  enum class Type { LowPass, HighPass, Peak, LowShelf, HighShelf };

  void design(Type type, double hz, double q, double gainDb, double sampleRate)
  {
    const double w0 = 2.0 * kPi * clampCutoff(hz, sampleRate) / sampleRate;
    const double cw = std::cos(w0);
    const double alpha = std::sin(w0) / (2.0 * q);
    const double A = std::pow(10.0, gainDb / 40.0);

    double b0 = 1, b1 = 0, b2 = 0, a0 = 1, a1 = 0, a2 = 0;
    switch (type)
    {
      case Type::LowPass:
        b0 = (1 - cw) / 2; b1 = 1 - cw; b2 = (1 - cw) / 2;
        a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
        break;
      case Type::HighPass:
        b0 = (1 + cw) / 2; b1 = -(1 + cw); b2 = (1 + cw) / 2;
        a0 = 1 + alpha; a1 = -2 * cw; a2 = 1 - alpha;
        break;
      case Type::Peak:
        b0 = 1 + alpha * A; b1 = -2 * cw; b2 = 1 - alpha * A;
        a0 = 1 + alpha / A; a1 = -2 * cw; a2 = 1 - alpha / A;
        break;
      case Type::LowShelf:
      {
        const double sq = 2 * std::sqrt(A) * alpha;
        b0 = A * ((A + 1) - (A - 1) * cw + sq);
        b1 = 2 * A * ((A - 1) - (A + 1) * cw);
        b2 = A * ((A + 1) - (A - 1) * cw - sq);
        a0 = (A + 1) + (A - 1) * cw + sq;
        a1 = -2 * ((A - 1) + (A + 1) * cw);
        a2 = (A + 1) + (A - 1) * cw - sq;
        break;
      }
      case Type::HighShelf:
      {
        const double sq = 2 * std::sqrt(A) * alpha;
        b0 = A * ((A + 1) + (A - 1) * cw + sq);
        b1 = -2 * A * ((A - 1) + (A + 1) * cw);
        b2 = A * ((A + 1) + (A - 1) * cw - sq);
        a0 = (A + 1) - (A - 1) * cw + sq;
        a1 = 2 * ((A - 1) - (A + 1) * cw);
        a2 = (A + 1) - (A - 1) * cw - sq;
        break;
      }
    }
    mB0 = b0 / a0; mB1 = b1 / a0; mB2 = b2 / a0;
    mA1 = a1 / a0; mA2 = a2 / a0;
  }

  void reset() { mZ1 = mZ2 = 0.0; }

  double process(double x)
  {
    const double y = mB0 * x + mZ1;
    mZ1 = mB1 * x - mA1 * y + mZ2;
    mZ2 = mB2 * x - mA2 * y;
    return y;
  }

private:
  double mB0 = 1, mB1 = 0, mB2 = 0, mA1 = 0, mA2 = 0;
  double mZ1 = 0, mZ2 = 0;
};

// Envelope follower with separate attack/release times (peak detector on |x|).
class EnvelopeFollower
{
public:
  void prepare(double sampleRate, double attackMs, double releaseMs)
  {
    mAttack = std::exp(-1.0 / (sampleRate * attackMs * 0.001));
    mRelease = std::exp(-1.0 / (sampleRate * releaseMs * 0.001));
  }

  void reset() { mEnv = 0.0; }

  double process(double x)
  {
    const double a = std::fabs(x);
    const double c = a > mEnv ? mAttack : mRelease;
    mEnv = a + c * (mEnv - a);
    return mEnv;
  }

private:
  double mAttack = 0.0, mRelease = 0.0, mEnv = 0.0;
};

} // namespace celestial
