#include "CelestialOne.h"
#include "IPlug_include_in_plug_src.h"
#include "IControls.h"

#include "celestial/Denormals.h"

#include <algorithm>

CelestialOne::CelestialOne(const InstanceInfo& info)
: Plugin(info, MakeConfig(kNumParams, kNumPresets))
{
  GetParam(kParamOutput)->InitDouble("Output", 0., celestial::AmpProcessor::kMinOutputDb,
                                celestial::AmpProcessor::kMaxOutputDb, 0.1, "dB");

#if IPLUG_EDITOR
  mMakeGraphicsFunc = [&]() {
    return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS, GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT));
  };

  mLayoutFunc = [&](IGraphics* pGraphics) {
    pGraphics->AttachPanelBackground(IColor(255, 40, 40, 44));
    pGraphics->LoadFont("Roboto-Regular", ROBOTO_FN);

    const IRECT bounds = pGraphics->GetBounds().GetPadded(-20.f);
    pGraphics->AttachControl(new ITextControl(bounds.GetFromTop(40.f), "Celestial One",
                                              IText(28.f, IColor(255, 240, 160, 140))));
    pGraphics->AttachControl(new IVKnobControl(bounds.GetCentredInside(120.f), kParamOutput));

    WDL_String buildInfo;
    GetBuildInfoStr(buildInfo, __DATE__, __TIME__);
    pGraphics->AttachControl(new ITextControl(bounds.GetFromBottom(16.f), buildInfo.Get(),
                                              DEFAULT_TEXT.WithFGColor(COLOR_LIGHT_GRAY).WithAlign(EAlign::Far)));
  };
#endif
}

#if IPLUG_DSP
void CelestialOne::UpdateDspParams()
{
  celestial::AmpParams p;
  p.outputDb = static_cast<float>(GetParam(kParamOutput)->Value());
  mAmp.setParams(p);
}

void CelestialOne::OnReset()
{
  mBuffer.assign(static_cast<size_t>(std::max(GetBlockSize(), 1)), 0.f);
  UpdateDspParams();
  mAmp.prepare(GetSampleRate());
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
