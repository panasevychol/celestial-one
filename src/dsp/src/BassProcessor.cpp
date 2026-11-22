#include "celestial/BassProcessor.h"

#include <algorithm>
#include <cmath>

namespace celestial {

namespace {

// ---------------------------------------------------------------------------------------------
// Voicing. All the "sound" constants of the bass amp live here.
// Input level assumption: a bass DI peaks around 0.3..0.7 when played normally.
// Range wanted (docs/PROJECT.md §3b): clean at Gain 0, gritty "clank" around noon, a fully
// overdriven, mid-heavy roar at 10 with Master up.
// Character (user's reference, 2026-11-22): a classic American all-tube bass head into an 8x10:
// deep but round lows, thick low-mid "growl" around 400-500 Hz, a smooth top, and a power section
// that compresses and saturates warmly when Master is up.
// ---------------------------------------------------------------------------------------------
namespace voicing {
constexpr double kInputHpHz = 25.0; // sub-sonic rumble only: a bass amp keeps its lows

// Preamp: stage 1 has little gain so Gain 0 stays clean on hard hits; the gain pot follows it.
constexpr double kStageGain[3] = {1.0, 8.0, 4.0};
constexpr double kStageBias[3] = {0.05, -0.10, 0.10}; // last stage a bit "cold": grind, even harmonics (0.25 gave 4% H2 even at Gain 0)
// Stage 2 coupling: 180 Hz keeps the DI's big 63-250 Hz energy out of the distortion (it crushed the
// highs and boomed, 2026-11-22); rises further with Blend, see kBlendCoupleHz.
constexpr double kCoupleHz[3] = {10.0, 180.0, 15.0};
constexpr double kMillerHz[3] = {14000.0, 9000.0, 0.0};
constexpr double kFizzHz = 7000.0, kFizzQ = 0.6;      // after the last stage
// "Clank" after the distortion (a heavily saturated stage sets its own top, so treble fed into it
// hardly shows; added afterwards it does). 2.3 kHz rather than 3 kHz: 3 kHz "cut the ear".
constexpr double kClankHz = 2300.0, kClankQ = 1.1, kClankDb = 8.0;
// Into the gain stages: upper-mid bite and a mid push, so the distortion grinds in the mids. Real
// bass DIs are dark (the user's: 2 kHz -14 dB, 4 kHz -36 dB rel. 1 kHz), hence the big shelf.
constexpr double kBrightHz = 1500.0, kBrightDb = 9.0;
constexpr double kMidPushHz = 800.0, kMidPushDb = 3.0;

// The amp's own gain pot (between stages 1 and 2): dB = min + range * k^taper. Since the drive
// pedal (2026-11-22) it is fixed at kAmpGainKnob, nearly clean; the GAIN knob drives the pedal.
constexpr double kGainMinDb = -28.0, kGainMaxDb = 24.0, kGainTaper = 1.3;
constexpr double kAmpGainKnob = 0.15;

// Drive pedal in front of the amp. The user's live sound: a clean bass amp with a drive pedal at
// low gain in front ("the growl without losing the notes"). Driving the amp itself ate the notes:
// at high gain the level hardly changed between notes (1.2 dB p90-p10 vs 8-9 dB in the DI). Picked
// from renders on the user's DI ("drive-metal-54"): lows cut steeply before the clipper (250 Hz,
// 4th order), +8 dB at 1 kHz and +4 dB above 2.5 kHz into it, a hard symmetric clipper, 6 kHz
// low-pass, -6 dB at 700 Hz, the dry lows below 150 Hz added back at x2.5.
constexpr double kPedHpHz = 250.0;
constexpr double kPedMidHz = 1000.0, kPedMidQ = 0.7, kPedMidDb = 8.0;
constexpr double kPedBrightHz = 2500.0, kPedBrightDb = 4.0;
constexpr double kPedLpHz = 6000.0;
constexpr double kPedScoopHz = 700.0, kPedScoopQ = 0.8, kPedScoopDb = -6.0;
constexpr double kPedLevelDb = -3.0;
constexpr double kPedLowKeepHz = 150.0, kPedLowKeep = 2.5;
// GAIN knob: pedal drive in dB, linear in the knob (9.1 on the dial = 54 dB, the picked render);
// the pedal fades in over the first quarter of the knob, so 0 is the clean amp. The fade works per
// band of a Linkwitz-Riley split at kPedHpHz (the pedal's input high-pass is its high half), so the
// clean and pedal signals stay phase-coherent: a plain dry/wet crossfade notched 250 Hz by 12 dB.
// The clean (bypassed) sound gets kPedCleanDb of make-up after the power amp (before it, it drove
// the amp's first stage into 3% THD), so Gain 0 is not far quieter.
constexpr double kPedDriveMinDb = 12.0, kPedDriveMaxDb = 58.0;
constexpr double kPedMixFullAt = 0.25;
constexpr double kPedCleanDb = 6.0;
// BOOST off: the pedal is bypassed and GAIN is the amp's own gain pot (the tube preamp drives).
// The switch crossfades the two modes over kControlSmoothMs. Make-up of the amp mode after the
// power amp, over GAIN (0, 2.5, 5, 7.5, 10 on the dial): keeps it near -18 dBFS RMS on the user's DI
// from noon up and lets the clean end sit a little lower (-22), like the pedal mode.
constexpr double kAmpModeLevelDb[5] = {13.0, 7.4, 3.0, -0.6, -0.3};

// BLEND: a Linkwitz-Riley (4th-order) crossover at kCrossoverHz. Above it the sound is always the
// distorted preamp; below it Blend crossfades from the distorted lows (0: raw, everything
// distorted) to a clean, low-passed copy of the input (10: solid clean fundamental under the grind,
// no woolly intermodulated lows). Both low bands go through the same low-pass, so the crossfade
// stays phase-coherent: an earlier design (rising high-passes on the distorted path plus a clean
// low-pass, crossfaded) cancelled the fundamental in mid positions (41 Hz up to 30 dB below H3).
// The clean copy has the preamp's small-signal gain, capped at kCleanMaxGain, so at clean settings
// Blend barely changes the level, and at high gain the clean lows sit just under the saturated ones.
// Blend also tightens what goes into the distortion: stage-2 coupling from kCoupleHz[1] up to
// kBlendCoupleHz (less low-end intermodulation in the mids).
constexpr double kCrossoverHz = 150.0;
constexpr double kCleanMaxGain = 3.0;
constexpr double kBlendCoupleHz = 280.0;
constexpr double kSmallSignalGain = 1.0 * 8.0 * 4.0; // stage gains (times the gain pot)

// Active EQ, ±dB at the knob ends, flat at noon.
// Positions like the reference's: bass deep (60 Hz shelf), mid in the "growl" region, treble high.
constexpr double kBassHz = 60.0, kBassRangeDb = 15.0;
constexpr double kMidHz = 450.0, kMidQ = 0.7, kMidRangeDb = 12.0;
constexpr double kTrebleHz = 2500.0, kTrebleRangeDb = 12.0;

// Power amp
// Master: noon -7 dB (warm, a little compression), cranked +10 dB (the power section saturates).
constexpr double kMasterMinDb = -24.0, kMasterMaxDb = 10.0;
constexpr double kPowerBias = 0.12; // a touch more even harmonics: warmer
constexpr double kDepthHz = 60.0, kDepthQ = 0.7, kDepthDb = 4.0; // round low-end "thump" (was 70 Hz, Q 0.9, +2 dB: lean)
constexpr double kSagAmount = 0.5, kSagAttackMs = 25.0, kSagReleaseMs = 300.0; // was 0.4
constexpr double kTransformerHpHz = 25.0, kTransformerLpHz = 10000.0;

constexpr double kOutputTrim = 0.47; // Default ≈ -18 dBFS RMS on the user's real bass DI (2026-11-22)

constexpr double kControlSmoothMs = 30.0;
constexpr double kCabFadeMs = 10.0;
} // namespace voicing

double dbToLin(double db) { return std::pow(10.0, db / 20.0); }

double gainKnobToLin(double k)
{
  using namespace voicing;
  return dbToLin(kGainMinDb + (kGainMaxDb - kGainMinDb) * std::pow(k, kGainTaper));
}
double masterKnobToLin(double k) { return dbToLin(voicing::kMasterMinDb + (voicing::kMasterMaxDb - voicing::kMasterMinDb) * k); }

// Clean path level: the preamp's small-signal gain at this Gain setting, capped.
double pedalDriveFor(double knob)
{
  using namespace voicing;
  return dbToLin(kPedDriveMinDb + (kPedDriveMaxDb - kPedDriveMinDb) * knob);
}

double pedalMixFor(double knob)
{
  const double t = std::clamp(knob / voicing::kPedMixFullAt, 0.0, 1.0);
  return t * t * (3.0 - 2.0 * t);
}

// Diode-like clipper: x / (1 + |x|^4)^(1/4). Unity gain for small signals, hard-ish knee at 1.
double pedalClip(double x)
{
  const double x2 = x * x;
  return x / std::sqrt(std::sqrt(1.0 + x2 * x2));
}

double cleanGainFor(double gainLin) { return std::min(voicing::kSmallSignalGain * gainLin, voicing::kCleanMaxGain); }

float clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }

} // namespace

