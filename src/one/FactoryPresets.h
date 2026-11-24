#pragma once

// Factory presets. Knob values use the UI scale 0..10; Input and Output are in dB.
// Output is chosen per preset so they play at a similar loudness (RMS on a real guitar DI from the
// user, 2026-11-21, re-measured 2026-11-24 after the clean Gain 0 change; Clean is only partly compensated
// so its peaks stay below -3 dBFS, Lead sits a little above rhythm). Re-measure after voicing changes.

#include "FactoryPreset.h"

inline constexpr FactoryPreset kFactoryPresets[] = {
  // name               input gain  bass mid  treb pres mstr output
  {"Default",           0.0, 5.0, 5.0, 5.0, 5.0, 5.0, 5.0, 0.0}, // every knob at noon = parameter defaults
  {"Clean Sparkle",     0.0, 0.0, 5.4, 4.0, 5.9, 5.4, 6.4, -3.5},
  {"Warm Edge",         0.0, 1.1, 5.0, 4.7, 5.6, 5.2, 4.6, 4.0},
  {"Crunch Rhythm",     0.0, 2.4, 5.0, 5.0, 5.3, 5.2, 4.6, 2.5},
  {"Classic Rock",      0.0, 3.9, 4.6, 5.6, 5.3, 5.2, 5.0, 0.0},
  {"High Gain",         0.0, 6.8, 5.4, 4.7, 5.3, 5.2, 5.0, 0.0},
  {"Tight Metal",       0.0, 6.8, 5.5, 4.6, 5.5, 5.4, 5.0, -0.5, 1.0}, // High Gain + BOOST (the tight metal pedal)
  {"Singing Lead",      0.0, 7.4, 4.6, 6.7, 5.3, 5.0, 5.0, -1.0},
  {"Scooped Metal",     0.0, 8.0, 6.1, 2.5, 6.2, 5.9, 4.6, 3.0},
};

inline constexpr int kNumFactoryPresets = int(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]));
