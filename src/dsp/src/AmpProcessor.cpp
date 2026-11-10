#include "celestial/AmpProcessor.h"

#include <algorithm>
#include <cmath>

namespace celestial {

namespace {

// ---------------------------------------------------------------------------------------------
// Voicing. All the "sound" constants live here so tuning stays in one place.
// Input level assumption: 0 dBFS ≈ peak of a hot humbucker; typical playing peaks at 0.2..0.5.
// ---------------------------------------------------------------------------------------------
namespace voicing {
// Preamp
constexpr double kInputHpHz = 90.0;       // tightens the low end before the first stage
constexpr double kBrightHz = 1500.0;     // treble lift into the gain pot (bright cap)
constexpr double kBrightDb = 5.0;  // upper-mid bite into the gain stages ("metallic" edge)
constexpr double kMidPushHz = 1100.0;     // mid-forward character before the tone stack
constexpr double kMidPushDb = 3.0;
constexpr double kStage1Gain = 2.0;
constexpr double kStage2Gain = 6.0;
constexpr double kStage3Gain = 6.0;
// Later stages nearly symmetric: odd harmonics read as tight and aggressive; strong asymmetry
// (even harmonics + bias shift under heavy drive) sounded fat and farty at high gain.
constexpr double kBias1 = 0.25, kBias2 = -0.15, kBias3 = 0.12;
// Coupling high-passes keep lows out of the high-gain stages: tight, no low-end mud or flub.
constexpr double kCouple1Hz = 20.0, kCouple2Hz = 220.0, kCouple3Hz = 120.0;
constexpr double kMiller1Hz = 14000.0, kMiller2Hz = 9000.0, kMiller3Hz = 8000.0;
// Gain pot: -34..+24 dB with a taper (dB = min + range * k^taper). Measured (440 Hz sine, cab
// off): 30% THD from about -22 dBFS input at 5 and -48 dBFS at 10; gain 0 stays clean.
// History 2026-11-10: -40..+20 linear was too little at 5; -34..+40 (k^0.6) far too much.
constexpr double kGainMinDb = -34.0, kGainMaxDb = 24.0, kGainTaper = 0.85;
constexpr double kToneStackMakeup = 3.0;

// Power amp
constexpr double kMasterMinDb = -36.0, kMasterMaxDb = 6.0;
constexpr double kPresenceHz = 3500.0, kPresenceMinDb = -6.0, kPresenceMaxDb = 10.0;

// Active EQ stacked on the passive tone stack (±dB at the knob extremes, 0 dB at noon), so the
// knobs are clearly audible even after the distortion compresses everything.
constexpr double kBassHz = 120.0, kBassRangeDb = 8.0;
constexpr double kMidHz = 650.0, kMidQ = 0.8, kMidRangeDb = 8.0;
constexpr double kTrebleHz = 2500.0, kTrebleRangeDb = 8.0;
constexpr double kDepthHz = 90.0, kDepthDb = 0.5;
constexpr double kPowerBias = 0.08; // nearly symmetric push-pull, a touch of even harmonics
constexpr double kSagAmount = 0.6, kSagAttackMs = 8.0, kSagReleaseMs = 150.0;
constexpr double kTransformerHpHz = 35.0, kTransformerLpHz = 12000.0;

// Cabinet (closed-back 4x12 flavour)
constexpr double kCabHpHz = 65.0, kCabHpQ = 0.8;
constexpr double kCabResHz = 110.0, kCabResQ = 1.4, kCabResDb = 2.0;
constexpr double kCabScoopHz = 450.0, kCabScoopQ = 0.9, kCabScoopDb = -2.5;
constexpr double kCabPresHz = 2200.0, kCabPresQ = 1.2, kCabPresDb = 3.5;
constexpr double kCabLp1Hz = 5200.0, kCabLp1Q = 0.9;
constexpr double kCabLp2Hz = 6500.0, kCabLp2Q = 0.6;

// Overall
constexpr double kOutputTrim = 0.7; // brings the default setting to a sensible level

// Controls
constexpr double kControlSmoothMs = 30.0;
constexpr double kCabFadeMs = 10.0;
} // namespace voicing

double dbToLin(double db) { return std::pow(10.0, db / 20.0); }

// Audio-taper pot: resistance fraction for a knob position (≈10% at the midpoint).
double audioTaper(double x) { return (std::pow(10.0, 2.0 * x) - 1.0) / 99.0; }

double gainKnobToLin(double k)
{
  return dbToLin(voicing::kGainMinDb + (voicing::kGainMaxDb - voicing::kGainMinDb) * std::pow(k, voicing::kGainTaper));
}
double masterKnobToLin(double k) { return dbToLin(voicing::kMasterMinDb + (voicing::kMasterMaxDb - voicing::kMasterMinDb) * k); }

float clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }

} // namespace

// ---- Preamp --------------------------------------------------------------------------------