// ---- Preamp --------------------------------------------------------------------------------

void BassProcessor::Preamp::prepare(double fs)
{
  using namespace voicing;
  inputHp.setCutoff(kInputHpHz, fs);
  bright.design(Biquad::Type::HighShelf, kBrightHz, 0.7, kBrightDb, fs);
  midPush.design(Biquad::Type::Peak, kMidPushHz, 0.8, kMidPushDb, fs);
  fizz.design(Biquad::Type::LowPass, kFizzHz, kFizzQ, 0.0, fs);
  clank.design(Biquad::Type::Peak, kClankHz, kClankQ, kClankDb, fs);
  for (int i = 0; i < kStages; ++i)
  {
    shaper[i].setBias(kStageBias[i]);
    couple[i].setCutoff(kCoupleHz[i], fs);
    if (kMillerHz[i] > 0.0)
      miller[i].setCutoff(kMillerHz[i], fs);
  }
  for (int k = 0; k < 2; ++k)
  {
    xHighD[k].design(Biquad::Type::HighPass, kCrossoverHz, 0.70710678, 0.0, fs);
    xLowD[k].design(Biquad::Type::LowPass, kCrossoverHz, 0.70710678, 0.0, fs);
    xLowClean[k].design(Biquad::Type::LowPass, kCrossoverHz, 0.70710678, 0.0, fs);
  }
  setBlend(0.5, fs);
}

