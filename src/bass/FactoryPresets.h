#pragma once

// Celestial Bass factory presets. Knob values use the UI scale 0..10; Input and Output are in dB.
// Output is chosen per preset so they play at a similar loudness (RMS on the user's real bass DI,
// 2026-11-22, drive-pedal voicing). Re-measure after
// voicing changes.

#include "FactoryPreset.h"

inline constexpr FactoryPreset kFactoryPresets[] = {
  // name               input gain  bass mid  treb blnd mstr output [boost]   (BOOST on: gain = pedal drive)
  {"Default",           0.0, 5.0, 5.0, 5.0, 5.0, 5.0, 5.0, 0.0}, // every knob at noon, BOOST off = parameter defaults
  {"Clean Round",       0.0, 1.5, 6.0, 5.0, 5.5, 5.0, 5.0, 2.5, 0.0},
  {"Warm Thump",        0.0, 3.5, 6.5, 4.5, 4.0, 7.0, 5.0, 0.5, 0.0},
  {"Punk Clank",        0.0, 5.0, 5.0, 6.0, 7.5, 6.0, 6.0, -3.5, 1.0},
  {"Grind Drive",       0.0, 7.0, 6.0, 6.0, 6.5, 8.0, 5.0, -2.5, 1.0},
  {"Full Roar",         0.0, 9.1, 6.0, 6.0, 6.5, 9.0, 5.0, -3.5, 1.0}, // the user's pick, render "drive-metal-54"
  {"Scooped Growl",     0.0, 8.0, 7.0, 2.5, 6.5, 8.0, 5.0, -2.0, 1.0},
  {"Tube Growl",        0.0, 6.5, 6.0, 6.5, 6.0, 6.0, 6.0, -4.0, 0.0}, // BOOST off: the amp itself drives
};

inline constexpr int kNumFactoryPresets = int(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]));
