#pragma once

// Celestial Bass amp DSP. Framework-independent: no iPlug2, no allocations in process().
// Same parameters and interface as AmpProcessor, so both plugins share one wrapper.
// AmpParams::presence is the BLEND knob here (how much clean low end goes under the drive).
//
// Signal chain (docs/PROJECT.md §3b):
//   input trim → [8x oversampled: preamp (3 triode-like stages, gain pot after the first), its low
//   band crossfaded with a clean copy by Blend (crossover 120 Hz) → active EQ (bass, mid, treble) →
//   power amp with sag → output transformer] → cabinet (bass IR, bypassable) → output level

#include "celestial/AmpProcessor.h" // AmpParams
#include "celestial/Cabinet.h"
#include "celestial/Filters.h"
#include "celestial/Oversampler.h"
#include "celestial/Shaper.h"
#include "celestial/Smoother.h"

#include <array>
#include <cmath>

namespace celestial {

class BassProcessor
{
public:
  static constexpr float kMinInputDb = -12.0f;
  static constexpr float kMaxInputDb = 12.0f;
  static constexpr float kMinOutputDb = -60.0f;
  static constexpr float kMaxOutputDb = 12.0f;
  static constexpr int kLatencySamples = Oversampler::kLatency;

  void prepare(double sampleRate); // not real-time safe
  void reset();
  void setParams(const AmpParams& params);
  // Mono in, mono out; `in` and `out` may alias. Output does not depend on the block size.
  void process(const float* in, float* out, int numSamples);

private:
  static constexpr int kChunk = 8; // base-rate samples between control-rate updates
  static constexpr int kOs = Oversampler::kFactor;

  struct ControlSmoother
  {
    float value = 0.f;
    float coeff = 0.f;
    void prepare(double chunkRate, double timeMs) { coeff = float(std::exp(-1.0 / (chunkRate * timeMs * 0.001))); }
    float step(float target) { return value = target + coeff * (value - target); }
  };

  struct Preamp
  {
    static constexpr int kStages = 3;
    OnePole inputHp;
    Biquad bright, midPush, fizz, clank;
    Biquad xHighD[2], xLowD[2], xLowClean[2]; // Linkwitz-Riley crossover (2 Butterworth biquads each)
    std::array<TriodeShaper, kStages> shaper;
    std::array<OnePole, kStages> couple;
    std::array<OnePole, kStages> miller;
    void prepare(double fs);
    void reset();
    void setBlend(double blend, double fs); // per chunk
    // `blend` 0..1: low band from distorted (0) to clean (1); `cleanGain`: level of the clean band.
    double process(double x, double gainLin, double blend, double cleanGain);
  };

  struct PowerAmp
  {
    Biquad depth;
    TriodeShaper shaper;
    EnvelopeFollower sagEnv;
    double sag = 0.0;
    OnePole dcBlock, transformerHp, transformerLp;
    void prepare(double fs);
    void reset();
    double process(double x, double masterLin);
  };

  void updateControls(); // once per chunk
  void processChunk(const float* in, float* out, int n);

  double mSampleRate = 48000.0;
  AmpParams mParams;

  Oversampler mOversampler;
  Preamp mPreamp;
  Biquad mToneBass, mToneMid, mToneTreble;
  PowerAmp mPowerAmp;
  Convolver mCabinet;

  ControlSmoother mGain, mBass, mMid, mTreble, mBlend, mMaster;
  float mGainLinStart = 0.f, mGainLinEnd = 0.f;
  float mMasterLinStart = 0.f, mMasterLinEnd = 0.f;
  float mBlendPos = 0.5f, mCleanGain = 0.f;
  int mPhase = 0;

  Smoother mInputGain;
  Smoother mOutputGain;
  Smoother mCabMix;

  std::array<double, kChunk * kOs> mOsBuffer{};
  std::array<float, kChunk> mBaseBuffer{};
};

} // namespace celestial
