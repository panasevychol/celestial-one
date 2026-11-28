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
// Stage 1 gain 2.5 -> 1.25 and the built-in boost +9 -> +3 dB (2026-11-24): with a hot humbucker
// Gain 0 was a light overdrive, not clean (3% THD from -24 dBFS input; now from -9). The gain pot
// takes the difference, so the cascade's character is unchanged (see kGainMinDb).
// Stages 3-4: 5 / 3 -> 2 / 6 with a hard knee on stage 4 (2026-11-24/25). The user picked a render with
// fewer, harder stages for more growl and rasp on open chords (the soft cascade compressed and
// smoothed everything, "flat"); at 2 / 1.5 it played "too light" (10% THD came ~15 dB later), so
// stage 4 now drives its hard knee harder: the THD map matches the old soft cascade within ~1 dB,
// with the light stage 3 and the hard final clip kept.
constexpr double kStageGain[4] = {1.25, 7.0, 2.0, 6.0};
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
// Taper chosen so the knob at noon gives +6.2 dB, the chosen default voicing (cleaner at 0: the
// built-in boost adds 9 dB).
// 2026-11-24: the 12 dB taken from stage 1 and the boost (see kStageGain) are back on the pot, so
// from about 2 on the dial the cascade gets what it did before (within ~1 dB), while Gain 0 stays
// clean: -50..+40.1 dB, k^0.39. (A 6 dB overall cut for hot humbuckers was tried the same day and
// reverted: the humbucker had clipped in the audio interface; the Input knob and the interface
// gain are for matching pickups, like on a real amp.)
// Taper 0.39 -> 0.552 (2026-11-24, "for articulate distortion I turn it down to 3.5-4, even on the
// Tele"): noon now gives what 3.75 gave, the ends are unchanged; presets converted (k' = k^0.7065).
// Max 40.1 -> 37.1 dB (2026-11-25, "a touch too much gain"): -2 dB at noon, -3 dB at 10, the clean
// bottom of the knob unchanged.
constexpr double kGainMinDb = -50.0, kGainMaxDb = 37.1, kGainTaper = 0.552;

// Knob centres: the internal position each knob has at noon (0..1). The ends stay 0 and 1; the two
// halves of the scale are linear. Noon on every knob = the voicing picked by ear on 2026-11-21
// (it was Mid 6.5, Treble 4.5, Presence 4, Master 6.5 on the old, uncentred scales).
constexpr double kMidCentre = 0.65, kTrebleCentre = 0.45, kMasterCentre = 0.65; // presence: see kPresenceNoonDb
constexpr double kToneStackMakeup = 3.0;

// Power amp
constexpr double kMasterMinDb = -36.0, kMasterMaxDb = 6.0;
// Presence: a shelf AFTER the power-amp saturation (before, the saturation squashed it) at 2.8 kHz,
// where it is audible through the cab. -10 dB at 0, +12 dB at 10, unchanged +0.4 dB at noon.
constexpr double kPresenceHz = 2800.0, kPresenceMinDb = -10.0, kPresenceNoonDb = 0.4, kPresenceMaxDb = 12.0;

// Active EQ stacked on the passive tone stack (±dB at the knob extremes, 0 dB at noon), so the
// knobs are clearly audible even after the distortion compresses everything.
// Bass: a peak at 250 Hz, Q 0.8 (2026-11-25), and the passive stack's bass pot fixed at noon. The knob
// used to move the stack's bass too, which swung 63 Hz by up to 24 dB, a range a guitar through a 4x12
// hardly has ("the bass knob still does something too low to hear"; a 180 Hz peak on 2026-11-24 was
// not enough). Knob 10 minus 0 on the Tele DI at noon gain: 63 Hz +2, 125 +8, 250 +12, 500 +6 dB.
constexpr double kBassHz = 250.0, kBassRangeDb = 11.0;
constexpr double kMidHz = 650.0, kMidQ = 0.8, kMidRangeDb = 10.0;
constexpr double kTrebleHz = 2000.0, kTrebleRangeDb = 12.0; // widened 2026-11-21: "knobs barely audible"
// Low-end "thump" after the distortion (output transformer / speaker interaction): the lows that
// were kept out of the preamp come back here, tight.
constexpr double kDepthHz = 110.0, kDepthQ = 0.9, kDepthDb = 1.0;
constexpr double kPowerBias = 0.08; // nearly symmetric push-pull, a touch of even harmonics
// Sag: noticeable "bloom" (picked by ear, 2026-11-21); a much stronger, faster sag (0.6 / 8 ms) pumped and crackled.
constexpr double kSagAmount = 0.35, kSagAttackMs = 30.0, kSagReleaseMs = 350.0;
constexpr double kTransformerHpHz = 35.0, kTransformerLpHz = 11000.0;

