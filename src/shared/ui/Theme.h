#pragma once

// Celestial One / Celestial Bass UI: colours, fonts and layout (docs/PROJECT.md §5).
// All coordinates are in the base 820x496 space; IGraphics scales them when the window is resized.

#include "Brand.h"
#include "IGraphicsStructs.h"

namespace celestial::ui {

using iplug::igraphics::IColor;
using iplug::igraphics::IRECT;

// ---- colours -------------------------------------------------------------------------------
namespace color {
// Tolex: per plugin (Brand.h)
const IColor kTolex = brand::kTolex;
const IColor kTolexHi = brand::kTolexHi;
const IColor kTolexLo = brand::kTolexLo;
// Head panel
const IColor kPanel(255, 0x10, 0x13, 0x18);
const IColor kPanelFrame(255, 0x8f, 0x93, 0x99);
const IColor kSilver(255, 0xcd, 0xd6, 0xe0);
const IColor kIvory(255, 0xec, 0xe9, 0xe1);
const IColor kStar(255, 0xef, 0xe7, 0xcf);
// Crest
const IColor kMoon(255, 0xf2, 0xc1, 0x4e);
const IColor kStarBlue(255, 0x9f, 0xd3, 0xff);
const IColor kStarPink(255, 0xff, 0xb3, 0xa7);
// Control strip
const IColor kStrip(255, 0x07, 0x08, 0x0a);
const IColor kGroupLine(255, 0x4a, 0x4f, 0x57);
const IColor kBand = brand::kBand;         // label bands (see drawBand for the metallic look)
const IColor kBandText = brand::kBandText; // text in the label bands
const IColor kLabel(255, 0xf2, 0xef, 0xe6);
const IColor kLabelDim(255, 0xbd, 0xb6, 0xa6);
// Knobs and switches
const IColor kKnob(255, 0x12, 0x12, 0x12);
const IColor kKnobKnurl(255, 0x3a, 0x3a, 0x3a);
const IColor kKnobCap(255, 0x1e, 0x1e, 0x1e);
const IColor kPointer(255, 0xf2, 0xef, 0xe6);
const IColor kSwitchBody(255, 0x2a, 0x2a, 0x2a);
const IColor kSwitchFrame(255, 0x77, 0x77, 0x77);
const IColor kLever(255, 0xd9, 0xd4, 0xc6);
const IColor kLampOff(255, 0x3a, 0x3a, 0x3a);
const IColor kLampGreen(255, 0x5f, 0xd1, 0x6a);
const IColor kLampAmber(255, 0xf4, 0xc4, 0x6a);
const IColor kLampRed(255, 0xe8, 0x55, 0x3f);
const IColor kLampBoost(255, 0xff, 0x7a, 0x2e);
const IColor kTunerLampOff(255, 0x2a, 0x2a, 0x2a);
const IColor kTunerLampRim(255, 0x55, 0x55, 0x55);
// Cabinet
const IColor kGrillBase(255, 0x2a, 0x2b, 0x2c);
const IColor kGrillStrand(255, 0x7f, 0x83, 0x89);
// Black-and-silver cloth (Grille::Pinstripe)
const IColor kGrillBaseDark(255, 0x10, 0x10, 0x12);
const IColor kGrillThread(255, 0xc8, 0xcc, 0xd2);
// One-tone metal badge (Celestial Bass planet): silver frame and emblem on a charcoal field
const IColor kBadgeField(255, 0x26, 0x27, 0x2a);
} // namespace color

// ---- fonts ---------------------------------------------------------------------------------
namespace font {
constexpr const char* kLabel = "Roboto-Regular";
constexpr const char* kLogo = "UncialAntiqua";
} // namespace font

// ---- layout --------------------------------------------------------------------------------
namespace layout {
constexpr float kWidth = 820.f, kHeight = 496.f;

// Head and cabinet: a flat tolex frame, then a bevel sloping in to the panel / grille.
// Every head coordinate below the panel top moves by kHeadShift (Brand.h, <= 0): a shorter head
// (less sky above the controls) and a taller cabinet. 0 = the Celestial One proportions.
constexpr float kHeadShift = brand::kHeadShift;
const IRECT kHeadBevel(12.f, 12.f, 808.f, 236.f + kHeadShift); // outer edge of the bevel
const IRECT kHeadPanel(26.f, 26.f, 794.f, 222.f + kHeadShift);
const IRECT kCabBevel(12.f, 260.f + kHeadShift, 808.f, 484.f);
const IRECT kGrill(26.f, 274.f + kHeadShift, 794.f, 470.f);
constexpr float kSeamY = 247.f + kHeadShift;

const IRECT kStrip(36.f, 112.f + kHeadShift, 784.f, 214.f + kHeadShift);
constexpr float kGroupTop = 117.f + kHeadShift, kGroupBottom = 209.f + kHeadShift;
constexpr float kBandTop = 123.f + kHeadShift, kBandBottom = 142.f + kHeadShift;
constexpr float kControlY = 178.f + kHeadShift; // knob / switch centre line

// Logo: sized to end before the presets.
constexpr float kSkyCentreY = (26.f + 112.f + kHeadShift) / 2.f; // panel top .. strip top
// The logo is centred on the same line as the preset field and the level meter (2026-11-22).
constexpr float kLogoLeft = 46.f, kLogoMaxRight = 446.f, kLogoCentreY = 97.f + kHeadShift, kLogoMaxSize = brand::kLogoMaxSize;
constexpr float kCrestX = 740.f, kCrestY = kSkyCentreY, kCrestR = 31.f;
// Same width as the Master/Output group, its bottom 5 px above the strip.
const IRECT kPresetField(462.f, 87.f + kHeadShift, 598.f, 107.f + kHeadShift);

struct Group { float x, w; };
// Amp mode, in signal order: drive | tone | level | switches. Knobs sit kKnobPitch apart (74 until
// 2026-11-22; 68 made room for a 4th switch), switches 42 px apart.
constexpr float kKnobPitch = 68.f, kSwitchPitch = 42.f;
constexpr Group kDriveGroup{44.f, 2.f * kKnobPitch};
constexpr Group kToneGroup{kDriveGroup.x + kDriveGroup.w + 5.f, 4.f * kKnobPitch};
constexpr Group kLevelGroup{kToneGroup.x + kToneGroup.w + 5.f, 2.f * kKnobPitch};
constexpr Group kSwitchGroup{kLevelGroup.x + kLevelGroup.w + 5.f, 4.f * kSwitchPitch}; // shown in both modes
// Tuner mode (the switch group stays)
constexpr Group kNoteGroup{44.f, 100.f};
constexpr Group kPitchGroup{149.f, 373.f};
constexpr Group kMuteGroup{527.f, 71.f};

constexpr float knobX(const Group& g, int i) { return g.x + kKnobPitch * (i + 0.5f); }
// Three switches spread over the group (the level meter moved above it, 2026-11-22).
constexpr int kSwitchSlots = 3;
constexpr float switchX(int i) { return kSwitchGroup.x + kSwitchGroup.w / kSwitchSlots * (i + 0.5f); }
constexpr float kInputX = knobX(kDriveGroup, 0), kGainX = knobX(kDriveGroup, 1);
constexpr float kToneX[4] = {knobX(kToneGroup, 0), knobX(kToneGroup, 1), knobX(kToneGroup, 2), knobX(kToneGroup, 3)}; // bass, mid, treble, presence
constexpr float kMasterX = knobX(kLevelGroup, 0), kOutputX = knobX(kLevelGroup, 1);
constexpr float kBoostX = switchX(0), kCabX = switchX(1), kTunerX = switchX(2);
constexpr float kMuteX = kMuteGroup.x + kMuteGroup.w / 2.f;
constexpr float kSwitchHalfWidth = 20.f; // clickable half-width of a switch
constexpr float kKnobHalfWidth = 33.f;   // clickable half-width of a knob (less than half the pitch)

// Output level meter: a horizontal row of small lamps (green, amber, red) and a clip lamp, in a
// recessed strip above the switch group, level with the preset field. Thresholds in dBFS, left to
// right; one more lamp after them shows clipping.
constexpr int kMeterSegments = 13;
constexpr float kMeterDb[kMeterSegments] = {-42.f, -36.f, -30.f, -24.f, -18.f, -15.f, -12.f, -9.f, -6.f, -4.f, -3.f, -2.f, -1.f};
const IRECT kMeterRect(kSwitchGroup.x, kPresetField.T, kSwitchGroup.x + kSwitchGroup.w, kPresetField.B);
// One even row: the last lamp is the clip lamp (red, held kMeterClipHoldSec).
constexpr float kMeterLampR = 3.f, kMeterPad = 9.f;
constexpr float kMeterAmberDb = -12.f, kMeterRedDb = -3.f;
constexpr float kMeterClipDb = -0.1f;     // clip lamp: a sample at or above this
constexpr float kMeterFallDbPerSec = 24.f; // display falls back at this rate
constexpr float kMeterClipHoldSec = 2.f;

// Chrome bat-handle toggle (ToggleSwitch): pivot kToggleOffsetY from the control line; round washer.
constexpr float kToggleOffsetY = -3.f, kToggleWasherR = 12.f, kToggleLeverLen = 17.f;
constexpr float kToggleLeverBase = 3.f, kToggleLeverTip = 5.5f; // half-widths: the bat widens to the end
constexpr float kToggleInnerWasherRatio = 0.78f; // inner washer radius / outer washer radius
constexpr float kToggleHoleRatio = 0.52f; // hole radius / washer radius (the lever's ball base sits in it)
constexpr float kLampY = 24.5f; // indicator lamps (switches, clip lamp), below the control line

constexpr float kKnobR = 18.f;
constexpr float kChunkyKnobR = 19.f;       // KnobStyle::Chunky base (its side shows below)
constexpr float kChunkyBarHalfWidth = 6.f; // its grip bar: 12 px wide, across the whole knob
constexpr float kOctagonR = 16.f;         // KnobStyle::Octagon cap (circumradius) on a kChunkyKnobR skirt
constexpr float kOctagonScallop = 0.86f;  // side control point at this share of the mid-side distance (1 = straight)
constexpr float kTickInner = 22.f, kTickOuter = 26.f, kTickOuterEnd = 28.f;
constexpr float kKnobMinDeg = -135.f, kKnobMaxDeg = 135.f;

// Tuner
constexpr float kNoteX = 94.f, kNoteY = 175.5f + kHeadShift, kNoteR = 24.f;
constexpr int kCoarseLamps = 15, kFineLamps = 9;
constexpr float kPitchCentreX = kPitchGroup.x + kPitchGroup.w / 2.f;
// Rows centred in the group below its label band (2026-11-24: they sat 7 px high).
constexpr float kCoarseX0 = kPitchCentreX - 130.5f, kCoarseX1 = kPitchCentreX + 130.5f, kCoarseY = 169.f + kHeadShift;
constexpr float kFineX0 = kPitchCentreX - 60.f, kFineX1 = kPitchCentreX + 60.f, kFineY = 194.f + kHeadShift;
constexpr float kCoarseTickTop = kCoarseY - 18.f; // the scale ticks above the coarse row
constexpr float kCoarseRangeCents = 50.f, kFineRangeCents = 10.f;

// Cabinet badges (Brand.h kBadge): the name plate, a round emblem, or the emblem with the plate
// under it. Centred: the group sits kBadgeLift above the grille's middle.
constexpr float kRoundBadgeR = 36.f; // top left: 18 px from the grille's top and left edges; or centred
constexpr float kBadgeGap = 10.f, kPlateW = 150.f, kPlateH = 32.f, kBadgeLift = 14.f;
constexpr float kGrillMidY = (274.f + kHeadShift + 470.f) / 2.f;
constexpr bool kBadgeWithPlate = brand::kBadge == brand::Badge::CrestAndName;
constexpr float kBadgeGroupH = 2.f * kRoundBadgeR + (kBadgeWithPlate ? kBadgeGap + kPlateH : 0.f);
constexpr float kRoundBadgeX = brand::kBadgeCentred ? kWidth / 2.f : 26.f + 18.f + kRoundBadgeR;
constexpr float kRoundBadgeY = brand::kBadgeCentred ? kGrillMidY - kBadgeLift - kBadgeGroupH / 2.f + kRoundBadgeR
                                                    : 274.f + kHeadShift + 18.f + kRoundBadgeR;
const IRECT kBadge = kBadgeWithPlate
                       ? IRECT(kWidth / 2.f - kPlateW / 2.f, kRoundBadgeY + kRoundBadgeR + kBadgeGap,
                               kWidth / 2.f + kPlateW / 2.f, kRoundBadgeY + kRoundBadgeR + kBadgeGap + kPlateH)
                       : IRECT(335.f, 356.f, 485.f, 388.f);

inline IRECT groupRect(const Group& g) { return IRECT(g.x, kGroupTop, g.x + g.w, kGroupBottom); }
inline IRECT bandRect(const Group& g) { return IRECT(g.x + 1.f, kBandTop, g.x + g.w - 1.f, kBandBottom); }
// Area a single knob/switch control occupies: its label band slot plus the control below.
inline IRECT controlRect(float cx, float halfWidth = kKnobHalfWidth) { return IRECT(cx - halfWidth, kBandTop, cx + halfWidth, kGroupBottom); }
} // namespace layout

} // namespace celestial::ui
