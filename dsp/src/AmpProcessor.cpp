#include "celestial/AmpProcessor.h"

#include <algorithm>

namespace celestial {

namespace {
float clampOutputDb(float db)
{
  return std::clamp(db, AmpProcessor::kMinOutputDb, AmpProcessor::kMaxOutputDb);
}
} // namespace

void AmpProcessor::prepare(double sampleRate)
{
  mOutputGain.prepare(sampleRate);
  reset();
}

void AmpProcessor::reset()
{
  mOutputGain.setTarget(dbToGain(clampOutputDb(mParams.outputDb)));
  mOutputGain.snapToTarget();
}

void AmpProcessor::setParams(const AmpParams& params)
{
  mParams = params;
  mOutputGain.setTarget(dbToGain(clampOutputDb(params.outputDb)));
}

void AmpProcessor::process(const float* in, float* out, int numSamples)
{
  for (int i = 0; i < numSamples; ++i)
    out[i] = in[i] * mOutputGain.next();
}

} // namespace celestial