// Built-in boost in front of the preamp: keeps half the lows, cuts the rest below 400 Hz, +6 dB
// hump at 600 Hz, gentle top cut, +3 dB overall (+9 until 2026-11-24, see kStageGain). "Juicy"
// rather than "dry": chosen by ear.
constexpr double kBoostLowCutHz = 400.0, kBoostLowKeep = 0.5;
constexpr double kBoostHumpHz = 600.0, kBoostHumpQ = 0.5, kBoostHumpDb = 6.0;
constexpr double kBoostHighCutHz = 6000.0, kBoostDb = 3.0;


// BOOST pedal (picked by the user from renders on the guitar DI, 2026-11-22, "tight-drive-15": a
// metal-style pedal at low drive): lows cut steeply before the clipper (200 Hz, 4th order; 250
// until 2026-11-24, "a touch more lows": +3 dB at 125 Hz), +6 dB
// at 1 kHz, 15 dB of drive into a hard symmetric clipper, 6 kHz low-pass, -4 dB at 700 Hz, unity
// level. With BOOST on it replaces the built-in boost. Level is within 0.5 dB of BOOST off at
// High Gain, so no make-up.
constexpr double kPedHpHz = 200.0, kPedMidHz = 1000.0, kPedMidQ = 0.7, kPedMidDb = 6.0;
constexpr double kPedDriveDb = 15.0, kPedLpHz = 6000.0;
constexpr double kPedScoopHz = 700.0, kPedScoopQ = 0.8, kPedScoopDb = -4.0;

// Clean make-up: at the bottom of the Gain knob the amp is clean and its level follows the pot, so
// Gain 0 was ~27 dB below noon after the 2026-11-24 gain change. A make-up by pot gain (dB -> dB,
// linear in between) keeps Gain 0 about 9 dB below noon and the low end of the knob ~4 dB below it
// on the user's Tele DI (re-derived for stages 3-4 at 2 / 6, 2026-11-25). Deliberately partial: the
// make-up is fixed per knob position, so with a hotter input the clean end gets louder, and a full
// match made a hot humbucker's low-gain sound louder than its high gain (and a fast gain sweep bump).
constexpr double kCleanMakeup[][2] = {{-50.0, 19.2}, {-38.2, 11.8}, {-32.8, 7.8}, {-24.7, 2.0}, {-13.0, 0.0}};

// Overall
constexpr double kOutputTrim = 0.269; // brings the default setting to a sensible level

// Controls
constexpr double kControlSmoothMs = 30.0;
constexpr double kCabFadeMs = 10.0;
} // namespace voicing

double dbToLin(double db) { return std::pow(10.0, db / 20.0); }

// Audio-taper pot: resistance fraction for a knob position (≈10% at the midpoint).
double audioTaper(double x) { return (std::pow(10.0, 2.0 * x) - 1.0) / 99.0; }

// Hard-knee clipper around a bias point, with the bias's DC removed (unity slope near zero input
// only when bias = 0; stage 4 is the last, so its gain is set by kStageGain[3]).
double hardKnee(double u, double bias)
{
  const double v = u + bias, v2 = v * v;
  const double offset = bias / std::sqrt(std::sqrt(1.0 + bias * bias * bias * bias));
  return v / std::sqrt(std::sqrt(1.0 + v2 * v2)) - offset;
}

double gainKnobToLin(double k)
{
  return dbToLin(voicing::kGainMinDb + (voicing::kGainMaxDb - voicing::kGainMinDb) * std::pow(k, voicing::kGainTaper));
}
double cleanMakeupLin(double k)
{
  using namespace voicing;
  const double potDb = kGainMinDb + (kGainMaxDb - kGainMinDb) * std::pow(k, kGainTaper);
  constexpr int n = int(sizeof(kCleanMakeup) / sizeof(kCleanMakeup[0]));
  if (potDb >= kCleanMakeup[n - 1][0])
    return 1.0;
  for (int i = 1; i < n; ++i)
    if (potDb <= kCleanMakeup[i][0])
    {
      const double t = (potDb - kCleanMakeup[i - 1][0]) / (kCleanMakeup[i][0] - kCleanMakeup[i - 1][0]);
      return dbToLin(kCleanMakeup[i - 1][1] + t * (kCleanMakeup[i][1] - kCleanMakeup[i - 1][1]));
    }
  return dbToLin(kCleanMakeup[0][1]);
}

double masterKnobToLin(double k) { return dbToLin(voicing::kMasterMinDb + (voicing::kMasterMaxDb - voicing::kMasterMinDb) * k); }

float clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }

// Knob position -> internal position, with `centre` at noon (piecewise linear, ends unchanged).
double centred(double knob, double centre)
{
  return knob <= 0.5 ? 2.0 * knob * centre : centre + (knob - 0.5) * 2.0 * (1.0 - centre);
}

} // namespace

