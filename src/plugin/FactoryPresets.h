#pragma once

// Factory presets. Knob values use the UI scale 0..10; Input and Output are in dB.
// Output is chosen per preset so they play at a similar loudness (RMS on the synthetic DI from
// `celestial-render --make-di`; Clean is only partly compensated so its peaks stay below -6 dBFS,
// Lead sits a little above rhythm). Re-measure after voicing changes.

struct FactoryPreset
{
  const char* name;
  double input, gain, bass, mid, treble, presence, master, output;
};

inline constexpr FactoryPreset kFactoryPresets[] = {
  // name               input gain  bass mid  treb pres mstr output
  {"Default",           0.0, 5.0, 5.0, 5.0, 5.0, 5.0, 5.0, 0.0}, // every knob at noon = parameter defaults
  {"Clean Sparkle",     0.0, 0.0, 5.5, 5.0, 6.0, 5.0, 5.0, 8.0},
  {"Warm Edge",         0.0, 2.5, 5.0, 6.0, 6.0, 5.0, 6.0, -1.5},
  {"Crunch Rhythm",     0.0, 4.0, 5.0, 6.5, 6.0, 5.5, 5.0, -1.5},
  {"Classic Rock",      0.0, 5.0, 4.5, 7.0, 6.5, 6.0, 6.0, -5.5},
  {"High Gain",         0.0, 7.0, 5.5, 5.5, 6.5, 6.0, 5.0, -3.0},
  {"Singing Lead",      0.0, 7.5, 4.5, 8.0, 6.0, 5.0, 6.0, -6.0},
  {"Scooped Metal",     0.0, 8.5, 6.5, 2.5, 7.5, 7.0, 5.0, -2.5},
};

inline constexpr int kNumFactoryPresets = int(sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]));
