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
// Preamp: four cascaded stages with moderate gain each (like SLO/5150-style preamps) instead of a
// few stages hit very hard. Each stage trims more bass (coupling high-passes) and some treble, so
// the lows stay tight going into saturation and the result is smooth rather than broken/fizzy.
constexpr double kInputHpHz = 100.0;       // tightens the low end before the first stage
constexpr double kBrightHz = 1500.0;     // upper-mid bite into the gain stages (bright cap)
constexpr double kBrightDb = 3.0;
constexpr double kMidPushHz = 1200.0;      // mid-forward character (British voicing)
constexpr double kMidPushDb = 3.0;
constexpr double kStageGain[4] = {2.5, 7.0, 5.0, 3.0};
// Mostly symmetric (odd harmonics: tight, aggressive). Stage 1 used to be strongly asymmetric,
// which under hot input shifted its operating point and sputtered like a blown speaker.
constexpr double kStageBias[4] = {0.08, -0.12, 0.10, 0.30}; // last stage "cold": rasp and edge
constexpr double kCoupleHz[4] = {25.0, 180.0, 100.0, 60.0};  // bass trimmed progressively
constexpr double kMillerHz[4] = {12000.0, 8000.0, 6000.0, 0.0}; // stage 4 uses kFizzHz instead
constexpr double kFizzHz = 6500.0, kFizzQ = 0.6; // 2nd-order low-pass after the last stage
// Gain pot: -34..+24 dB with a taper (dB = min + range * k^taper). Measured (440 Hz sine, cab
// off): 30% THD from about -30 dBFS input at 5 and -57 dBFS at 10; gain 0 stays clean.
// History 2026-11-10: -40..+20 linear felt too light at 5; -34..+40 (k^0.6, 3 stages) far too
// much and muddy; 3 stages with -34..+24 sounded "like a broken radio".
constexpr double kGainMinDb = -34.0, kGainMaxDb = 28.0, kGainTaper = 0.85;
constexpr double kToneStackMakeup = 3.0;

// TEMPORARY A/B voicings (AmpParams::voicing). Gain pot ranges per voicing, chosen so Gain 5 gives
// a similar amount of distortion; output trims measured so all four play at the same loudness.
constexpr double kVoicingGainMinDb[4] = {-34.0, 0.0, -20.0, 2.0};
constexpr double kVoicingGainMaxDb[4] = {28.0, 60.0, 44.0, 64.0};
constexpr double kVoicingTrimDb[4] = {0.0, 2.0, 0.5, 1.5};
constexpr double kFullLowsHz = 40.0;        // B, C: only remove rumble before the clipping
constexpr double kTightHz = 300.0;          // D: 1st-order cut below the hump (pedal-style tight boost)
constexpr double kHumpHz = 720.0, kHumpQ = 0.7, kHumpDb = 6.0;
constexpr double kHardKnee = 4.0;           // B, D: x / (1 + |x|^k)^(1/k), close to a diode pair
constexpr double kStageCGain = 10.0, kStageCBias = 0.2;

// Power amp
constexpr double kMasterMinDb = -36.0, kMasterMaxDb = 6.0;
constexpr double kPresenceHz = 3500.0, kPresenceMinDb = -6.0, kPresenceMaxDb = 10.0;

// Active EQ stacked on the passive tone stack (±dB at the knob extremes, 0 dB at noon), so the
// knobs are clearly audible even after the distortion compresses everything.
constexpr double kBassHz = 120.0, kBassRangeDb = 8.0;
constexpr double kMidHz = 650.0, kMidQ = 0.8, kMidRangeDb = 8.0;
constexpr double kTrebleHz = 2500.0, kTrebleRangeDb = 8.0;
// Low-end "thump" after the distortion (output transformer / speaker interaction): the lows that
// were kept out of the preamp come back here, tight.
constexpr double kDepthHz = 110.0, kDepthQ = 0.9, kDepthDb = 1.0;
constexpr double kPowerBias = 0.08; // nearly symmetric push-pull, a touch of even harmonics
constexpr double kSagAmount = 0.15, kSagAttackMs = 25.0, kSagReleaseMs = 300.0; // gentle: strong fast sag pumped and crackled
constexpr double kTransformerHpHz = 35.0, kTransformerLpHz = 11000.0;

// Cabinet (closed-back 4x12 with British-style speakers, approximated by EQ): low cut with a
// resonance bump, low-mid dip, upper-mid presence peak, cone break-up notch, steep top roll-off.
constexpr double kCabHpHz = 85.0, kCabHpQ = 1.0;
constexpr double kCabResHz = 105.0, kCabResQ = 1.5, kCabResDb = 1.0;
constexpr double kCabScoopHz = 300.0, kCabScoopQ = 0.8, kCabScoopDb = -3.0;
constexpr double kCabPresHz = 2800.0, kCabPresQ = 1.1, kCabPresDb = 6.5;
constexpr double kCabNotchHz = 4200.0, kCabNotchQ = 2.0, kCabNotchDb = -2.0;
constexpr double kCabCoreHz = 1200.0, kCabCoreQ = 1.0, kCabCoreDb = 3.0; // the firm upper-mid "core"
constexpr double kCabLp1Hz = 6000.0, kCabLp1Q = 0.6;
constexpr double kCabLp2Hz = 7000.0, kCabLp2Q = 1.1;

// Overall
constexpr double kOutputTrim = 0.5; // brings the default setting to a sensible level

// Controls
constexpr double kControlSmoothMs = 30.0;
constexpr double kCabFadeMs = 10.0;
} // namespace voicing

double dbToLin(double db) { return std::pow(10.0, db / 20.0); }

