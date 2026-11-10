#pragma once

#include "IPlug_include_in_plug_hdr.h"

#include "celestial/AmpProcessor.h"

#include <vector>

const int kNumPresets = 1;

// Parameter order is part of the saved state: append new parameters, never reorder.
enum EParams
{
  kParamOutput = 0,
  kParamGain,
  kParamBass,
  kParamMid,
  kParamTreble,
  kParamPresence,
  kParamMaster,
  kParamCab,
  kParamInput,
  kNumParams
};

using namespace iplug;
using namespace igraphics;

class CelestialOne final : public Plugin
{
public:
  CelestialOne(const InstanceInfo& info);

#if IPLUG_DSP
  void OnReset() override;
  void ProcessBlock(sample** inputs, sample** outputs, int nFrames) override;

private:
  void UpdateDspParams();

  celestial::AmpProcessor mAmp;
  std::vector<float> mBuffer; // mono work buffer, sized in OnReset()
#endif
};
