#pragma once

// What makes this plugin Celestial Bass rather than Celestial One: the DSP, the tolex colour,
// the logo text and the crest. Read by the shared wrapper and UI (src/shared/).

#include "IGraphicsStructs.h"
#include "celestial/BassProcessor.h"

namespace celestial::brand {

using Processor = celestial::BassProcessor;

// The 4th tone knob (parameter kParamPresence). Blend: clean low end under the drive (2026-11-22, replaces Presence). The parameter name is saved in user
// presets: never rename it once released.
constexpr const char* kPresenceParamName = "Blend";
constexpr const char* kPresenceLabel = "BLEND";

// BOOST switch default (kParamBoost): off in both plugins (2026-11-22); the drive-pedal presets
// switch it on.
constexpr bool kBoostDefault = false;

constexpr const char* kLogoText = "Celestial Bass";

enum class Crest { Moon, Planet, None };
constexpr Crest kCrest = Crest::None; // the planet is on the cabinet badge

// Experiment 2026-11-22: a short head (the sky above the controls about as tall as the preset
// field) and a taller cabinet; smaller logo to fit (layout::kHeadShift).
constexpr float kHeadShift = -48.f; // -56 until 2026-11-22: "a tiny bit more" head
constexpr float kLogoMaxSize = 30.f;
constexpr float kStarDensity = 0.3f; // the short sky looked crowded with all of them (2026-11-22)

// Look of the label bands, knobs, grille and cabinet badge (shared UI code, see src/shared/ui/).
enum class KnobStyle { Classic, Chunky, Octagon };
enum class Grille { Basket, Pinstripe };
enum class Badge { Name, Crest, CrestAndName };
constexpr KnobStyle kKnobStyle = KnobStyle::Chunky;  // big fluted knobs with a metal cap
constexpr Grille kGrille = Grille::Pinstripe;        // black cloth with fine silver threads
constexpr Badge kBadge = Badge::Crest;               // round planet badge, top left of the cabinet
constexpr Crest kBadgeEmblem = Crest::Planet;
constexpr bool kBadgeCentred = false;

// Tolex "Oxblood" (docs/PROJECT.md §5b): deep red, warm against the dark panel.
const iplug::igraphics::IColor kTolex(255, 0x6b, 0x1e, 0x28);
const iplug::igraphics::IColor kTolexHi(255, 0x82, 0x30, 0x3a);
const iplug::igraphics::IColor kTolexLo(255, 0x4f, 0x14, 0x1d);

// Label bands: brushed silver metal with black text.
constexpr bool kBandMetallic = true;
const iplug::igraphics::IColor kBand(255, 0xc4, 0xc8, 0xce);
const iplug::igraphics::IColor kBandText(255, 0x12, 0x12, 0x14);

} // namespace celestial::brand
