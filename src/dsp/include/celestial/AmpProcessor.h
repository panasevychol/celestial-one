#pragma once

// Celestial One amp DSP. Framework-independent: no iPlug2, no allocations in process().
//
// Signal chain (docs/PROJECT.md §3):
//   input trim → boost → [8x oversampled: preamp (4 triode-like stages) → tone stack → power amp with sag
//   and presence → output transformer] → cabinet (convolution, bypassable) → output level

#include "celestial/Cabinet.h"
#include "celestial/Filters.h"
#include "celestial/Oversampler.h"
#include "celestial/Shaper.h"
#include "celestial/Smoother.h"
#include "celestial/ToneStack.h"

#include <array>
#include <cmath>

namespace celestial {

struct AmpParams
{
  // Input trim, dB: matches different interfaces/pickups to the amp's expected level.
  float inputDb = 0.0f;

  // Knobs, 0..1 (the UI shows 0..10).
  // Defaults: every knob at noon. The knob scales are centred so that noon gives the voicing the
  // user picked by ear (2026-11-21); see "Knob centres" in AmpProcessor.cpp.
  float gain = 0.5f;
  float bass = 0.5f;
  float mid = 0.5f;
  float treble = 0.5f;
  float presence = 0.5f; // Celestial Bass: the BLEND knob
  float master = 0.5f;

  float outputDb = 0.0f; // Output level, dB
  bool cabEnabled = true;
};

class AmpProcessor
{
public:
  static constexpr float kMinInputDb = -12.0f;
  static constexpr float kMaxInputDb = 12.0f;
  static constexpr float kMinOutputDb = -60.0f;
  static constexpr float kMaxOutputDb = 12.0f;

  // Processing latency in samples at the host rate (from the oversampling filters).
  static constexpr int kLatencySamples = Oversampler::kLatency;

  // Call before processing and whenever the sample rate changes. Not real-time safe.
  void prepare(double sampleRate);

  // Clears internal state (e.g. on transport reset). Real-time safe.
  void reset();

  // Real-time safe. Takes effect smoothly over the next few milliseconds.
  void setParams(const AmpParams& params);

  // Mono in, mono out. `in` and `out` may point to the same buffer. Real-time safe.
  // Output does not depend on how the signal is split into blocks.
  void process(const float* in, float* out, int numSamples);

private:
  static constexpr int kChunk = 8; // base-rate samples between control-rate updates (tone stack needs it this often to stay click-free)
  static constexpr int kOs = Oversampler::kFactor;

  // Knob value smoothed at control rate (once per chunk).
  struct ControlSmoother
  {
    float value = 0.f;
    float coeff = 0.f;
    void prepare(double chunkRate, double timeMs) { coeff = float(std::exp(-1.0 / (chunkRate * timeMs * 0.001))); }
    float step(float target) { return value = target + coeff * (value - target); }
  };

  struct Preamp
  {
    static constexpr int kStages = 4;
    OnePole inputHp;
    Biquad bright, midPush, fizz;
    std::array<TriodeShaper, kStages> shaper;
    std::array<OnePole, kStages> couple; // coupling-cap high-passes (also remove shaper DC)
    std::array<OnePole, kStages> miller; // stage bandwidth low-passes
    void prepare(double fs);
    void reset();
    double process(double x, double gainLin);
  };

  struct PowerAmp
  {
    Biquad presence, depth;
    TriodeShaper shaper;
    EnvelopeFollower sagEnv;
    double sag = 0.0;
    OnePole dcBlock, transformerHp, transformerLp;
    void prepare(double fs);
    void reset();
    double process(double x, double masterLin);
  };

  // Built-in "pedal" in front of the preamp: tight, mid-humped boost (part of the voicing).
  struct PreBoost
  {
    OnePole lowCut, highCut;
    Biquad hump;
    double gain = 1.0;
    void prepare(double fs);
    void reset();
    double process(double x);
  };

  void updateControls(); // once per chunk
  void processChunk(const float* in, float* out, int n);

  double mSampleRate = 48000.0;
  AmpParams mParams;

  Oversampler mOversampler;
  Preamp mPreamp;
  ToneStack mToneStack;
  // Active EQ after the passive stack, driven by the same knobs: widens their range.
  Biquad mToneBass, mToneMid, mToneTreble;
  PowerAmp mPowerAmp;
  PreBoost mBoost;
  Convolver mCabinet;

  ControlSmoother mGain, mBass, mMid, mTreble, mPresence, mMaster;
  float mGainLinStart = 0.f, mGainLinEnd = 0.f;
  float mMasterLinStart = 0.f, mMasterLinEnd = 0.f;
  int mPhase = 0; // position inside the current chunk

  Smoother mInputGain;
  Smoother mOutputGain;
  Smoother mCabMix;

  std::array<double, kChunk * kOs> mOsBuffer{};
  std::array<float, kChunk> mBaseBuffer{};
};

} // namespace celestial