// Audio-taper pot: resistance fraction for a knob position (≈10% at the midpoint).
double audioTaper(double x) { return (std::pow(10.0, 2.0 * x) - 1.0) / 99.0; }

double gainKnobToLin(double k, int v = 0)
{
  using namespace voicing;
  if (v <= 0 || v > 3)
    return dbToLin(kGainMinDb + (kGainMaxDb - kGainMinDb) * std::pow(k, kGainTaper));
  return dbToLin(kVoicingGainMinDb[v] + (kVoicingGainMaxDb[v] - kVoicingGainMinDb[v]) * std::pow(k, kGainTaper));
}

// Hard but smooth clipper (diode-pair-like): unit slope at 0, |y| < 1.
double hardClip(double x) { return x / std::pow(1.0 + std::pow(std::fabs(x), voicing::kHardKnee), 1.0 / voicing::kHardKnee); }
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
  fizz.design(Biquad::Type::LowPass, kFizzHz, kFizzQ, 0.0, fs);
  fullLowsHp.setCutoff(kFullLowsHz, fs);
  tightHp.setCutoff(kTightHz, fs);
  couple2nd.setCutoff(kFullLowsHz, fs);
  midHump.design(Biquad::Type::Peak, kHumpHz, kHumpQ, kHumpDb, fs);
  coldStage.setBias(kStageCBias);
  for (int i = 0; i < kStages; ++i)
  {
    shaper[i].setBias(kStageBias[i]);
    couple[i].setCutoff(kCoupleHz[i], fs);
    if (kMillerHz[i] > 0.0)
      miller[i].setCutoff(kMillerHz[i], fs);
  }
}

void AmpProcessor::Preamp::reset()
{
  inputHp.reset();
  bright.reset();
  midPush.reset();
  fizz.reset();
  fullLowsHp.reset();
  tightHp.reset();
  couple2nd.reset();
  midHump.reset();
  for (int i = 0; i < kStages; ++i)
  {
    couple[i].reset();
    miller[i].reset();
  }
}

double AmpProcessor::Preamp::process(double x, double gainLin)
{
  using namespace voicing;
  switch (voicing)
  {
    case 1: // B: one hard clipper, full lows
      x = bright.process(fullLowsHp.highpass(x));
      return fizz.process(hardClip(gainLin * x));
    case 2: // C: two stages, full lows
      x = fullLowsHp.highpass(x);
      x = shaper[0].process(kStageGain[0] * x);
      x = miller[0].lowpass(couple[0].highpass(x));
      x = bright.process(x) * gainLin;
      x = coldStage.process(kStageCGain * midPush.process(x));
      return fizz.process(couple2nd.highpass(x));
    case 3: // D: tight mid-hump boost into one hard clipper
      x = midHump.process(bright.process(tightHp.highpass(x)));
      return fizz.process(hardClip(gainLin * x));
    default:
      return processA(x, gainLin);
  }
}

double AmpProcessor::Preamp::processA(double x, double gainLin)
{
  using namespace voicing;
  x = inputHp.highpass(x);

  // Stage 1: fixed gain, before the gain pot.
  x = shaper[0].process(kStageGain[0] * x);
  x = miller[0].lowpass(couple[0].highpass(x));

  // Gain pot with bright lift.
  x = bright.process(x) * gainLin;

  // Stages 2-3: the main gain; each trims bass before the next.
  x = shaper[1].process(kStageGain[1] * x);
  x = miller[1].lowpass(couple[1].highpass(x));
  x = shaper[2].process(kStageGain[2] * midPush.process(x));
  x = miller[2].lowpass(couple[2].highpass(x));

  // Stage 4, then a 2nd-order low-pass that removes the harshest fizz.
  x = shaper[3].process(kStageGain[3] * x);
  return fizz.process(couple[3].highpass(x));
}

// ---- Power amp -----------------------------------------------------------------------------

void AmpProcessor::PowerAmp::prepare(double fs)
{
  using namespace voicing;
  depth.design(Biquad::Type::Peak, kDepthHz, kDepthQ, kDepthDb, fs);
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
  sections[4].design(T::Peak, kCabNotchHz, kCabNotchQ, kCabNotchDb, fs);
  sections[5].design(T::LowPass, kCabLp1Hz, kCabLp1Q, 0.0, fs);
  sections[6].design(T::LowPass, kCabLp2Hz, kCabLp2Q, 0.0, fs);
  sections[7].design(T::Peak, kCabCoreHz, kCabCoreQ, kCabCoreDb, fs);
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
  mActiveVoicing = std::clamp(mParams.voicing, 0, kNumVoicings - 1);
  mPreamp.voicing = mActiveVoicing;
  mGainLinEnd = float(gainKnobToLin(mGain.value, mActiveVoicing));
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
  mGainLinEnd = float(gainKnobToLin(mGain.value, mActiveVoicing));
  // Temporary A/B switch: change the preamp architecture with a clean state and no gain ramp.
  const int v = std::clamp(mParams.voicing, 0, kNumVoicings - 1);
  if (v != mActiveVoicing)
  {
    mActiveVoicing = v;
    mPreamp.voicing = v;
    mPreamp.reset();
    mGainLinEnd = float(gainKnobToLin(mGain.value, v));
    mGainLinStart = mGainLinEnd;
  }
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
  const double trim = voicing::kOutputTrim * dbToLin(voicing::kVoicingTrimDb[mActiveVoicing]);

  for (int i = 0; i < n; ++i)
  {
    const double direct = out[i];
    const double cab = mCabinet.process(direct);
    const double mix = mCabMix.next();
    const double y = direct + mix * (cab - direct);
    out[i] = static_cast<float>(trim * y * mOutputGain.next());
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
