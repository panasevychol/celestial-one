#pragma once

// One factory preset. Knob values use the UI scale 0..10; Input and Output are in dB.
// Each plugin lists its presets in its own FactoryPresets.h (kFactoryPresets).
struct FactoryPreset
{
  const char* name;
  double input, gain, bass, mid, treble, presence, master, output;
  double boost = -1.0; // BOOST switch: 0 / 1, or -1 = the plugin's default (Brand.h kBoostDefault)
};
