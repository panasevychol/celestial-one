#include "AmpPlugin.h"
#include "IPlug_include_in_plug_src.h"
#include "IControls.h"

#include "celestial/Denormals.h"
#include "ui/Controls.h"
#include "ui/StackBackground.h"
#include "ui/Theme.h"

#include <algorithm>
#include <cmath>
#include <string>

static_assert(PLUG_LATENCY == celestial::brand::Processor::kLatencySamples, "update PLUG_LATENCY in config.h");

namespace {

// Knobs use the familiar amp scale 0..10 and default to the DSP defaults.
void initKnob(IParam* p, const char* name, float dspDefault)
{
  p->InitDouble(name, 10.0 * dspDefault, 0.0, 10.0, 0.1);
}

// Parameters a preset sets. The tuner switches are left alone so choosing a preset never
// turns the tuner on or off.
constexpr int kPresetParams[] = {kParamOutput,   kParamGain,   kParamBass, kParamMid,   kParamTreble,
                                 kParamPresence, kParamMaster, kParamCab,  kParamInput, kParamBoost};

constexpr const char* kAmpGroup = "amp";
constexpr const char* kTunerGroup = "tuner";
constexpr int kTagBackground = 1;

} // namespace

PLUG_CLASS_NAME::PLUG_CLASS_NAME(const InstanceInfo& info)
: Plugin(info, MakeConfig(kNumParams, kNumPresets))
{
  const celestial::AmpParams defaults;
  GetParam(kParamOutput)->InitDouble("Output", 0., celestial::brand::Processor::kMinOutputDb,
                                     celestial::brand::Processor::kMaxOutputDb, 0.1, "dB");
  initKnob(GetParam(kParamGain), "Gain", defaults.gain);
  initKnob(GetParam(kParamBass), "Bass", defaults.bass);
  initKnob(GetParam(kParamMid), "Mid", defaults.mid);
  initKnob(GetParam(kParamTreble), "Treble", defaults.treble);
  initKnob(GetParam(kParamPresence), celestial::brand::kPresenceParamName, defaults.presence);
  initKnob(GetParam(kParamMaster), "Master", defaults.master);
  GetParam(kParamCab)->InitBool("Cab", defaults.cabEnabled, "", 0, "", "Off", "On");
  GetParam(kParamInput)->InitDouble("Input", defaults.inputDb, celestial::brand::Processor::kMinInputDb,
                                    celestial::brand::Processor::kMaxInputDb, 0.1, "dB");
  GetParam(kParamTuner)->InitBool("Tuner", false, "", 0, "", "Off", "On");
  GetParam(kParamTunerMute)->InitBool("Tuner Mute", true, "", 0, "", "Off", "On");
  GetParam(kParamBoost)->InitBool("Boost", celestial::brand::kBoostDefault, "", 0, "", "Off", "On");

  // Factory presets (also listed in the DAW's preset/program menu).
  for (const FactoryPreset& preset : kFactoryPresets)
  {
    IByteChunk chunk;
    for (int i = 0; i < kNumParams; ++i)
    {
      double v = PresetValue(preset, i);
      chunk.Put(&v);
    }
    MakePresetFromChunk(preset.name, chunk);
  }

#if IPLUG_EDITOR
  mMakeGraphicsFunc = [&]() {
    return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS, GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT));
  };

  mLayoutFunc = [&](IGraphics* pGraphics) {
    using namespace celestial::ui;
    pGraphics->LoadFont(font::kLabel, ROBOTO_FN);
    pGraphics->LoadFont(font::kLogo, UNCIAL_FN);
    pGraphics->AttachCornerResizer(EUIResizerMode::Scale, false);
    pGraphics->EnableMouseOver(true); // off by default in iPlug2; knob values and menu highlight need it

    pGraphics->AttachControl(
      new StackBackground(pGraphics->GetBounds(), [this] { return GetParam(kParamTuner)->Bool(); }), kTagBackground);

    // Amp controls (hidden in tuner mode), in signal order: drive | tone | level.
    pGraphics->AttachControl(new AmpKnob(layout::kInputX, kParamInput, "INPUT"), kNoTag, kAmpGroup);
    pGraphics->AttachControl(new AmpKnob(layout::kGainX, kParamGain, "GAIN"), kNoTag, kAmpGroup);
    const int tone[] = {kParamBass, kParamMid, kParamTreble, kParamPresence};
    const char* toneLabels[] = {"BASS", "MID", "TREBLE", celestial::brand::kPresenceLabel};
    for (int i = 0; i < 4; ++i)
      pGraphics->AttachControl(new AmpKnob(layout::kToneX[i], tone[i], toneLabels[i]), kNoTag, kAmpGroup);
    pGraphics->AttachControl(new AmpKnob(layout::kMasterX, kParamMaster, "MASTER"), kNoTag, kAmpGroup);
    pGraphics->AttachControl(new AmpKnob(layout::kOutputX, kParamOutput, "OUTPUT"), kNoTag, kAmpGroup);

    // Preset field above the level group.
    PresetCallbacks presets;
    presets.factoryCount = [] { return kNumFactoryPresets; };
    presets.factoryName = [](int i) { return std::string(kFactoryPresets[i].name); };
    presets.matchingFactory = [this] { return MatchingFactoryPreset(); };
    presets.applyFactory = [this](int i) { ApplyFactoryPresetFromUI(i); };
    presets.userCount = [this] { return int(mUserPresets.presets().size()); };
    presets.userName = [this](int i) { return mUserPresets.presets()[size_t(i)].name; };
    presets.matchingUser = [this] { return MatchingUserPreset(); };
    presets.applyUser = [this](int i) { ApplyUserPresetFromUI(i); };
    presets.saveUser = [this](int i) {
      if (i < 0 || i >= int(mUserPresets.presets().size()))
        return false;
      return mUserPresets.save(mUserPresets.presets()[size_t(i)].name, CurrentPresetValues()) >= 0;
    };
    presets.userIndexOf = [this](const std::string& name) { return mUserPresets.indexOf(name); };
    presets.saveAs = [this](const std::string& name) { return mUserPresets.save(name, CurrentPresetValues()); };
    mUserPresets.refresh(); // pick up presets saved by other instances
    auto* presetSelector = new PresetSelector(layout::kPresetField, presets);
    pGraphics->AttachControl(presetSelector);

    // Tuner controls (shown in tuner mode).
    const IRECT tunerArea(layout::kNoteGroup.x, layout::kGroupTop, layout::kPitchGroup.x + layout::kPitchGroup.w,
                          layout::kGroupBottom);
    pGraphics->AttachControl(new TunerDisplay(tunerArea, [this] {
      return TunerReading{mTunerValid.load(std::memory_order_relaxed), mTunerHz.load(std::memory_order_relaxed)};
    }), kNoTag, kTunerGroup);
    pGraphics->AttachControl(new ToggleSwitch(layout::kMuteX, kParamTunerMute, "MUTE", color::kLampRed), kNoTag,
                             kTunerGroup);

    // Always visible.
    pGraphics->AttachControl(new ToggleSwitch(layout::kBoostX, kParamBoost, "BOOST", color::kLampBoost));
    pGraphics->AttachControl(new ToggleSwitch(layout::kCabX, kParamCab, "CAB", color::kSilver));
    pGraphics->AttachControl(new ToggleSwitch(layout::kTunerX, kParamTuner, "TUNER", color::kLampGreen));
    pGraphics->AttachControl(new LevelMeter(layout::kMeterRect, [this] {
      return mOutputPeak.exchange(0.f, std::memory_order_relaxed);
    }));

    // Last, so it draws on top of everything while open.
    auto* presetMenu = new PresetMenu(pGraphics->GetBounds(), layout::kPresetField, *presetSelector);
    pGraphics->AttachControl(presetMenu);
    presetSelector->setMenu(presetMenu);

    ApplyTunerModeToUI();
  };
