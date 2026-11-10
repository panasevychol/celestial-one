#pragma once

// Celestial One amp DSP. Framework-independent: no iPlug2, no allocations in process().
// Step 1 (skeleton): pass-through with a smoothed output level.

#include "celestial/Smoother.h"

namespace celestial {

struct AmpParams
{
  float outputDb = 0.0f; // Output level, dB
};

class AmpProcessor
{
public:
  static constexpr float kMinOutputDb = -60.0f;
  static constexpr float kMaxOutputDb = 12.0f;

  // Call before processing and whenever the sample rate changes. Not real-time safe.
  void prepare(double sampleRate);

  // Clears internal state (e.g. on transport reset). Real-time safe.
  void reset();

  // Real-time safe. Takes effect smoothly over the next few milliseconds.
  void setParams(const AmpParams& params);

  // Mono in, mono out. `in` and `out` may point to the same buffer. Real-time safe.
  void process(const float* in, float* out, int numSamples);

private:
  AmpParams mParams;
  Smoother mOutputGain;
};

} // namespace celestial
