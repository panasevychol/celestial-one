#pragma once

#include <cmath>

namespace celestial {

// One-pole parameter smoother: removes zipper noise when a value jumps.
class Smoother
{
public:
  void prepare(double sampleRate, float timeMs = 20.0f)
  {
    const double samples = sampleRate * timeMs * 0.001;
    mCoeff = samples > 0.0 ? static_cast<float>(std::exp(-1.0 / samples)) : 0.0f;
  }

  void setTarget(float target) { mTarget = target; }
  void snapToTarget() { mCurrent = mTarget; }

  float next()
  {
    mCurrent = mTarget + mCoeff * (mCurrent - mTarget);
    return mCurrent;
  }

  float current() const { return mCurrent; }

private:
  float mCoeff = 0.0f;
  float mTarget = 0.0f;
  float mCurrent = 0.0f;
};

inline float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }

} // namespace celestial
