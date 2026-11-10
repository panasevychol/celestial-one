#include "celestial/ToneStack.h"

#include <algorithm>

namespace celestial {

ToneStack::Analog ToneStack::analogCoefficients(double t, double l, double m, const Components& c)
{
  t = std::clamp(t, 0.0, 1.0);
  l = std::clamp(l, 0.0, 1.0);
  m = std::clamp(m, 0.0, 1.0);

  const double R1 = c.R1, R2 = c.R2, R3 = c.R3, R4 = c.R4;
  const double C1 = c.C1, C2 = c.C2, C3 = c.C3;

  Analog h{};
  h.b[0] = 0.0;
  h.b[1] = C1 * R1 * t + C1 * R2 * l + C1 * R3 * m + C2 * R2 * l + C2 * R3 * m + C3 * R3 * m;
  h.b[2] = C1 * C2 * R1 * R2 * l + C1 * C2 * R1 * R3 * m + C1 * C2 * R1 * R4 * t + C1 * C2 * R2 * R4 * l
         + C1 * C2 * R3 * R4 * m + C1 * C3 * R1 * R3 * m + C1 * C3 * R1 * R4 * t + C1 * C3 * R2 * R3 * l * m
         + C1 * C3 * R2 * R4 * l + C1 * C3 * R3 * R4 * m + C2 * C3 * R2 * R3 * l * m;
  h.b[3] = C1 * C2 * C3 * R2 * l * (R1 * R3 * m + R1 * R4 * t + R3 * R4 * m);

  h.a[0] = 1.0;
  h.a[1] = C1 * R1 + C1 * R2 * l + C1 * R3 * m + C2 * R2 * l + C2 * R3 * m + C2 * R4 + C3 * R3 * m + C3 * R4;
  h.a[2] = C1 * C2 * R1 * R2 * l + C1 * C2 * R1 * R3 * m + C1 * C2 * R1 * R4 + C1 * C2 * R2 * R4 * l
         + C1 * C2 * R3 * R4 * m + C1 * C3 * R1 * R3 * m + C1 * C3 * R1 * R4 + C1 * C3 * R2 * R3 * l * m
         + C1 * C3 * R2 * R4 * l + C1 * C3 * R3 * R4 * m + C2 * C3 * R2 * R3 * l * m + C2 * C3 * R2 * R4 * l;
  h.a[3] = C1 * C2 * C3 * R1 * R2 * R3 * l * m + C1 * C2 * C3 * R1 * R2 * R4 * l + C1 * C2 * C3 * R2 * R3 * R4 * l * m;
  return h;
}

void ToneStack::prepare(double sampleRate)
{
  mSampleRate = sampleRate;
  setPositions(0.5, 0.5, 0.5);
  reset();
}

void ToneStack::reset()
{
  mZ[0] = mZ[1] = mZ[2] = 0.0;
}

void ToneStack::setPositions(double treble, double bass, double mid)
{
  const Analog h = analogCoefficients(treble, bass, mid);

  // Bilinear transform, s = K (1 - z^-1) / (1 + z^-1).
  const double K = 2.0 * mSampleRate;
  const double K2 = K * K, K3 = K2 * K;
  auto bilinear = [&](const double* p, double* out) {
    out[0] = p[0] + p[1] * K + p[2] * K2 + p[3] * K3;
    out[1] = 3 * p[0] + p[1] * K - p[2] * K2 - 3 * p[3] * K3;
    out[2] = 3 * p[0] - p[1] * K - p[2] * K2 + 3 * p[3] * K3;
    out[3] = p[0] - p[1] * K + p[2] * K2 - p[3] * K3;
  };
  double B[4], A[4];
  bilinear(h.b, B);
  bilinear(h.a, A);
  for (int i = 0; i < 4; ++i)
  {
    mB[i] = B[i] / A[0];
    mA[i] = A[i] / A[0];
  }
}

double ToneStack::process(double x)
{
  // Transposed direct form II, third order.
  const double y = mB[0] * x + mZ[0];
  mZ[0] = mB[1] * x - mA[1] * y + mZ[1];
  mZ[1] = mB[2] * x - mA[2] * y + mZ[2];
  mZ[2] = mB[3] * x - mA[3] * y;
  return y;
}

} // namespace celestial