#endif
}

#if IPLUG_EDITOR
void PLUG_CLASS_NAME::ApplyTunerModeToUI()
{
  IGraphics* pGraphics = GetUI();
  if (!pGraphics)
    return;
  const bool tuner = GetParam(kParamTuner)->Bool();
  pGraphics->ForControlInGroup(kAmpGroup, [tuner](IControl* c) { c->Hide(tuner); });
  pGraphics->ForControlInGroup(kTunerGroup, [tuner](IControl* c) { c->Hide(!tuner); });
  if (IControl* bg = pGraphics->GetControlWithTag(kTagBackground))
    bg->SetDirty(false);
}

void PLUG_CLASS_NAME::ApplyFactoryPresetFromUI(int idx)
{
  if (idx < 0 || idx >= kNumFactoryPresets)
    return;
  // Set each parameter through the normal UI path so the host records the change (undo,
  // automation, its own parameter view), then refresh the controls.
  for (int p : kPresetParams)
  {
    const double normalized = GetParam(p)->ToNormalized(PresetValue(kFactoryPresets[idx], p));
    BeginInformHostOfParamChangeFromUI(p);
    SendParameterValueFromUI(p, normalized);
    EndInformHostOfParamChangeFromUI(p);
    SendParameterValueFromDelegate(p, normalized, true);
  }
}

