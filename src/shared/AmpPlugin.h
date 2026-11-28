#pragma once

// The iPlug2 wrapper shared by Celestial One and Celestial Bass. Each plugin's folder provides
// config.h (identity; PLUG_CLASS_NAME names this class), Brand.h (DSP processor, palette, logo)
// and FactoryPresets.h; this code is compiled once per plugin with that folder's headers.

#include "IPlug_include_in_plug_hdr.h"

#include "Brand.h"
#include "FactoryPresets.h"
#include "UserPresets.h"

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
  kParamPresence, // Celestial Bass: Blend (Brand.h names it)
  kParamMaster,
  kParamCab,
  kParamInput,
  kParamTuner,
  kParamTunerMute,
  kParamBoost, // BOOST switch (2026-11-22). Bass: pedal vs amp overdrive. Guitar: not wired yet
  kNumParams
};

using namespace iplug;
using namespace igraphics;

class PLUG_CLASS_NAME final : public Plugin
{
public:
  PLUG_CLASS_NAME(const InstanceInfo& info);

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
  UserPresetStore mUserPresets{UserPresetStore::defaultDirectory(BUNDLE_NAME)};
  // Index of the factory preset equal to the current settings (ignoring the tuner), or -1.
  int MatchingFactoryPreset();
  // Value of every parameter for a factory preset, in parameter order.
  static double PresetValue(const FactoryPreset& p, int paramIdx);

#if IPLUG_DSP
  void UpdateDspParams();

  celestial::brand::Processor mAmp;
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
