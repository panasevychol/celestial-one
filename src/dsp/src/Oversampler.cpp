#include "celestial/Oversampler.h"

#include "celestial/Filters.h"

#include <cmath>

namespace celestial {

namespace {

// Zeroth-order modified Bessel function of the first kind (series), for the Kaiser window.
double besselI0(double x)
{
  double sum = 1.0, term = 1.0;
  const double q = x * x / 4.0;
  for (int k = 1; k < 50; ++k)
  {
    term *= q / (double(k) * k);
    sum += term;
    if (term < 1e-12 * sum)
      break;
  }
  return sum;
}

} // namespace

template <int N>
void HalfbandFir<N>::design(double beta)
{
  const int c = kDelay;
  const double norm = besselI0(beta);
  for (int i = 0; i < N; ++i)
  {
    const int n = i - c;
    const double sinc = n == 0 ? 0.5 : std::sin(kPi * n / 2.0) / (kPi * n);
    const double r = double(n) / c;
    const double w = besselI0(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / norm;
    mTaps[i] = sinc * w;
  }
  // Normalise DC gain to exactly 1.
  double sum = 0.0;
  for (double t : mTaps)
    sum += t;
  for (double& t : mTaps)
    t /= sum;
  reset();
}

template <int N>
void HalfbandFir<N>::reset()
{
  mHistory.fill(0.0);
  mPos = 0;
}

template <int N>
double HalfbandFir<N>::push(double x)
{
  mPos = (mPos == 0) ? N - 1 : mPos - 1;
  mHistory[mPos] = x;
  mHistory[mPos + N] = x;
  const double* h = &mHistory[mPos];
  double acc = 0.0;
  for (int i = 0; i < N; ++i)
    acc += mTaps[i] * h[i];
  return acc;
}

template <int N>
void HalfbandFir<N>::upsample(double x, double& y0, double& y1)
{
  y0 = 2.0 * push(x);
  y1 = 2.0 * push(0.0);
}

template <int N>
double HalfbandFir<N>::downsample(double x0, double x1)
{
  const double y = push(x0);
  push(x1);
  return y;
}

template class HalfbandFir<63>;
template class HalfbandFir<17>;

Oversampler4x::Oversampler4x()
{
  mUp1.design(8.0);
  mDown1.design(8.0);
  mUp2.design(6.0);
  mDown2.design(6.0);
}

void Oversampler4x::reset()
{
  mUp1.reset();
  mDown1.reset();
  mUp2.reset();
  mDown2.reset();
}

void Oversampler4x::upsample(const float* in, double* out, int n)
{
  for (int i = 0; i < n; ++i)
  {
    double a, b;
    mUp1.upsample(in[i], a, b);
    mUp2.upsample(a, out[4 * i + 0], out[4 * i + 1]);
    mUp2.upsample(b, out[4 * i + 2], out[4 * i + 3]);
  }
}

void Oversampler4x::downsample(const double* in, float* out, int n)
{
  for (int i = 0; i < n; ++i)
  {
    const double a = mDown2.downsample(in[4 * i + 0], in[4 * i + 1]);
    const double b = mDown2.downsample(in[4 * i + 2], in[4 * i + 3]);
    out[i] = static_cast<float>(mDown1.downsample(a, b));
  }
}

} // namespace celestial
