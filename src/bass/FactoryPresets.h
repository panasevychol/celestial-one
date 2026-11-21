#pragma once

// Celestial Bass factory presets. Knob values use the UI scale 0..10; Input and Output are in dB.
// Output is chosen per preset so they play at a similar loudness (Clean Round is at the +12 dB
// maximum and still ~2 dB quieter). Measured on the synthetic bass DI
// (celestial-render --make-bass-di) on 2026-11-21: re-measure on a real bass DI and after voicing
// changes.

#include "FactoryPreset.h"

inline constexpr FactoryPreset kFactoryPresets[] = {
  // name               input gain  bass mid  treb blnd mstr output
  {"Default",           0.0, 5.0, 5.0, 5.0, 5.0, 5.0, 5.0, 0.0}, // every knob at noon = parameter defaults
  {"Clean Round",       0.0, 0.0, 6.0, 5.0, 5.5, 5.0, 5.0, 12.0},
  {"Warm Thump",        0.0, 2.0, 6.5, 4.5, 4.0, 6.0, 5.0, 8.5},
  {"Punk Clank",        0.0, 4.5, 5.0, 6.0, 8.0, 3.0, 6.0, -3.0},
  {"Grind Drive",       0.0, 6.5, 5.5, 6.5, 6.0, 6.0, 6.0, -4.0},
  {"Full Roar",         0.0, 9.0, 6.0, 7.0, 7.5, 1.0, 8.0, -5.5},
  {"Scooped Growl",     0.0, 7.0, 7.0, 2.5, 6.5, 7.0, 5.0, 0.5},
};

inline constexpr int kNumFactoryPresets = int(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]));
