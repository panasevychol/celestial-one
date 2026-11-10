#pragma once

// RAII guard that flushes denormals to zero on the current thread (FTZ/DAZ).
// Put one at the top of every audio callback.

#if defined(__SSE__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 1)
  #include <xmmintrin.h>
  #define CELESTIAL_DENORMALS_SSE 1
#elif defined(__aarch64__) // clang/gcc inline asm; MSVC ARM64 is not a target
  #define CELESTIAL_DENORMALS_ARM64 1
#endif

namespace celestial {

class ScopedNoDenormals
{
public:
  ScopedNoDenormals()
  {
#if defined(CELESTIAL_DENORMALS_SSE)
    mPrev = _mm_getcsr();
    _mm_setcsr(mPrev | 0x8040); // FTZ | DAZ
#elif defined(CELESTIAL_DENORMALS_ARM64)
    unsigned long long fpcr;
    asm volatile("mrs %0, fpcr" : "=r"(fpcr));
    mPrev = fpcr;
    asm volatile("msr fpcr, %0" : : "r"(fpcr | (1ULL << 24))); // FZ
#endif
  }

  ~ScopedNoDenormals()
  {
#if defined(CELESTIAL_DENORMALS_SSE)
    _mm_setcsr(static_cast<unsigned int>(mPrev));
#elif defined(CELESTIAL_DENORMALS_ARM64)
    asm volatile("msr fpcr, %0" : : "r"(mPrev));
#endif
  }

  ScopedNoDenormals(const ScopedNoDenormals&) = delete;
  ScopedNoDenormals& operator=(const ScopedNoDenormals&) = delete;

private:
  unsigned long long mPrev = 0;
};

} // namespace celestial