void BassProcessor::Preamp::setBlend(double blend, double fs)
{
  using namespace voicing;
  couple[1].setCutoff(kCoupleHz[1] + (kBlendCoupleHz - kCoupleHz[1]) * blend, fs);
}

void BassProcessor::Preamp::reset()
{
  inputHp.reset();
  bright.reset();
  midPush.reset();
  fizz.reset();
  clank.reset();
  for (Biquad* b : {&xHighD[0], &xHighD[1], &xLowD[0], &xLowD[1], &xLowClean[0], &xLowClean[1]})
    b->reset();
  for (int i = 0; i < kStages; ++i)
  {
    couple[i].reset();
    miller[i].reset();
  }
}

double BassProcessor::Preamp::process(double x, double gainLin, double blend, double cleanGain)
{
  using namespace voicing;
  x = inputHp.highpass(x);
  const double clean = xLowClean[1].process(xLowClean[0].process(x)) * cleanGain;

  x = shaper[0].process(kStageGain[0] * x);
  x = miller[0].lowpass(couple[0].highpass(x));

  x = bright.process(x) * gainLin;
  x = shaper[1].process(kStageGain[1] * x);
  x = miller[1].lowpass(couple[1].highpass(x));

  x = shaper[2].process(kStageGain[2] * midPush.process(x));
  x = clank.process(fizz.process(couple[2].highpass(x)));

  const double high = xHighD[1].process(xHighD[0].process(x));
  const double low = xLowD[1].process(xLowD[0].process(x));
  // LR4 high + low sum to an all-pass of the input; the low band is crossfaded.
  return high + (1.0 - blend) * low + blend * clean;
}

// ---- Pedal ----------------------------------------------------------------------------------

void BassProcessor::Pedal::prepare(double fs)
{
  using namespace voicing;
  for (Biquad* b : {&hp1, &hp2})
    b->design(Biquad::Type::HighPass, kPedHpHz, 0.70710678, 0.0, fs);
  mid.design(Biquad::Type::Peak, kPedMidHz, kPedMidQ, kPedMidDb, fs);
  bright.design(Biquad::Type::HighShelf, kPedBrightHz, 0.7, kPedBrightDb, fs);
  for (Biquad* b : {&lp1, &lp2})
    b->design(Biquad::Type::LowPass, kPedLpHz, 0.70710678, 0.0, fs);
  scoop.design(Biquad::Type::Peak, kPedScoopHz, kPedScoopQ, kPedScoopDb, fs);
  for (Biquad* b : {&low1, &low2})
    b->design(Biquad::Type::LowPass, kPedLowKeepHz, 0.70710678, 0.0, fs);
  for (Biquad* b : {&dryLow1, &dryLow2})
    b->design(Biquad::Type::LowPass, kPedHpHz, 0.70710678, 0.0, fs);
}

void BassProcessor::Pedal::reset()
{
  for (Biquad* b : {&hp1, &hp2, &mid, &bright, &lp1, &lp2, &scoop, &low1, &low2, &dryLow1, &dryLow2})
    b->reset();
}

