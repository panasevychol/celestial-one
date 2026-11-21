#pragma once

// Factory presets. Knob values use the UI scale 0..10; Input and Output are in dB.
// Output is chosen per preset so they play at a similar loudness (RMS on a real guitar DI from the
// user, 2026-11-21; Clean is only partly compensated so its peaks stay below -6 dBFS,
// Lead sits a little above rhythm). Re-measure after voicing changes.

struct FactoryPreset
{
  const char* name;
  double input, gain, bass, mid, treble, presence, master, output;
};

inline constexpr FactoryPreset kFactoryPresets[] = {
  // name               input gain  bass mid  treb pres mstr output
  {"Default",           0.0, 5.0, 5.0, 5.0, 5.0, 5.0, 5.0, 0.0}, // every knob at noon = parameter defaults
  {"Clean Sparkle",     0.0, 0.0, 5.5, 3.8, 6.4, 5.8, 6.4, 3.0},
  {"Warm Edge",         0.0, 1.1, 5.0, 4.6, 5.9, 5.4, 4.6, 4.5},
  {"Crunch Rhythm",     0.0, 2.4, 5.0, 5.0, 5.5, 5.4, 4.6, 2.5},
  {"Classic Rock",      0.0, 3.9, 4.5, 5.7, 5.5, 5.4, 5.0, 0.0},
  {"High Gain",         0.0, 6.8, 5.5, 4.6, 5.5, 5.4, 5.0, 0.0},
  {"Singing Lead",      0.0, 7.4, 4.5, 7.1, 5.5, 5.0, 5.0, -1.0},
  {"Scooped Metal",     0.0, 8.0, 6.5, 1.9, 6.8, 6.7, 4.6, 3.0},
};

inline constexpr int kNumFactoryPresets = int(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]));
