#include "celestial/Oversampler.h"

#include "celestial/Filters.h"

#include <cmath>

namespace celestial {

namespace {

// Series terms of the elliptic-function based coefficient formula.
double accNumerator(double q, int order, int c)
{
  double acc = 0.0, term = 0.0;
  int i = 0, sign = 1;
  do
  {
    term = std::pow(q, double(i * (i + 1))) * std::sin((i * 2 + 1) * c * kPi / order) * sign;
    acc += term;
    sign = -sign;
    ++i;
  } while (std::fabs(term) > 1e-100 && i < 100);
  return acc;
}

double accDenominator(double q, int order, int c)
{
  double acc = 0.0, term = 0.0;
  int i = 1, sign = -1;
  do
  {
    term = std::pow(q, double(i * i)) * std::cos(i * 2 * c * kPi / order) * sign;
    acc += term;
    sign = -sign;
    ++i;
  } while (std::fabs(term) > 1e-100 && i < 100);
  return acc;
}

} // namespace

void designHalfband(double* coefs, int numCoefs, double transition)
{
  double k = std::tan((1.0 - transition * 2.0) * kPi / 4.0);
  k *= k;
  const double kksqrt = std::pow(1.0 - k * k, 0.25);
  const double e = 0.5 * (1.0 - kksqrt) / (1.0 + kksqrt);
  const double e4 = e * e * e * e;
  const double q = e * (1.0 + e4 * (2.0 + e4 * (15.0 + 150.0 * e4)));

  const int order = numCoefs * 2 + 1;
  for (int index = 0; index < numCoefs; ++index)
  {
    const int c = index + 1;
    const double num = accNumerator(q, order, c) * std::pow(q, 0.25);
    const double den = accDenominator(q, order, c) + 0.5;
    const double ww = num / den;
    const double wwsq = ww * ww;
    const double x = std::sqrt((1.0 - wwsq * k) * (1.0 - wwsq / k)) / (1.0 + wwsq);
    coefs[index] = (1.0 - x) / (1.0 + x);
  }
}

Oversampler::Oversampler() = default;

void Oversampler::reset()
{
  mUp1.reset();
  mDown1.reset();
  mUp2.reset();
  mDown2.reset();
  mUp3.reset();
  mDown3.reset();
}

void Oversampler::upsample(const float* in, double* out, int n)
{
  for (int i = 0; i < n; ++i)
  {
    double a[2], b[4];
    mUp1.upsample(in[i], a[0], a[1]);
    mUp2.upsample(a[0], b[0], b[1]);
    mUp2.upsample(a[1], b[2], b[3]);
    double* o = out + 8 * i;
    for (int k = 0; k < 4; ++k)
      mUp3.upsample(b[k], o[2 * k], o[2 * k + 1]);
  }
}

void Oversampler::downsample(const double* in, float* out, int n)
{
  for (int i = 0; i < n; ++i)
  {
    const double* x = in + 8 * i;
    double b[4];
    for (int k = 0; k < 4; ++k)
      b[k] = mDown3.downsample(x[2 * k], x[2 * k + 1]);
    const double a0 = mDown2.downsample(b[0], b[1]);
    const double a1 = mDown2.downsample(b[2], b[3]);
    out[i] = static_cast<float>(mDown1.downsample(a0, a1));
  }
}

} // namespace celestial