void PLUG_CLASS_NAME::ApplyUserPresetFromUI(int idx)
{
  const auto& presets = mUserPresets.presets();
  if (idx < 0 || idx >= int(presets.size()))
    return;
  for (int p : kPresetParams)
  {
    // Parameters missing from an older preset file fall back to their defaults.
    const auto it = presets[size_t(idx)].values.find(GetParam(p)->GetName());
    const double value = it != presets[size_t(idx)].values.end() ? it->second : GetParam(p)->GetDefault();
    const double normalized = GetParam(p)->ToNormalized(value);
    BeginInformHostOfParamChangeFromUI(p);
    SendParameterValueFromUI(p, normalized);
    EndInformHostOfParamChangeFromUI(p);
    SendParameterValueFromDelegate(p, normalized, true);
  }
}

void PLUG_CLASS_NAME::OnParamChangeUI(int paramIdx, EParamSource)
{
  if (paramIdx == kParamTuner)
    ApplyTunerModeToUI();
}
#endif

double PLUG_CLASS_NAME::PresetValue(const FactoryPreset& p, int paramIdx)
{
  switch (paramIdx)
  {
    case kParamOutput: return p.output;
    case kParamGain: return p.gain;
    case kParamBass: return p.bass;
    case kParamMid: return p.mid;
    case kParamTreble: return p.treble;
    case kParamPresence: return p.presence;
    case kParamMaster: return p.master;
    case kParamCab: return 1.0;
    case kParamInput: return p.input;
    case kParamTuner: return 0.0;
    case kParamTunerMute: return 1.0;
    case kParamBoost: return p.boost >= 0.0 ? p.boost : (celestial::brand::kBoostDefault ? 1.0 : 0.0);
    default: return 0.0;
  }
}

UserPresetStore::Values PLUG_CLASS_NAME::CurrentPresetValues()
{
  UserPresetStore::Values values;
  for (int p : kPresetParams)
    values[GetParam(p)->GetName()] = GetParam(p)->Value();
  return values;
}

int PLUG_CLASS_NAME::MatchingUserPreset()
{
  const auto& presets = mUserPresets.presets();
  for (size_t i = 0; i < presets.size(); ++i)
  {
    bool same = true;
    for (int p : kPresetParams)
    {
      const auto it = presets[i].values.find(GetParam(p)->GetName());
      const double v = it != presets[i].values.end() ? it->second : GetParam(p)->GetDefault();
      same = same && std::fabs(GetParam(p)->Value() - v) < 0.051;
    }
    if (same)
      return int(i);
  }
  return -1;
}