void AmpProcessor::Preamp::prepare(double fs)
{
  using namespace voicing;
  inputHp.setCutoff(kInputHpHz, fs);
  bright.design(Biquad::Type::HighShelf, kBrightHz, 0.7, kBrightDb, fs);
  midPush.design(Biquad::Type::Peak, kMidPushHz, 0.8, kMidPushDb, fs);
  shaper1.setBias(kBias1);
  shaper2.setBias(kBias2);
  shaper3.setBias(kBias3);
  couple1.setCutoff(kCouple1Hz, fs);
  couple2.setCutoff(kCouple2Hz, fs);
  couple3.setCutoff(kCouple3Hz, fs);
  miller1.setCutoff(kMiller1Hz, fs);
  miller2.setCutoff(kMiller2Hz, fs);
  miller3.setCutoff(kMiller3Hz, fs);
}

void AmpProcessor::Preamp::reset()
{
  inputHp.reset();
  bright.reset();
  midPush.reset();
  couple1.reset(); couple2.reset(); couple3.reset();
  miller1.reset(); miller2.reset(); miller3.reset();
}

double AmpProcessor::Preamp::process(double x, double gainLin)
{
  using namespace voicing;
  x = inputHp.highpass(x);

  // Stage 1: fixed gain, before the gain pot.
  x = shaper1.process(kStage1Gain * x);
  x = miller1.lowpass(couple1.highpass(x));

  // Gain pot with bright lift.
  x = bright.process(x) * gainLin;

  // Stage 2: the main gain stage; tight low end.
  x = shaper2.process(kStage2Gain * x);
  x = miller2.lowpass(couple2.highpass(x));

  // Stage 3.
  x = shaper3.process(kStage3Gain * midPush.process(x));
  x = miller3.lowpass(couple3.highpass(x));

  return x;
}

// ---- Power amp -----------------------------------------------------------------------------

void AmpProcessor::PowerAmp::prepare(double fs)
{
  using namespace voicing;
  depth.design(Biquad::Type::LowShelf, kDepthHz, 0.7, kDepthDb, fs);
  shaper.setBias(kPowerBias);
  sagEnv.prepare(fs, kSagAttackMs, kSagReleaseMs);
  dcBlock.setCutoff(10.0, fs);
  transformerHp.setCutoff(kTransformerHpHz, fs);
  transformerLp.setCutoff(kTransformerLpHz, fs);
}

void AmpProcessor::PowerAmp::reset()
{
  presence.reset();
  depth.reset();
  sagEnv.reset();
  sag = 0.0;
  dcBlock.reset();
  transformerHp.reset();
  transformerLp.reset();
}

double AmpProcessor::PowerAmp::process(double x, double masterLin)
{
  using namespace voicing;
  x = presence.process(depth.process(x * masterLin));

  // Sag: a loud recent signal lowers the "supply", which lowers headroom and compresses.
  const double supply = 1.0 / (1.0 + kSagAmount * sag);
  double y = supply * shaper.process(x / supply);
  sag = sagEnv.process(y);

  y = dcBlock.highpass(y);
  return transformerLp.lowpass(transformerHp.highpass(y));
}

// ---- Cabinet -------------------------------------------------------------------------------

void AmpProcessor::Cabinet::prepare(double fs)
{
  using namespace voicing;
  using T = Biquad::Type;
  sections[0].design(T::HighPass, kCabHpHz, kCabHpQ, 0.0, fs);
  sections[1].design(T::Peak, kCabResHz, kCabResQ, kCabResDb, fs);
  sections[2].design(T::Peak, kCabScoopHz, kCabScoopQ, kCabScoopDb, fs);
  sections[3].design(T::Peak, kCabPresHz, kCabPresQ, kCabPresDb, fs);
  sections[4].design(T::LowPass, kCabLp1Hz, kCabLp1Q, 0.0, fs);
  sections[5].design(T::LowPass, kCabLp2Hz, kCabLp2Q, 0.0, fs);
}

void AmpProcessor::Cabinet::reset()
{
  for (auto& s : sections)
    s.reset();
}

double AmpProcessor::Cabinet::process(double x)
{
  for (auto& s : sections)
    x = s.process(x);
  return x;
}

// ---- AmpProcessor --------------------------------------------------------------------------

void AmpProcessor::prepare(double sampleRate)
{
  mSampleRate = sampleRate;
  const double osRate = sampleRate * kOs;

  mPreamp.prepare(osRate);
  mToneStack.prepare(osRate);
  mPowerAmp.prepare(osRate);
  mCabinet.prepare(sampleRate);

  const double chunkRate = sampleRate / kChunk;
  for (ControlSmoother* s : {&mGain, &mBass, &mMid, &mTreble, &mPresence, &mMaster})
    s->prepare(chunkRate, voicing::kControlSmoothMs);

  mInputGain.prepare(sampleRate);
  mOutputGain.prepare(sampleRate);
  mCabMix.prepare(sampleRate, float(voicing::kCabFadeMs));

  reset();
}