double BassProcessor::Pedal::process(double dry, double driveLin, double mix)
{
  using namespace voicing;
  static const double kLevel = std::pow(10.0, kPedLevelDb / 20.0);
  const double high = hp2.process(hp1.process(dry));          // LR4 high half
  const double low = dryLow2.process(dryLow1.process(dry));   // LR4 low half
  double v = bright.process(mid.process(high)) * driveLin;
  v = scoop.process(lp2.process(lp1.process(pedalClip(v)))) * kLevel;
  const double wet = v + kPedLowKeep * low2.process(low1.process(dry));
  const double clean = high + low;
  return clean + mix * (wet - clean);
}

// ---- Power amp -----------------------------------------------------------------------------

void BassProcessor::PowerAmp::prepare(double fs)
{
  using namespace voicing;
  depth.design(Biquad::Type::Peak, kDepthHz, kDepthQ, kDepthDb, fs);
  shaper.setBias(kPowerBias);
  sagEnv.prepare(fs, kSagAttackMs, kSagReleaseMs);
  dcBlock.setCutoff(10.0, fs);
  transformerHp.setCutoff(kTransformerHpHz, fs);
  transformerLp.setCutoff(kTransformerLpHz, fs);
}

void BassProcessor::PowerAmp::reset()
{
  depth.reset();
  sagEnv.reset();
  sag = 0.0;
  dcBlock.reset();
  transformerHp.reset();
  transformerLp.reset();
}

double BassProcessor::PowerAmp::process(double x, double masterLin)
{
  using namespace voicing;
  x = depth.process(x * masterLin);
  const double supply = 1.0 / (1.0 + kSagAmount * sag);
  double y = supply * shaper.process(x / supply);
  sag = sagEnv.process(y);
  y = dcBlock.highpass(y);
  return transformerLp.lowpass(transformerHp.highpass(y));
}

// ---- BassProcessor -------------------------------------------------------------------------

void BassProcessor::prepare(double sampleRate)
{
  mSampleRate = sampleRate;
  const double osRate = sampleRate * kOs;
  mPedal.prepare(osRate);
  mPreamp.prepare(osRate);
  mPowerAmp.prepare(osRate);
  mCabinet.prepare(designCabinetIr(sampleRate, 2.5, 7, kBassCabinet));

  const double chunkRate = sampleRate / kChunk;
  for (ControlSmoother* s : {&mGain, &mBass, &mMid, &mTreble, &mBlend, &mMaster, &mBoost})
    s->prepare(chunkRate, voicing::kControlSmoothMs);

  mInputGain.prepare(sampleRate);
  mOutputGain.prepare(sampleRate);
  mCabMix.prepare(sampleRate, float(voicing::kCabFadeMs));
  reset();
}

void BassProcessor::reset()
{
  mOversampler.reset();
  mPedal.reset();
  mPreamp.reset();
  mToneBass.reset();
  mToneMid.reset();
  mToneTreble.reset();
  mPowerAmp.reset();
  mCabinet.reset();

  mGain.value = clamp01(mParams.gain);
  mBass.value = clamp01(mParams.bass);
  mMid.value = clamp01(mParams.mid);
  mTreble.value = clamp01(mParams.treble);
  mBlend.value = clamp01(mParams.presence);
  mMaster.value = clamp01(mParams.master);
  mBoost.value = (mParams.boost < 0 ? kBoostDefault : mParams.boost != 0) ? 1.f : 0.f;
  updateModeTargets();
  mDriveStart = mDriveEnd;
  mMixStart = mMixEnd;
  mAmpGainStart = mAmpGainEnd;
  mLevelStart = mLevelEnd;
  mMasterLinEnd = float(masterKnobToLin(mMaster.value));
  mPhase = 0;

  setParams(mParams);
  mInputGain.snapToTarget();
  mOutputGain.snapToTarget();
  mCabMix.snapToTarget();
}

void BassProcessor::setParams(const AmpParams& params)
{
  mParams = params;
  mInputGain.setTarget(dbToGain(std::clamp(params.inputDb, kMinInputDb, kMaxInputDb)));
  mOutputGain.setTarget(dbToGain(std::clamp(params.outputDb, kMinOutputDb, kMaxOutputDb)));
  mCabMix.setTarget(params.cabEnabled ? 1.0f : 0.0f);
}

