#pragma once

// Static nonlinearities. Cheap, smooth, and exactly 0 for an input of 0.

namespace celestial {

// Rational tanh approximation (Padé-style), exact saturation at |x| >= 3. Max error ~2%.
inline double fastTanh(double x)
{
  if (x >= 3.0) return 1.0;
  if (x <= -3.0) return -1.0;
  const double x2 = x * x;
  return x * (27.0 + x2) / (27.0 + 9.0 * x2);
}

// Triode-like asymmetric saturation: a tanh curve shifted along its input by `bias`, re-centred so
// f(0) = 0 and normalised to unit slope at 0. Positive bias clips the positive half earlier
// (grid conduction) and the negative half later and softer (cutoff), which adds even harmonics.
// The output has a DC component for large signals: follow it with a high-pass.
class TriodeShaper
{
public:
  void setBias(double bias)
  {
    mBias = bias;
    mOffset = fastTanh(bias);
    const double slope = derivative(bias);
    mScale = slope > 1e-6 ? 1.0 / slope : 1.0;
  }

  double process(double x) const { return (fastTanh(x + mBias) - mOffset) * mScale; }

private:
  static double derivative(double x)
  {
    constexpr double h = 1e-4;
    return (fastTanh(x + h) - fastTanh(x - h)) / (2 * h);
  }

  double mBias = 0.0, mOffset = 0.0, mScale = 1.0;
};

} // namespace celestial