void AmpProcessor::reset()
{
  mOversampler.reset();
  mPreamp.reset();
  mToneStack.reset();
  mToneBass.reset();
  mToneMid.reset();
  mToneTreble.reset();
  mPowerAmp.reset();
  mCabinet.reset();

  // Jump straight to the current settings: no fade-in from stale values.
  mGain.value = clamp01(mParams.gain);
  mBass.value = clamp01(mParams.bass);
  mMid.value = clamp01(mParams.mid);
  mTreble.value = clamp01(mParams.treble);
  mPresence.value = clamp01(mParams.presence);
  mMaster.value = clamp01(mParams.master);
  mGainLinEnd = float(gainKnobToLin(mGain.value));
  mMasterLinEnd = float(masterKnobToLin(mMaster.value));
  mPhase = 0;

  setParams(mParams);
  mInputGain.snapToTarget();
  mOutputGain.snapToTarget();
  mCabMix.snapToTarget();
}

void AmpProcessor::setParams(const AmpParams& params)
{
  mParams = params;
  mInputGain.setTarget(dbToGain(std::clamp(params.inputDb, kMinInputDb, kMaxInputDb)));
  mOutputGain.setTarget(dbToGain(std::clamp(params.outputDb, kMinOutputDb, kMaxOutputDb)));
  mCabMix.setTarget(params.cabEnabled ? 1.0f : 0.0f);
}

void AmpProcessor::updateControls()
{
  using namespace voicing;
  mGain.step(clamp01(mParams.gain));
  mBass.step(clamp01(mParams.bass));
  mMid.step(clamp01(mParams.mid));
  mTreble.step(clamp01(mParams.treble));
  mPresence.step(clamp01(mParams.presence));
  mMaster.step(clamp01(mParams.master));

  // Gain and master are ramped per sample across the chunk; filters are updated per chunk.
  mGainLinStart = mGainLinEnd;
  mGainLinEnd = float(gainKnobToLin(mGain.value));
  mMasterLinStart = mMasterLinEnd;
  mMasterLinEnd = float(masterKnobToLin(mMaster.value));

  mToneStack.setPositions(mTreble.value, audioTaper(mBass.value), mMid.value);
  const double fsOs = mSampleRate * kOs;
  auto bipolar = [](float knob) { return 2.0 * (double(knob) - 0.5); }; // -1..+1, 0 at noon
  mToneBass.design(Biquad::Type::LowShelf, kBassHz, 0.7, kBassRangeDb * bipolar(mBass.value), fsOs);
  mToneMid.design(Biquad::Type::Peak, kMidHz, kMidQ, kMidRangeDb * bipolar(mMid.value), fsOs);
  mToneTreble.design(Biquad::Type::HighShelf, kTrebleHz, 0.7, kTrebleRangeDb * bipolar(mTreble.value), fsOs);
  mPowerAmp.presence.design(Biquad::Type::HighShelf, kPresenceHz, 0.7,
                            kPresenceMinDb + (kPresenceMaxDb - kPresenceMinDb) * mPresence.value,
                            mSampleRate * kOs);
}

void AmpProcessor::processChunk(const float* in, float* out, int n)
{
  double* os = mOsBuffer.data();
  mOversampler.upsample(in, os, n);

  const int first = mPhase * kOs;
  constexpr double kSpan = kChunk * kOs;
  for (int i = 0; i < n * kOs; ++i)
  {
    const double frac = (first + i + 1) / kSpan;
    const double gain = mGainLinStart + (mGainLinEnd - mGainLinStart) * frac;
    const double master = mMasterLinStart + (mMasterLinEnd - mMasterLinStart) * frac;

    double x = mPreamp.process(os[i], gain);
    x = voicing::kToneStackMakeup * mToneStack.process(x);
    x = mToneTreble.process(mToneMid.process(mToneBass.process(x)));
    os[i] = mPowerAmp.process(x, master);
  }

  mOversampler.downsample(os, out, n);

  for (int i = 0; i < n; ++i)
  {
    const double direct = out[i];
    const double cab = mCabinet.process(direct);
    const double mix = mCabMix.next();
    const double y = direct + mix * (cab - direct);
    out[i] = static_cast<float>(voicing::kOutputTrim * y * mOutputGain.next());
  }
}

void AmpProcessor::process(const float* in, float* out, int numSamples)
{
  int done = 0;
  while (done < numSamples)
  {
    if (mPhase == 0)
      updateControls();

    const int n = std::min(numSamples - done, kChunk - mPhase);
    // Copy through a local buffer (so `in` and `out` may alias), applying the input trim.
    for (int i = 0; i < n; ++i)
      mBaseBuffer[i] = in[done + i] * mInputGain.next();
    processChunk(mBaseBuffer.data(), out + done, n);

    mPhase = (mPhase + n) % kChunk;
    done += n;
  }
}

} // namespace celestial