int PLUG_CLASS_NAME::MatchingFactoryPreset()
{
  for (int i = 0; i < kNumFactoryPresets; ++i)
  {
    bool same = true;
    for (int p : kPresetParams)
      same = same && std::fabs(GetParam(p)->Value() - PresetValue(kFactoryPresets[i], p)) < 0.051;
    if (same)
      return i;
  }
  return -1;
}

#if IPLUG_DSP
void PLUG_CLASS_NAME::UpdateDspParams()
{
  auto knob = [this](int idx) { return static_cast<float>(GetParam(idx)->Value() / 10.0); };
  celestial::AmpParams p;
  p.gain = knob(kParamGain);
  p.bass = knob(kParamBass);
  p.mid = knob(kParamMid);
  p.treble = knob(kParamTreble);
  p.presence = knob(kParamPresence);
  p.master = knob(kParamMaster);
  p.inputDb = static_cast<float>(GetParam(kParamInput)->Value());
  p.outputDb = static_cast<float>(GetParam(kParamOutput)->Value());
  p.cabEnabled = GetParam(kParamCab)->Bool();
  p.boost = GetParam(kParamBoost)->Bool() ? 1 : 0;
  mAmp.setParams(p);
}

void PLUG_CLASS_NAME::OnReset()
{
  mBuffer.assign(static_cast<size_t>(std::max(GetBlockSize(), 1)), 0.f);
  UpdateDspParams();
  mAmp.prepare(GetSampleRate());
  mPitch.prepare(GetSampleRate());
  mMuteGain.prepare(GetSampleRate(), 15.f);
  const bool muted = GetParam(kParamTuner)->Bool() && GetParam(kParamTunerMute)->Bool();
  mMuteGain.setTarget(muted ? 0.f : 1.f);
  mMuteGain.snapToTarget();
  SetLatency(celestial::brand::Processor::kLatencySamples);
}

void PLUG_CLASS_NAME::ProcessBlock(sample** inputs, sample** outputs, int nFrames)
{
  celestial::ScopedNoDenormals noDenormals;

  // Parameter values are atomics; reading them here keeps all DSP state on the audio thread.
  UpdateDspParams();
  const bool tuner = GetParam(kParamTuner)->Bool();
  mMuteGain.setTarget(tuner && GetParam(kParamTunerMute)->Bool() ? 0.f : 1.f);
  if (tuner && !mTunerWasOn)
  {
    mPitch.reset();
    mTunerValid.store(false, std::memory_order_relaxed);
  }
  mTunerWasOn = tuner;

  const int nIn = NInChansConnected();
  const int nOut = NOutChansConnected();
  const int capacity = static_cast<int>(mBuffer.size());

  // Process in chunks so a host that sends more frames than announced can't overflow the buffer.
  for (int offset = 0; offset < nFrames; offset += capacity)
  {
    const int n = std::min(capacity, nFrames - offset);

    // Mono amp: take the first input channel (a guitar DI).
    for (int s = 0; s < n; ++s)
      mBuffer[s] = nIn > 0 ? static_cast<float>(inputs[0][offset + s]) : 0.f;

    if (tuner && mPitch.process(mBuffer.data(), n))
    {
      const celestial::PitchEstimate& e = mPitch.latest();
      mTunerHz.store(e.hz, std::memory_order_relaxed);
      mTunerValid.store(e.valid, std::memory_order_relaxed);
    }

    mAmp.process(mBuffer.data(), mBuffer.data(), n);

    float peak = 0.f;
    for (int s = 0; s < n; ++s)
    {
      mBuffer[s] *= mMuteGain.next();
      peak = std::max(peak, std::fabs(mBuffer[s]));
    }
    // Lock-free "max" into the value the level meter reads.
    float shown = mOutputPeak.load(std::memory_order_relaxed);
    while (peak > shown && !mOutputPeak.compare_exchange_weak(shown, peak, std::memory_order_relaxed))
    {
    }

    for (int c = 0; c < nOut; ++c)
      for (int s = 0; s < n; ++s)
        outputs[c][offset + s] = mBuffer[s];
  }
}
#endif
