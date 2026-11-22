#pragma once

// What makes this plugin Celestial One rather than Celestial Bass: the DSP, the tolex colour,
// the logo text and the crest. Read by the shared wrapper and UI (src/shared/).

#include "IGraphicsStructs.h"
#include "celestial/AmpProcessor.h"

namespace celestial::brand {

using Processor = celestial::AmpProcessor;

// The 4th tone knob (parameter kParamPresence). The parameter name is saved in user
// presets: never rename it once released.
constexpr const char* kPresenceParamName = "Presence";
constexpr const char* kPresenceLabel = "PRESENCE";

// BOOST switch default (kParamBoost).
constexpr bool kBoostDefault = false;

constexpr const char* kLogoText = "Celestial One";

enum class Crest { Moon, Planet, None };
constexpr Crest kCrest = Crest::None; // the moon is on the cabinet badge (2026-11-22)

// Head height and logo (see layout::kHeadShift): the same short head / tall cabinet as Celestial
// Bass since 2026-11-22 (before: 0, logo 56 px, all the stars).
constexpr float kHeadShift = -48.f;
constexpr float kLogoMaxSize = 30.f;
constexpr float kStarDensity = 0.3f; // share of the stars drawn in the sky (200 + 90 behind the logo)

// Look of the label bands, knobs, grille and cabinet badge (shared UI code, see src/shared/ui/).
enum class KnobStyle { Classic, Chunky, Octagon };
enum class Grille { Basket, Pinstripe };
enum class Badge { Name, Crest, CrestAndName };
constexpr KnobStyle kKnobStyle = KnobStyle::Octagon; // round skirt, octagonal top, white line
constexpr Grille kGrille = Grille::Basket;
constexpr Badge kBadge = Badge::CrestAndName; // round moon emblem with the name plate under it
constexpr Crest kBadgeEmblem = Crest::Moon;
constexpr bool kBadgeCentred = true;

// Tolex "Royal blue" (docs/PROJECT.md §5)
const iplug::igraphics::IColor kTolex(255, 0x2a, 0x4a, 0x8c);
const iplug::igraphics::IColor kTolexHi(255, 0x3a, 0x5c, 0xa3);
const iplug::igraphics::IColor kTolexLo(255, 0x1f, 0x3a, 0x70);

// Label bands: flat tolex highlight colour, light text.
constexpr bool kBandMetallic = false;
const iplug::igraphics::IColor kBand = kTolexHi;
const iplug::igraphics::IColor kBandText(255, 0xf2, 0xef, 0xe6);

} // namespace celestial::brand