// ---- Preamp --------------------------------------------------------------------------------

void AmpProcessor::Preamp::prepare(double fs)
{
  using namespace voicing;
  inputHp.setCutoff(kInputHpHz, fs);
  bright.design(Biquad::Type::HighShelf, kBrightHz, 0.7, kBrightDb, fs);
  midPush.design(Biquad::Type::Peak, kMidPushHz, 0.8, kMidPushDb, fs);
  fizz.design(Biquad::Type::LowPass, kFizzHz, kFizzQ, 0.0, fs);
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
  for (int i = 0; i < kStages; ++i)
  {
    couple[i].reset();
    miller[i].reset();
  }
}

double AmpProcessor::Preamp::process(double x, double gainLin)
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

  // Stage 4: a harder knee than the triode shaper, x / (1 + x^4)^(1/4) around the stage's bias, then a
  // 2nd-order low-pass that removes the harshest fizz.
  x = hardKnee(kStageGain[3] * x, kStageBias[3]);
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
  x = depth.process(x * masterLin);

  // Sag: a loud recent signal lowers the "supply", which lowers headroom and compresses.
  const double supply = 1.0 / (1.0 + kSagAmount * sag);
  double y = supply * shaper.process(x / supply);
  sag = sagEnv.process(y);

  y = presence.process(dcBlock.highpass(y));
  return transformerLp.lowpass(transformerHp.highpass(y));
}

// ---- Boost -----------------------------------------------------------------------------

void AmpProcessor::PreBoost::prepare(double fs)
{
  using namespace voicing;
  lowCut.setCutoff(kBoostLowCutHz, fs);
  highCut.setCutoff(kBoostHighCutHz, fs);
  hump.design(Biquad::Type::Peak, kBoostHumpHz, kBoostHumpQ, kBoostHumpDb, fs);
  gain = dbToLin(kBoostDb);
}

void AmpProcessor::PreBoost::reset()
{
  lowCut.reset();
  highCut.reset();
  hump.reset();
}

double AmpProcessor::PreBoost::process(double x)
{
  using namespace voicing;
  const double tight = kBoostLowKeep * x + (1.0 - kBoostLowKeep) * lowCut.highpass(x);
  return gain * highCut.lowpass(hump.process(tight));
}

// ---- BOOST pedal ---------------------------------------------------------------------------

void AmpProcessor::Pedal::prepare(double fs)
{
  using namespace voicing;
  for (Biquad* b : {&hp1, &hp2})
    b->design(Biquad::Type::HighPass, kPedHpHz, 0.70710678, 0.0, fs);
  mid.design(Biquad::Type::Peak, kPedMidHz, kPedMidQ, kPedMidDb, fs);
  for (Biquad* b : {&lp1, &lp2})
    b->design(Biquad::Type::LowPass, kPedLpHz, 0.70710678, 0.0, fs);
  scoop.design(Biquad::Type::Peak, kPedScoopHz, kPedScoopQ, kPedScoopDb, fs);
}

void AmpProcessor::Pedal::reset()
{
  for (Biquad* b : {&hp1, &hp2, &mid, &lp1, &lp2, &scoop})
    b->reset();
}

double AmpProcessor::Pedal::process(double x)
{
  static const double kDrive = dbToLin(voicing::kPedDriveDb);
  double v = mid.process(hp2.process(hp1.process(x))) * kDrive;
  const double v2 = v * v;
  v = v / std::sqrt(std::sqrt(1.0 + v2 * v2)); // x / (1 + x^4)^(1/4): hard-ish symmetric clip
  return scoop.process(lp2.process(lp1.process(v)));
}

// ---- AmpProcessor --------------------------------------------------------------------------

