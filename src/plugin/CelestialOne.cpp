#include "CelestialOne.h"
#include "IPlug_include_in_plug_src.h"
#include "IControls.h"

#include "celestial/Denormals.h"

#include <algorithm>

static_assert(PLUG_LATENCY == celestial::AmpProcessor::kLatencySamples, "update PLUG_LATENCY in config.h");

namespace {

// Knobs use the familiar amp scale 0..10 and default to the DSP defaults.
void initKnob(IParam* p, const char* name, float dspDefault)
{
  p->InitDouble(name, 10.0 * dspDefault, 0.0, 10.0, 0.1);
}

} // namespace

CelestialOne::CelestialOne(const InstanceInfo& info)
: Plugin(info, MakeConfig(kNumParams, kNumPresets))
{
  const celestial::AmpParams defaults;
  GetParam(kParamOutput)->InitDouble("Output", 0., celestial::AmpProcessor::kMinOutputDb,
                                     celestial::AmpProcessor::kMaxOutputDb, 0.1, "dB");
  initKnob(GetParam(kParamGain), "Gain", defaults.gain);
  initKnob(GetParam(kParamBass), "Bass", defaults.bass);
  initKnob(GetParam(kParamMid), "Mid", defaults.mid);
  initKnob(GetParam(kParamTreble), "Treble", defaults.treble);
  initKnob(GetParam(kParamPresence), "Presence", defaults.presence);
  initKnob(GetParam(kParamMaster), "Master", defaults.master);
  GetParam(kParamCab)->InitBool("Cab", defaults.cabEnabled, "", 0, "", "Off", "On");
  GetParam(kParamInput)->InitDouble("Input", defaults.inputDb, celestial::AmpProcessor::kMinInputDb,
                                    celestial::AmpProcessor::kMaxInputDb, 0.1, "dB");

#if IPLUG_EDITOR
  mMakeGraphicsFunc = [&]() {
    return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS, GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT));
  };

  mLayoutFunc = [&](IGraphics* pGraphics) {
    const IColor panel(255, 34, 32, 36);
    const IColor cream(255, 236, 226, 200);
    const IColor coral(255, 244, 132, 112); // grapefruit accent
    const IColor text(255, 220, 214, 200);

    pGraphics->AttachPanelBackground(panel);
    pGraphics->LoadFont("Roboto-Regular", ROBOTO_FN);

    const IVStyle style = DEFAULT_STYLE
      .WithColor(kFG, cream)
      .WithColor(kPR, coral)
      .WithColor(kX1, coral)
      .WithColor(kFR, IColor(255, 20, 20, 22))
      .WithColor(kHL, IColor(60, 255, 255, 255))
      .WithLabelText(IText(15.f, text, "Roboto-Regular"))
      .WithValueText(IText(13.f, COLOR_LIGHT_GRAY, "Roboto-Regular"))
      .WithDrawShadows(false);

    const IRECT bounds = pGraphics->GetBounds().GetPadded(-20.f);
    pGraphics->AttachControl(new ITextControl(bounds.GetFromTop(44.f), "Celestial One",
                                              IText(30.f, coral, "Roboto-Regular")));

    // Knob row in amp-panel order; the cabinet switch sits at the right.
    const int knobs[] = {kParamInput, kParamGain, kParamBass, kParamMid, kParamTreble, kParamPresence, kParamMaster, kParamOutput};
    constexpr int kNumKnobs = sizeof(knobs) / sizeof(knobs[0]);
    const IRECT row = bounds.GetReducedFromTop(64.f).GetFromTop(130.f);
    const IRECT knobArea = row.GetReducedFromRight(100.f);
    for (int i = 0; i < kNumKnobs; ++i)
      pGraphics->AttachControl(new IVKnobControl(knobArea.SubRectHorizontal(kNumKnobs, i).GetPadded(-6.f), knobs[i],
                                                 GetParam(knobs[i])->GetName(), style, true));

    pGraphics->AttachControl(new IVToggleControl(row.GetFromRight(90.f).GetCentredInside(80.f, 70.f), kParamCab, "Cab",
                                                 style, "OFF", "ON"));

    WDL_String buildInfo;
    GetBuildInfoStr(buildInfo, __DATE__, __TIME__);
    pGraphics->AttachControl(new ITextControl(bounds.GetFromBottom(16.f), buildInfo.Get(),
                                              DEFAULT_TEXT.WithFGColor(COLOR_GRAY).WithAlign(EAlign::Far)));
  };
#endif
}

#if IPLUG_DSP
void CelestialOne::UpdateDspParams()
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
  mAmp.setParams(p);
}

void CelestialOne::OnReset()
{
  mBuffer.assign(static_cast<size_t>(std::max(GetBlockSize(), 1)), 0.f);
  UpdateDspParams();
  mAmp.prepare(GetSampleRate());
  SetLatency(celestial::AmpProcessor::kLatencySamples);
}

void CelestialOne::ProcessBlock(sample** inputs, sample** outputs, int nFrames)
{
  celestial::ScopedNoDenormals noDenormals;

  // Parameter values are atomics; reading them here keeps all DSP state on the audio thread.
  UpdateDspParams();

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

    mAmp.process(mBuffer.data(), mBuffer.data(), n);

    for (int c = 0; c < nOut; ++c)
      for (int s = 0; s < n; ++s)
        outputs[c][offset + s] = mBuffer[s];
  }
}
#endif
