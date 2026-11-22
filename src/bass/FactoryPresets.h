#pragma once

// Celestial Bass factory presets. Knob values use the UI scale 0..10; Input and Output are in dB.
// Output is chosen per preset so they play at a similar loudness (RMS on the user's real bass DI,
// 2026-11-22, drive-pedal voicing). Re-measure after
// voicing changes.

#include "FactoryPreset.h"

inline constexpr FactoryPreset kFactoryPresets[] = {
  // name               input gain  bass mid  treb blnd mstr output   (gain = drive pedal)
  {"Default",           0.0, 5.0, 5.0, 5.0, 5.0, 5.0, 5.0, 0.0}, // every knob at noon = parameter defaults
  {"Clean Round",       0.0, 0.0, 6.0, 5.0, 5.5, 5.0, 5.0, 6.5},
  {"Warm Thump",        0.0, 1.5, 6.5, 4.5, 4.0, 7.0, 5.0, 2.5},
  {"Punk Clank",        0.0, 5.0, 5.0, 6.0, 7.5, 6.0, 6.0, -3.5},
  {"Grind Drive",       0.0, 7.0, 6.0, 6.0, 6.5, 8.0, 5.0, -2.5},
  {"Full Roar",         0.0, 9.1, 6.0, 6.0, 6.5, 9.0, 5.0, -3.5}, // the user's pick, render "drive-metal-54"
  {"Scooped Growl",     0.0, 8.0, 7.0, 2.5, 6.5, 8.0, 5.0, -2.0},
};

inline constexpr int kNumFactoryPresets = int(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]));
