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

constexpr const char* kLogoText = "Celestial One";

enum class Crest { Moon, Planet, None };
constexpr Crest kCrest = Crest::Moon;

// Head height and logo (see layout::kHeadShift): the original proportions.
constexpr float kHeadShift = 0.f;
constexpr float kLogoMaxSize = 56.f;
constexpr float kStarDensity = 1.f; // share of the stars drawn in the sky (200 + 90 behind the logo)

// Look of the label bands, knobs, grille and cabinet badge (shared UI code, see src/shared/ui/).
enum class KnobStyle { Classic, Chunky };
enum class Grille { Basket, Pinstripe };
enum class Badge { Name, Crest };
constexpr KnobStyle kKnobStyle = KnobStyle::Classic;
constexpr Grille kGrille = Grille::Basket;
constexpr Badge kBadge = Badge::Name; // "Celestial One" plate in the middle of the cabinet

// Tolex "Royal blue" (docs/PROJECT.md §5)
const iplug::igraphics::IColor kTolex(255, 0x2a, 0x4a, 0x8c);
const iplug::igraphics::IColor kTolexHi(255, 0x3a, 0x5c, 0xa3);
const iplug::igraphics::IColor kTolexLo(255, 0x1f, 0x3a, 0x70);

// Label bands: flat tolex highlight colour, light text.
constexpr bool kBandMetallic = false;
const iplug::igraphics::IColor kBand = kTolexHi;
const iplug::igraphics::IColor kBandText(255, 0xf2, 0xef, 0xe6);

} // namespace celestial::brand