void BassProcessor::updateControls()
{
  using namespace voicing;
  mGain.step(clamp01(mParams.gain));
  mBass.step(clamp01(mParams.bass));
  mMid.step(clamp01(mParams.mid));
  mTreble.step(clamp01(mParams.treble));
  mBlend.step(clamp01(mParams.presence)); // Blend
  mMaster.step(clamp01(mParams.master));

  mBoost.step((mParams.boost < 0 ? kBoostDefault : mParams.boost != 0) ? 1.f : 0.f);
  mDriveStart = mDriveEnd;
  mMixStart = mMixEnd;
  mAmpGainStart = mAmpGainEnd;
  mLevelStart = mLevelEnd;
  updateModeTargets();
  mMasterLinStart = mMasterLinEnd;
  mMasterLinEnd = float(masterKnobToLin(mMaster.value));

  const double fsOs = mSampleRate * kOs;
  mBlendPos = mBlend.value;
  mCleanGain = float(cleanGainFor(mAmpGainEnd));
  mPreamp.setBlend(mBlendPos, fsOs);

  auto bipolar = [](double pos) { return 2.0 * (pos - 0.5); };
  mToneBass.design(Biquad::Type::LowShelf, kBassHz, 0.7, kBassRangeDb * bipolar(mBass.value), fsOs);
  mToneMid.design(Biquad::Type::Peak, kMidHz, kMidQ, kMidRangeDb * bipolar(mMid.value), fsOs);
  mToneTreble.design(Biquad::Type::HighShelf, kTrebleHz, 0.7, kTrebleRangeDb * bipolar(mTreble.value), fsOs);
}

// Per-chunk targets of the mode-dependent values, from GAIN and the smoothed BOOST switch.
void BassProcessor::updateModeTargets()
{
  using namespace voicing;
  static const double cleanMakeup = dbToLin(kPedCleanDb);
  const double b = mBoost.value, k = mGain.value;
  const double pedalMix = pedalMixFor(k);
  mDriveEnd = float(pedalDriveFor(k));
  mMixEnd = float(b * pedalMix);
  mAmpGainEnd = float(gainKnobToLin(kAmpGainKnob) * b + gainKnobToLin(k) * (1.0 - b));
  const double pos = std::clamp(k, 0.0, 1.0) * 4.0;
  const int i = std::min(int(pos), 3);
  const double ampModeLevel = dbToLin(kAmpModeLevelDb[i] + (kAmpModeLevelDb[i + 1] - kAmpModeLevelDb[i]) * (pos - i));
  mLevelEnd = float((cleanMakeup + (1.0 - cleanMakeup) * pedalMix) * b + ampModeLevel * (1.0 - b));
}

void BassProcessor::processChunk(const float* in, float* out, int n)
{
  double* os = mOsBuffer.data();
  mOversampler.upsample(in, os, n);

  const int first = mPhase * kOs;
  constexpr double kSpan = kChunk * kOs;
  const double blend = mBlendPos, cleanGain = mCleanGain;
  for (int i = 0; i < n * kOs; ++i)
  {
    const double frac = (first + i + 1) / kSpan;
    const double drive = mDriveStart + (mDriveEnd - mDriveStart) * frac;
    const double mix = mMixStart + (mMixEnd - mMixStart) * frac;
    const double ampGain = mAmpGainStart + (mAmpGainEnd - mAmpGainStart) * frac;
    const double level = mLevelStart + (mLevelEnd - mLevelStart) * frac;
    const double master = mMasterLinStart + (mMasterLinEnd - mMasterLinStart) * frac;

    double x = mPedal.process(os[i], drive, mix);
    x = mPreamp.process(x, ampGain, blend, cleanGain);
    x = mToneTreble.process(mToneMid.process(mToneBass.process(x)));
    os[i] = mPowerAmp.process(x, master) * level;
  }

  mOversampler.downsample(os, out, n);

  for (int i = 0; i < n; ++i)
  {
    const double direct = out[i];
    const double cab = mCabinet.process(static_cast<float>(direct));
    const double mix = mCabMix.next();
    out[i] = static_cast<float>(voicing::kOutputTrim * (direct + mix * (cab - direct)) * mOutputGain.next());
  }
}

void BassProcessor::process(const float* in, float* out, int numSamples)
{
  int done = 0;
  while (done < numSamples)
  {
    if (mPhase == 0)
      updateControls();
    const int n = std::min(numSamples - done, kChunk - mPhase);
    for (int i = 0; i < n; ++i)
      mBaseBuffer[size_t(i)] = in[done + i] * mInputGain.next();
    processChunk(mBaseBuffer.data(), out + done, n);
    mPhase = (mPhase + n) % kChunk;
    done += n;
  }
}

} // namespace celestial
