#pragma once

// Minimal in-place radix-2 complex FFT (size must be a power of two). Real-time safe: no allocations.

#include <cmath>
#include <complex>
#include <cstddef>
#include <utility>

namespace celestial {

// Forward transform (e^-i). For the inverse: conjugate, transform, conjugate, divide by n.
inline void fftInPlace(std::complex<double>* a, size_t n)
{
  for (size_t i = 1, j = 0; i < n; ++i)
  {
    size_t bit = n >> 1;
    for (; j & bit; bit >>= 1)
      j ^= bit;
    j ^= bit;
    if (i < j)
      std::swap(a[i], a[j]);
  }
  for (size_t len = 2; len <= n; len <<= 1)
  {
    const double ang = -2.0 * 3.14159265358979323846 / double(len);
    const std::complex<double> wl(std::cos(ang), std::sin(ang));
    for (size_t i = 0; i < n; i += len)
    {
      std::complex<double> w(1.0, 0.0);
      for (size_t k = 0; k < len / 2; ++k)
      {
        const std::complex<double> u = a[i + k], v = a[i + k + len / 2] * w;
        a[i + k] = u + v;
        a[i + k + len / 2] = u - v;
        w *= wl;
      }
    }
  }
}

inline void ifftInPlace(std::complex<double>* a, size_t n)
{
  for (size_t i = 0; i < n; ++i)
    a[i] = std::conj(a[i]);
  fftInPlace(a, n);
  for (size_t i = 0; i < n; ++i)
    a[i] = std::conj(a[i]) / double(n);
}

} // namespace celestial
