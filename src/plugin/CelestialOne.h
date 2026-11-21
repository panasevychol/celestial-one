#pragma once

#include "IPlug_include_in_plug_hdr.h"

#include "FactoryPresets.h"
#include "UserPresets.h"

#include "celestial/AmpProcessor.h"
#include "celestial/PitchDetector.h"
#include "celestial/Smoother.h"

#include <atomic>
#include <vector>

const int kNumPresets = kNumFactoryPresets;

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
  kParamTuner,
  kParamTunerMute,
  kNumParams
};

using namespace iplug;
using namespace igraphics;

class CelestialOne final : public Plugin
{
public:
  CelestialOne(const InstanceInfo& info);

#if IPLUG_EDITOR
  void OnParamChangeUI(int paramIdx, EParamSource source) override;
#endif

#if IPLUG_DSP
  void OnReset() override;
  void ProcessBlock(sample** inputs, sample** outputs, int nFrames) override;
#endif

private:
#if IPLUG_EDITOR
  void ApplyTunerModeToUI();
  void ApplyFactoryPresetFromUI(int idx);
  void ApplyUserPresetFromUI(int idx);
#endif
  int MatchingUserPreset();
  UserPresetStore::Values CurrentPresetValues();
  UserPresetStore mUserPresets{UserPresetStore::defaultDirectory()};
  // Index of the factory preset equal to the current settings (ignoring the tuner), or -1.
  int MatchingFactoryPreset();
  // Value of every parameter for a factory preset, in parameter order.
  static double PresetValue(const FactoryPreset& p, int paramIdx);

#if IPLUG_DSP
  void UpdateDspParams();

  celestial::AmpProcessor mAmp;
  celestial::PitchDetector mPitch;
  celestial::Smoother mMuteGain;
  bool mTunerWasOn = false;
  std::vector<float> mBuffer; // mono work buffer, sized in OnReset()
#endif

  // Tuner results, written by the audio thread and read by the UI.
  std::atomic<bool> mTunerValid{false};
  std::atomic<float> mTunerHz{0.f};
  // Highest absolute output sample since the UI last read it (the UI resets it to 0).
  std::atomic<float> mOutputPeak{0.f};
};