void AmpProcessor::prepare(double sampleRate)
{
  mSampleRate = sampleRate;
  const double osRate = sampleRate * kOs;

  mPreamp.prepare(osRate);
  mToneStack.prepare(osRate);
  mPowerAmp.prepare(osRate);
  mBoost.prepare(sampleRate);
  mPedal.prepare(osRate);
  mCabinet.prepare(designCabinetIr(sampleRate));

  const double chunkRate = sampleRate / kChunk;
  for (ControlSmoother* s : {&mGain, &mBass, &mMid, &mTreble, &mPresence, &mMaster, &mBoostSwitch})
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
  mBoost.reset();
  mPedal.reset();
  mOversamplerRaw.reset();

  // Jump straight to the current settings: no fade-in from stale values.
  mGain.value = clamp01(mParams.gain);
  mBass.value = clamp01(mParams.bass);
  mMid.value = clamp01(mParams.mid);
  mTreble.value = clamp01(mParams.treble);
  mPresence.value = clamp01(mParams.presence);
  mMaster.value = clamp01(mParams.master);
  mBoostSwitch.value = (mParams.boost < 0 ? kBoostDefault : mParams.boost != 0) ? 1.f : 0.f;
  mBoostEnd = mBoostSwitch.value;
  mGainLinEnd = float(gainKnobToLin(mGain.value));
  mMakeupEnd = float(cleanMakeupLin(mGain.value));
  mMasterLinEnd = float(masterKnobToLin(centred(mMaster.value, voicing::kMasterCentre)));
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
  mBoostStart = mBoostEnd;
  mBoostEnd = mBoostSwitch.step((mParams.boost < 0 ? kBoostDefault : mParams.boost != 0) ? 1.f : 0.f);

  // Gain and master are ramped per sample across the chunk; filters are updated per chunk.
  mGainLinStart = mGainLinEnd;
  mGainLinEnd = float(gainKnobToLin(mGain.value));
  mMakeupStart = mMakeupEnd;
  mMakeupEnd = float(cleanMakeupLin(mGain.value));
  mMasterLinStart = mMasterLinEnd;
  mMasterLinEnd = float(masterKnobToLin(centred(mMaster.value, kMasterCentre)));

  const double mid = centred(mMid.value, kMidCentre);
  const double treble = centred(mTreble.value, kTrebleCentre);
  // The stack's bass pot stays at noon: the knob's bass is the active peak (see kBassHz).
  mToneStack.setPositions(treble, audioTaper(0.5), mid);
  const double fsOs = mSampleRate * kOs;
  auto bipolar = [](double pos) { return 2.0 * (pos - 0.5); }; // -1..+1
  mToneBass.design(Biquad::Type::Peak, kBassHz, 0.8, kBassRangeDb * bipolar(mBass.value), fsOs);
  mToneMid.design(Biquad::Type::Peak, kMidHz, kMidQ, kMidRangeDb * bipolar(mid), fsOs);
  mToneTreble.design(Biquad::Type::HighShelf, kTrebleHz, 0.7, kTrebleRangeDb * bipolar(treble), fsOs);
  const double pk = mPresence.value;
  const double presenceDb = pk <= 0.5 ? kPresenceMinDb + (kPresenceNoonDb - kPresenceMinDb) * 2.0 * pk
                                      : kPresenceNoonDb + (kPresenceMaxDb - kPresenceNoonDb) * (2.0 * pk - 1.0);
  mPowerAmp.presence.design(Biquad::Type::HighShelf, kPresenceHz, 0.7, presenceDb, fsOs);
}

void AmpProcessor::processChunk(const float* in, const float* raw, float* out, int n)
{
  double* os = mOsBuffer.data();
  double* osRaw = mOsRawBuffer.data();
  mOversampler.upsample(in, os, n);
  mOversamplerRaw.upsample(raw, osRaw, n);

  const int first = mPhase * kOs;
  constexpr double kSpan = kChunk * kOs;
  for (int i = 0; i < n * kOs; ++i)
  {
    const double frac = (first + i + 1) / kSpan;
    const double gain = mGainLinStart + (mGainLinEnd - mGainLinStart) * frac;
    const double master = mMasterLinStart + (mMasterLinEnd - mMasterLinStart) * frac;

    // BOOST: crossfade from the built-in boost to the pedal (exactly the old path when off).
    const double b = mBoostStart + (mBoostEnd - mBoostStart) * frac;
    const double pedal = mPedal.process(osRaw[i]);
    double x = mPreamp.process(os[i] * (1.0 - b) + pedal * b, gain);
    x = voicing::kToneStackMakeup * mToneStack.process(x);
    x = mToneTreble.process(mToneMid.process(mToneBass.process(x)));
    os[i] = mPowerAmp.process(x, master);
  }

  mOversampler.downsample(os, out, n);

  for (int i = 0; i < n; ++i)
  {
    const double direct = out[i];
    const double cab = mCabinet.process(static_cast<float>(direct));
    const double mix = mCabMix.next();
    const double y = direct + mix * (cab - direct);
    const double makeup = mMakeupStart + (mMakeupEnd - mMakeupStart) * double(mPhase + i + 1) / kChunk;
    out[i] = static_cast<float>(voicing::kOutputTrim * makeup * y * mOutputGain.next());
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
    {
      const double x = in[done + i] * mInputGain.next();
      mRawBuffer[size_t(i)] = static_cast<float>(x);
      mBaseBuffer[size_t(i)] = static_cast<float>(mBoost.process(x));
    }
    processChunk(mBaseBuffer.data(), mRawBuffer.data(), out + done, n);

    mPhase = (mPhase + n) % kChunk;
    done += n;
  }
}

} // namespace celestial
