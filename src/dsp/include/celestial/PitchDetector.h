#pragma once

// Monophonic pitch detection for the built-in tuner (YIN, de Cheveigné & Kawahara 2002).
// The input is low-passed and decimated to ~12 kHz, then analysed every ~20 ms. Each analysis is
// spread over the following ~20 ms (a few lags per sample), so no single audio callback pays for
// a whole analysis. Real-time safe: all buffers are fixed-size members.

#include "celestial/Filters.h"

#include <array>

namespace celestial {

struct PitchEstimate
{
  bool valid = false;     // false: silence, noise or no clear pitch
  float hz = 0.f;
  float confidence = 0.f; // 0..1 (1 - YIN aperiodicity)
};

struct NoteInfo
{
  int midi = 0;        // MIDI note number (A4 = 69)
  int pitchClass = 0;  // 0 = C .. 11 = B
  int octave = 0;      // scientific pitch notation (A4 -> 4)
  float cents = 0.f;   // deviation from the nearest equal-tempered note, -50..+50
};

// Nearest equal-tempered note for a frequency (A4 = referenceHz).
NoteInfo noteFromHz(float hz, float referenceHz = 440.f);
// "C", "C#", ... "B".
const char* pitchClassName(int pitchClass);

class PitchDetector
{
public:
  static constexpr int kBufferSize = 1024; // decimated samples kept
  static constexpr int kWindow = 512;      // YIN integration window
  static constexpr int kMaxLag = 480;      // lowest detectable ≈ 25 Hz at 12 kHz
  static constexpr int kHop = 256;         // analysis interval (decimated samples)
  static constexpr int kSpan = kWindow + kMaxLag;
  // Lags computed per decimated sample; must finish an analysis before the next one starts.
  static constexpr int kLagsPerSample = 2;
  static_assert(kMaxLag <= kLagsPerSample * kHop, "analysis would not finish within one hop");

  void prepare(double sampleRate);
  void reset();

  // Feed input samples. Returns true when a new estimate is available via latest().
  bool process(const float* in, int numSamples);
  const PitchEstimate& latest() const { return mLatest; }

private:
  bool startAnalysis();   // true if the result is already known (silence)
  bool advanceAnalysis(); // true when the analysis has just finished
  void finishAnalysis();

  double mRate = 12000.0; // decimated rate
  int mDecimation = 4;
  int mPhase = 0;
  Biquad mAntiAlias1, mAntiAlias2;

  std::array<float, kBufferSize> mBuffer{};
  int mWrite = 0;
  int mFilled = 0;
  int mSinceAnalysis = 0;

  std::array<float, kSpan> mSpan{}; // contiguous snapshot being analysed
  int mNextLag = 0;                  // 0 = idle, else next lag to compute
  double mRunning = 0.0;
  std::array<float, kMaxLag + 1> mDiff{};    // cumulative-mean-normalised difference
  std::array<float, kMaxLag + 2> mRawDiff{}; // raw difference, for sub-sample interpolation
  PitchEstimate mLatest;
};

} // namespace celestial
