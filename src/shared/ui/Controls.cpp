#include "Controls.h"

#include "TextEntryStyle.h"
#include "Theme.h"

#include "IGraphics.h"
#include "celestial/PitchDetector.h"

#include <algorithm>
#include <chrono>
#include <cmath>

using namespace iplug;
using namespace iplug::igraphics;

namespace celestial::ui {

namespace {
constexpr float kDegToRad = 3.14159265f / 180.f;

void drawBandText(IGraphics& g, float cx, const char* text)
{
  const IText t(11.f, color::kBandText, font::kLabel, EAlign::Center, EVAlign::Middle);
  g.DrawText(t, text, IRECT(cx - 36.f, layout::kBandTop, cx + 36.f, layout::kBandBottom));
}
} // namespace

// ---- AmpKnob -------------------------------------------------------------------------------

AmpKnob::AmpKnob(float centreX, int paramIdx, const char* label)
: IKnobControlBase(layout::controlRect(centreX), paramIdx, EDirection::Vertical, 4.0)
, mCentreX(centreX)
, mLabel(label)
{
  mHideCursorOnDrag = true;
  // Style of the value entry box (double-click).
  mText = IText(12.f, color::kLampAmber, font::kLabel, EAlign::Center, EVAlign::Middle);
  mText.mTextEntryBGColor = color::kBand; // same colour as the label band
  mText.mTextEntryFGColor = color::kBandText; // selected text is dark: styleTextEntrySelection()
  DisablePrompt(false); // iPlug2 disables value entry on controls by default
}

void AmpKnob::OnMouseDown(float x, float y, const IMouseMod& mod)
{
  if (mod.R)
  {
    SetValueToDefault(); // right-click: back to noon / 0 dB
    return;
  }
  IKnobControlBase::OnMouseDown(x, y, mod);
}

void AmpKnob::OnMouseDblClick(float, float, const IMouseMod&)
{
  // Double-click: type a value (e.g. 6.5, or -3 for dB knobs) in the label band above the knob,
  // where the value is shown on hover.
  GetUI()->HideMouseCursor(false); // the first click of the double-click started a drag
  PromptUserInput(IRECT(mCentreX - 34.f, layout::kBandTop, mCentreX + 34.f, layout::kBandBottom), 0);
  styleTextEntrySelection(GetUI()->GetWindow());
}

void AmpKnob::OnMouseOver(float x, float y, const IMouseMod& mod)
{
  IKnobControlBase::OnMouseOver(x, y, mod);
  SetDirty(false);
}

void AmpKnob::OnMouseOut()
{
  IKnobControlBase::OnMouseOut();
  SetDirty(false);
}

void AmpKnob::Draw(IGraphics& g)
{
  // Label, or the value while the user is touching the knob.
  if ((mMouseIsOver || mMouseDown) && GetParam())
  {
    WDL_String value;
    GetParam()->GetDisplayWithLabel(value);
    drawBandText(g, mCentreX, value.Get());
  }
  else
  {
    drawBandText(g, mCentreX, mLabel.c_str());
  }

  const float deg = layout::kKnobMinDeg + float(GetValue()) * (layout::kKnobMaxDeg - layout::kKnobMinDeg);
  const float a = deg * kDegToRad;
  IStrokeOptions round;
  round.mCapOption = ELineCap::Round;

  if constexpr (brand::kKnobStyle == brand::KnobStyle::Chunky)
  {
    // Seen from above: a round black base and, on top of it, a thick raised grip bar across the
    // whole diameter that turns with the value, a white line along its pointer half. Shadows and
    // the sides peeking out below give it height (light from the upper left).
    using namespace layout;
    const float cx = mCentreX, cy = kControlY - 1.5f, r = kChunkyKnobR;
    g.FillCircle(COLOR_BLACK.WithOpacity(0.5f), cx + 1.f, cy + 4.f, r); // clears the scale ticks
    g.FillCircle(IColor(255, 0x04, 0x04, 0x05), cx, cy + 2.5f, r);
    g.DrawCircle(IColor(255, 0x22, 0x22, 0x24), cx, cy + 2.5f, r, nullptr, 1.f);
    g.PathCircle(cx, cy, r);
    g.PathFill(IPattern::CreateRadialGradient(cx - r * 0.4f, cy - r * 0.5f, r * 1.5f,
                                              {{IColor(255, 0x2a, 0x2a, 0x2d), 0.f}, {IColor(255, 0x0c, 0x0c, 0x0d), 1.f}}));
    g.DrawCircle(COLOR_WHITE.WithOpacity(0.10f), cx, cy, r - 0.5f, nullptr, 1.f);

    // The bar, drawn upright (pointer end up) and rotated into place.
    const float halfLen = r - 1.f, halfW = kChunkyBarHalfWidth; // lifted top stays inside the scale ticks
    const IRECT bar(-halfW, -halfLen, halfW, halfLen);
    auto barPath = [&](float dx, float dy, float lift) {
      g.PathTransformSave();
      g.PathTransformTranslate(cx + dx, cy + dy - lift);
      g.PathTransformRotate(deg);
      g.PathRoundRect(bar, 1.f); // square ends, just the sharp corners softened
    };
    barPath(1.5f, 3.f, 0.f); // shadow on the base
    g.PathFill(COLOR_BLACK.WithOpacity(0.55f));
    g.PathTransformRestore();
    barPath(0.f, 0.f, 0.f);  // side of the bar
    g.PathFill(IColor(255, 0x03, 0x03, 0x03));
    g.PathTransformRestore();
    barPath(0.f, 0.f, 2.5f); // top of the bar
    g.PathFill(IColor(255, 0x1f, 0x1f, 0x22));
    g.PathTransformRestore();

    // Top face details in the bar's own coordinates.
    g.PathTransformSave();
    g.PathTransformTranslate(cx, cy - 2.5f);
    g.PathTransformRotate(deg);
    g.PathMoveTo(-halfW + 1.2f, -halfLen + halfW);
    g.PathLineTo(-halfW + 1.2f, halfLen - halfW);
    g.PathStroke(COLOR_WHITE.WithOpacity(0.16f), 1.f); // lit edge
    g.PathMoveTo(0.f, -1.f);
    g.PathLineTo(0.f, -halfLen + 3.f);
    g.PathStroke(color::kPointer, 2.6f, round);
    g.PathTransformRestore();
    return;
  }

  if constexpr (brand::kKnobStyle == brand::KnobStyle::Octagon)
  {
    // Seen from above: a round black skirt and, on top of it, a raised octagonal cap with concave
    // (scalloped) sides that turns with the value, a white line on it towards one corner. Light from
    // the upper left: each scalloped side is lit by how much it faces the light.
    using namespace layout;
    const float cx = mCentreX, cy = kControlY - 1.5f, r = kChunkyKnobR, ro = kOctagonR;
    g.FillCircle(COLOR_BLACK.WithOpacity(0.5f), cx + 1.f, cy + 4.f, r); // clears the scale ticks
    g.FillCircle(IColor(255, 0x04, 0x04, 0x05), cx, cy + 2.5f, r);
    g.PathCircle(cx, cy, r);
    g.PathFill(IPattern::CreateRadialGradient(cx - r * 0.4f, cy - r * 0.5f, r * 1.5f,
                                              {{IColor(255, 0x26, 0x26, 0x29), 0.f}, {IColor(255, 0x0b, 0x0b, 0x0c), 1.f}}));
    g.DrawCircle(COLOR_WHITE.WithOpacity(0.10f), cx, cy, r - 0.5f, nullptr, 1.f);

    float vx[8], vy[8];
    for (int k = 0; k < 8; ++k)
    {
      const float va = (deg + 45.f * k) * kDegToRad;
      vx[k] = ro * std::sin(va);
      vy[k] = -ro * std::cos(va);
    }
    // Each side is a quadratic curve whose control point is pulled in towards the centre.
    auto ctrl = [&](int k, float& qx, float& qy) {
      const int n = (k + 1) % 8;
      qx = 0.5f * (vx[k] + vx[n]) * kOctagonScallop;
      qy = 0.5f * (vy[k] + vy[n]) * kOctagonScallop;
    };
    auto octagon = [&](float dx, float dy) {
      g.PathMoveTo(cx + dx + vx[0], cy + dy + vy[0]);
      for (int k = 0; k < 8; ++k)
      {
        const int n = (k + 1) % 8;
        float qx, qy;
        ctrl(k, qx, qy);
        g.PathQuadraticBezierTo(cx + dx + qx, cy + dy + qy, cx + dx + vx[n], cy + dy + vy[n]);
      }
      g.PathClose();
    };
    constexpr float kLift = 2.5f;
    octagon(1.5f, 3.f);
    g.PathFill(COLOR_BLACK.WithOpacity(0.55f)); // shadow on the skirt
    octagon(0.f, 0.f);
    g.PathFill(IColor(255, 0x03, 0x03, 0x03));   // side of the cap
    octagon(0.f, -kLift);
    g.PathFill(IColor(255, 0x1c, 0x1c, 0x1f));   // top of the cap
    for (int k = 0; k < 8; ++k)
    {
      const int n = (k + 1) % 8;
      const float ex = vx[n] - vx[k], ey = vy[n] - vy[k];
      const float len = std::sqrt(ex * ex + ey * ey);
      const float nx = ey / len, ny = -ex / len;               // outward normal (clockwise vertices)
      const float lit = std::max(0.f, -0.6f * nx - 0.8f * ny); // light from the upper left
      float qx, qy;
      ctrl(k, qx, qy);
      g.PathMoveTo(cx + vx[k], cy - kLift + vy[k]);
      g.PathQuadraticBezierTo(cx + qx, cy - kLift + qy, cx + vx[n], cy - kLift + vy[n]);
      g.PathStroke(COLOR_WHITE.WithOpacity(0.04f + 0.30f * lit), 1.2f);
    }
    g.PathMoveTo(cx + 3.f * std::sin(a), cy - kLift - 3.f * std::cos(a));
    g.PathLineTo(cx + (ro - 2.5f) * std::sin(a), cy - kLift - (ro - 2.5f) * std::cos(a));
    g.PathStroke(color::kPointer, 2.6f, round);
    return;
  }

  const float cx = mCentreX, cy = layout::kControlY, r = layout::kKnobR;
  g.FillCircle(color::kKnob, cx, cy, r);

  // Knurled skirt: short radial ridges around the edge.
  for (int i = 0; i < 40; ++i)
  {
    const float a = i * 9.f * kDegToRad;
    g.DrawLine(color::kKnobKnurl, cx + (r - 3.f) * std::sin(a), cy - (r - 3.f) * std::cos(a), cx + (r - 0.5f) * std::sin(a),
               cy - (r - 0.5f) * std::cos(a), nullptr, 1.4f);
  }
  g.FillCircle(color::kKnobCap, cx, cy, 11.f);
  g.DrawCircle(IColor(255, 0x2e, 0x2e, 0x2e), cx, cy, 11.f, nullptr, 1.f);

  g.PathMoveTo(cx + 8.f * std::sin(a), cy - 8.f * std::cos(a));
  g.PathLineTo(cx + (r - 1.5f) * std::sin(a), cy - (r - 1.5f) * std::cos(a));
  g.PathStroke(color::kPointer, 2.8f, round);
}

// ---- ToggleSwitch --------------------------------------------------------------------------

ToggleSwitch::ToggleSwitch(float centreX, int paramIdx, const char* label, const IColor& lampColor)
: ISwitchControlBase(layout::controlRect(centreX, layout::kSwitchHalfWidth), paramIdx)
, mCentreX(centreX)
, mLabel(label)
, mLampColor(lampColor)
{
}

void ToggleSwitch::OnMouseDown(float x, float y, const IMouseMod& mod)
{
  if (mod.R)
    return; // right-click does nothing on switches (the host context menu is disabled)
  ISwitchControlBase::OnMouseDown(x, y, mod);
}

void ToggleSwitch::Draw(IGraphics& g)
{
  drawBandText(g, mCentreX, mLabel.c_str());

  // Chrome bat-handle toggle seen from the front: a double round polished washer (the outer one
  // finely knurled, the inner one with a small notch at 12 o'clock), a large hole with the lever's chrome ball base inside, and a bat lever that widens
  // towards its rounded end, pointing up (on) or down (off). Polished chrome: mostly bright, with
  // hard dark bands (reflections) and sharp specular streaks. Light: upper left.
  using namespace layout;
  const bool on = GetValue() > 0.5;
  const float cx = mCentreX, cy = kControlY + kToggleOffsetY;
  const float dir = on ? -1.f : 1.f;
  const float R = kToggleWasherR;
  const IColor chromeHi(255, 0xff, 0xff, 0xff), chromeLight(255, 0xe4, 0xe7, 0xeb), chromeMid(255, 0xa8, 0xad, 0xb4),
    chromeDark(255, 0x55, 0x59, 0x60), chromeEdge(255, 0x2a, 0x2c, 0x30);

  // Washer: bright polished ring.
  g.FillCircle(COLOR_BLACK.WithOpacity(0.5f), cx + 1.5f, cy + 2.5f, R + 0.5f);
  g.PathCircle(cx, cy, R);
  g.PathFill(IPattern::CreateLinearGradient(cx - R, cy - R, cx + R, cy + R,
                                            {{chromeHi, 0.f}, {chromeLight, 0.25f}, {chromeMid, 0.5f}, {chromeHi, 0.68f},
                                             {chromeLight, 0.85f}, {chromeMid, 1.f}}));
  g.DrawCircle(chromeEdge, cx, cy, R, nullptr, 1.f);
  // Barely visible knurling on the outer washer's rim.
  for (int k = 0; k < 48; ++k)
  {
    const float a = k * 7.5f * kDegToRad, sa = std::sin(a), ca = std::cos(a);
    g.DrawLine((k % 2 ? COLOR_BLACK : COLOR_WHITE).WithOpacity(0.16f), cx + (R - 2.2f) * sa, cy - (R - 2.2f) * ca,
               cx + (R - 0.6f) * sa, cy - (R - 0.6f) * ca, nullptr, 0.8f);
  }
  // Inner washer on top of it, with a small notch at 12 o'clock.
  const float ri = R * kToggleInnerWasherRatio;
  g.FillCircle(COLOR_BLACK.WithOpacity(0.35f), cx + 0.8f, cy + 1.2f, ri);
  g.PathCircle(cx, cy, ri);
  g.PathFill(IPattern::CreateLinearGradient(cx - ri, cy - ri, cx + ri, cy + ri,
                                            {{chromeHi, 0.f}, {chromeLight, 0.3f}, {chromeMid, 0.55f}, {chromeHi, 0.75f},
                                             {chromeMid, 1.f}}));
  g.DrawCircle(chromeEdge.WithOpacity(0.8f), cx, cy, ri, nullptr, 0.8f);
  g.DrawCircle(COLOR_WHITE.WithOpacity(0.8f), cx, cy, ri - 1.f, nullptr, 0.6f);
  g.DrawLine(chromeEdge, cx, cy - ri + 0.4f, cx, cy - ri + 2.8f, nullptr, 1.3f);
  // Raised lip around the hole, lit from the opposite side (it faces inwards).
  const float rl = R * kToggleHoleRatio + 1.6f;
  g.PathCircle(cx, cy, rl);
  g.PathFill(IPattern::CreateLinearGradient(cx - rl, cy - rl, cx + rl, cy + rl,
                                            {{chromeMid, 0.f}, {chromeLight, 0.6f}, {chromeHi, 1.f}}));
  // The hole, and the ball base of the lever inside it.
  const float rh = R * kToggleHoleRatio;
  g.PathCircle(cx, cy, rh);
  g.PathFill(IPattern::CreateRadialGradient(cx, cy, rh, {{IColor(255, 0x0c, 0x0c, 0x0e), 0.f}, {IColor(255, 0x26, 0x27, 0x2a), 1.f}}));
  const float rb = rh * 0.72f;
  g.PathCircle(cx, cy, rb);
  g.PathFill(IPattern::CreateRadialGradient(cx - rb * 0.35f, cy - rb * 0.4f, rb * 1.3f,
                                            {{chromeHi, 0.f}, {chromeLight, 0.35f}, {chromeDark, 0.8f}, {chromeEdge, 1.f}}));

  // Lever outline: half-width wB at the pivot, wT at the start of the rounded end.
  const float len = kToggleLeverLen, wB = kToggleLeverBase, wT = kToggleLeverTip;
  const float tipY = cy + dir * len, endY = tipY + dir * wT * 1.05f;
  auto lever = [&](float dx, float dy) {
    g.PathMoveTo(cx + dx - wB, cy + dy);
    g.PathLineTo(cx + dx - wT, tipY + dy);
    g.PathQuadraticBezierTo(cx + dx - wT, endY + dy, cx + dx, endY + dy);
    g.PathQuadraticBezierTo(cx + dx + wT, endY + dy, cx + dx + wT, tipY + dy);
    g.PathLineTo(cx + dx + wB, cy + dy);
    g.PathClose();
  };
  lever(2.5f, 2.5f); // shadow on the panel
  g.PathFill(COLOR_BLACK.WithOpacity(0.4f));
  lever(0.f, 0.f);
  g.PathFill(IPattern::CreateLinearGradient(cx - wT, cy, cx + wT, cy,
                                            {{chromeDark, 0.f}, {chromeLight, 0.1f}, {chromeHi, 0.22f}, {chromeHi, 0.34f},
                                             {chromeLight, 0.46f}, {chromeDark, 0.58f}, {chromeMid, 0.7f},
                                             {chromeHi, 0.86f}, {chromeMid, 1.f}}));
  lever(0.f, 0.f);
  g.PathStroke(IColor(255, 0x2e, 0x30, 0x34), 0.8f);
  // Specular streak along the lit side, and a glint on the rounded end.
  IStrokeOptions roundCap;
  roundCap.mCapOption = ELineCap::Round;
  g.PathMoveTo(cx - wB * 0.4f, cy + dir * 3.f);
  g.PathLineTo(cx - wT * 0.4f, tipY);
  g.PathStroke(COLOR_WHITE, 1.4f, roundCap);
  g.PathMoveTo(cx + wB * 0.55f, cy + dir * 4.f);
  g.PathLineTo(cx + wT * 0.6f, tipY);
  g.PathStroke(COLOR_WHITE.WithOpacity(0.6f), 0.8f, roundCap);
  g.FillCircle(COLOR_WHITE, cx - wT * 0.35f, endY - dir * 2.2f, 1.5f);
  // Glint on the ball where the lever leaves it.
  g.FillCircle(COLOR_WHITE.WithOpacity(0.9f), cx - rb * 0.4f, cy - rb * 0.45f, 1.3f);

  g.FillCircle(on ? mLampColor : color::kLampOff, cx, kControlY + kLampY, 3.5f);

}

// ---- LevelMeter ----------------------------------------------------------------------------

namespace {
double nowSeconds()
{
  using namespace std::chrono;
  return duration<double>(steady_clock::now().time_since_epoch()).count();
}
} // namespace

LevelMeter::LevelMeter(const IRECT& bounds, std::function<float()> readPeak)
: IControl(bounds)
, mReadPeak(std::move(readPeak))
{
  mLastPoll = nowSeconds();
}

bool LevelMeter::IsDirty()
{
  using namespace layout;
  const double now = nowSeconds();
  const float dt = float(std::min(now - mLastPoll, 0.25));
  mLastPoll = now;

  const float peak = mReadPeak ? mReadPeak() : 0.f;
  const float peakDb = peak > 1e-6f ? 20.f * std::log10(peak) : -120.f;
  mLevelDb = std::max(peakDb, mLevelDb - kMeterFallDbPerSec * dt);
  if (peakDb >= kMeterClipDb)
    mClipUntil = now + kMeterClipHoldSec;

  int lit = 0;
  while (lit < kMeterSegments && mLevelDb >= kMeterDb[lit])
    ++lit;
  const bool clip = now < mClipUntil;
  const bool changed = lit != mLit || clip != mClipShown || IControl::IsDirty();
  mLit = lit;
  mClipShown = clip;
  return changed;
}

void LevelMeter::OnMouseDown(float, float, const IMouseMod&)
{
  mClipUntil = 0.0;
  SetDirty(false);
}

namespace {
void drawLamp(IGraphics& g, float x, float y, float r, const IColor& c, bool on)
{
  if (on)
  {
    g.FillCircle(c.WithOpacity(0.22f), x, y, r + 2.2f); // glow
    g.FillCircle(c, x, y, r);
    g.FillCircle(COLOR_WHITE.WithOpacity(0.55f), x - r * 0.35f, y - r * 0.35f, r * 0.35f);
  }
  else
  {
    g.FillCircle(IColor(255, 0x1c, 0x1d, 0x20), x, y, r);
    g.FillCircle(COLOR_WHITE.WithOpacity(0.08f), x - r * 0.35f, y - r * 0.35f, r * 0.35f);
  }
  g.DrawCircle(IColor(255, 0x45, 0x48, 0x4e), x, y, r, nullptr, 0.8f);
}
} // namespace

void LevelMeter::Draw(IGraphics& g)
{
  using namespace layout;
  // Recessed strip, like the preset field.
  g.FillRoundRect(color::kStrip, mRECT, 3.f);
  g.DrawRoundRect(color::kGroupLine, mRECT, 3.f, nullptr, 1.f);

  const float y = mRECT.MH();
  const float x0 = mRECT.L + kMeterPad, x1 = mRECT.R - kMeterPad;
  const float pitch = (x1 - x0) / kMeterSegments; // kMeterSegments + 1 evenly spaced lamps
  for (int i = 0; i < kMeterSegments; ++i)
  {
    const IColor& c = kMeterDb[i] >= kMeterRedDb ? color::kLampRed
                      : kMeterDb[i] >= kMeterAmberDb ? color::kLampAmber : color::kLampGreen;
    drawLamp(g, x0 + pitch * i, y, kMeterLampR, c, i < mLit);
  }
  drawLamp(g, x1, y, kMeterLampR, color::kLampRed, mClipShown); // the last lamp: clip
}

// ---- TunerDisplay --------------------------------------------------------------------------

TunerDisplay::TunerDisplay(const IRECT& bounds, std::function<TunerReading()> read)
: IControl(bounds)
, mRead(std::move(read))
{
  mIgnoreMouse = true;
}

void TunerDisplay::Hide(bool hide)
{
  IControl::Hide(hide);
  if (!hide)
  {
    mNote = -1;
    mFramesSinceValid = 1000;
  }
}

void TunerDisplay::Draw(IGraphics& g)
{
  using namespace layout;
  const TunerReading reading = mRead ? mRead() : TunerReading{};

  if (reading.valid && reading.hz > 0.f)
  {
    const NoteInfo n = noteFromHz(reading.hz);
    // Smooth the lamps; jump straight there when the note changes.
    mCents = (n.pitchClass == mNote && mFramesSinceValid < 10) ? mCents + 0.35f * (n.cents - mCents) : n.cents;
    mNote = n.pitchClass;
    mFramesSinceValid = 0;
  }
  else
  {
    ++mFramesSinceValid;
  }
  const bool showing = mNote >= 0 && mFramesSinceValid < 40; // hold the last note ~0.7 s

  // Note window.
  if (showing)
    g.DrawText(IText(28.f, color::kLampAmber, font::kLogo, EAlign::Center, EVAlign::Middle), pitchClassName(mNote),
               IRECT(kNoteX - kNoteR, kNoteY - kNoteR, kNoteX + kNoteR, kNoteY + kNoteR));

  // Coarse row.
  const int centre = kCoarseLamps / 2;
  const int lit = showing ? std::clamp(int(std::lround(centre + mCents / kCoarseRangeCents * centre)), 0, kCoarseLamps - 1) : -1;
  for (int i = 0; i < kCoarseLamps; ++i)
  {
    const float x = kCoarseX0 + (kCoarseX1 - kCoarseX0) * i / (kCoarseLamps - 1);
    const float r = i == centre ? 8.5f : 7.f;
    const bool on = i == lit || (i == centre && showing && std::fabs(mCents) < 3.5f);
    const int dist = std::abs(i - centre);
    const IColor lamp = dist == 0 ? color::kLampGreen : (dist <= 2 ? color::kLampAmber : color::kLampRed);
    g.FillCircle(on ? lamp : color::kTunerLampOff, x, kCoarseY, r);
    g.DrawCircle(color::kTunerLampRim, x, kCoarseY, r, nullptr, 1.f);
  }

  // Fine row: only when close to the note.
  const int fineCentre = kFineLamps / 2;
  const int fineLit = (showing && std::fabs(mCents) <= kFineRangeCents)
                        ? std::clamp(int(std::lround(fineCentre + mCents / kFineRangeCents * fineCentre)), 0, kFineLamps - 1)
                        : -1;
  for (int i = 0; i < kFineLamps; ++i)
  {
    const float x = kFineX0 + (kFineX1 - kFineX0) * i / (kFineLamps - 1);
    const IRECT lampRect(x - 5.f, kFineY, x + 5.f, kFineY + 6.f);
    const IColor lamp = i == fineCentre ? color::kLampGreen : color::kLampAmber;
    g.FillRoundRect(i == fineLit ? lamp : color::kTunerLampOff, lampRect, 2.f);
    g.DrawRoundRect(color::kTunerLampRim, lampRect, 2.f, nullptr, 1.f);
  }
}

// ---- PresetSelector ------------------------------------------------------------------------

PresetSelector::PresetSelector(const IRECT& bounds, PresetCallbacks callbacks)
: IControl(bounds)
, mCb(std::move(callbacks))
{
}

PresetRef PresetSelector::current() const
{
  if (const int f = mCb.matchingFactory(); f >= 0)
    return {PresetRef::kFactory, f};
  if (const int u = mCb.matchingUser(); u >= 0)
    return {PresetRef::kUser, u};
  if (mLastKind == PresetRef::kFactory)
    return {PresetRef::kFactory, mLastFactory};
  if (mLastKind == PresetRef::kUser)
    if (const int idx = mCb.userIndexOf(mLastUserName); idx >= 0)
      return {PresetRef::kUser, idx};
  return {};
}

void PresetSelector::remember(PresetRef ref)
{
  mLastKind = ref.kind;
  mLastFactory = ref.kind == PresetRef::kFactory ? ref.idx : -1;
  mLastUserName = ref.kind == PresetRef::kUser ? nameOf(ref) : std::string();
}

bool PresetSelector::isEdited() const
{
  return mCb.matchingFactory() < 0 && mCb.matchingUser() < 0;
}

std::string PresetSelector::nameOf(PresetRef ref) const
{
  if (ref.kind == PresetRef::kFactory && ref.idx < mCb.factoryCount())
    return mCb.factoryName(ref.idx);
  if (ref.kind == PresetRef::kUser && ref.idx < mCb.userCount())
    return mCb.userName(ref.idx);
  return {};
}

void PresetSelector::Draw(IGraphics& g)
{
  const IRECT& r = mRECT;
  g.FillRoundRect(color::kStrip, r, 3.f);
  g.DrawRoundRect(color::kPanelFrame.WithOpacity(mMouseIsOver ? 1.f : 0.7f), r, 3.f, nullptr, 1.f);

  // Arrows as small chevrons.
  const float cy = r.MH();
  const IColor arrow = color::kSilver;
  g.DrawLine(arrow, r.L + 11.f, cy - 4.f, r.L + 7.f, cy, nullptr, 1.4f);
  g.DrawLine(arrow, r.L + 7.f, cy, r.L + 11.f, cy + 4.f, nullptr, 1.4f);
  g.DrawLine(arrow, r.R - 11.f, cy - 4.f, r.R - 7.f, cy, nullptr, 1.4f);
  g.DrawLine(arrow, r.R - 7.f, cy, r.R - 11.f, cy + 4.f, nullptr, 1.4f);

  mShown = displayText();
  g.DrawText(IText(12.f, color::kLampAmber, font::kLabel, EAlign::Center, EVAlign::Middle), mShown.c_str(),
             r.GetReducedFromLeft(kArrowWidth).GetReducedFromRight(kArrowWidth));
}

std::string PresetSelector::displayText() const
{
  const int factory = mCb.matchingFactory();
  const int user = factory < 0 ? mCb.matchingUser() : -1;
  if (factory >= 0)
    return mCb.factoryName(factory);
  if (user >= 0)
    return mCb.userName(user);
  const std::string last = nameOf(current());
  return last.empty() ? std::string("Custom") : last + " *";
}

bool PresetSelector::IsDirty()
{
  return IControl::IsDirty() || displayText() != mShown;
}

void PresetSelector::choose(PresetRef ref)
{
  if (ref.kind == PresetRef::kFactory && ref.idx >= 0 && ref.idx < mCb.factoryCount())
    mCb.applyFactory(ref.idx);
  else if (ref.kind == PresetRef::kUser && ref.idx >= 0 && ref.idx < mCb.userCount())
    mCb.applyUser(ref.idx);
  else
    return;
  remember(ref);
  SetDirty(false);
}

void PresetSelector::step(int delta)
{
  // One combined list: factory presets, then user presets.
  const int nf = mCb.factoryCount(), nu = mCb.userCount(), n = nf + nu;
  if (n == 0)
    return;
  const PresetRef cur = current();
  int flat = cur.kind == PresetRef::kFactory ? cur.idx : cur.kind == PresetRef::kUser ? nf + cur.idx : (delta > 0 ? -1 : 0);
  flat = ((flat + delta) % n + n) % n;
  choose(flat < nf ? PresetRef{PresetRef::kFactory, flat} : PresetRef{PresetRef::kUser, flat - nf});
}

void PresetSelector::save()
{
  const PresetRef cur = current();
  if (cur.kind == PresetRef::kUser && mCb.saveUser(cur.idx))
    remember(cur);
}

void PresetSelector::startSaveAs()
{
  const PresetRef cur = current();
  const std::string suggestion = cur.kind == PresetRef::kUser ? nameOf(cur) : std::string("My Preset");
  IText entry(12.f, color::kLampAmber, font::kLabel, EAlign::Center, EVAlign::Middle);
  entry.mTextEntryBGColor = color::kTolexHi;
  entry.mTextEntryFGColor = color::kLabel; // selected text is dark: styleTextEntrySelection()
  GetUI()->CreateTextEntry(*this, entry, mRECT.GetReducedFromLeft(kArrowWidth).GetReducedFromRight(kArrowWidth),
                           suggestion.c_str());
  styleTextEntrySelection(GetUI()->GetWindow());
}

void PresetSelector::OnTextEntryCompletion(const char* str, int)
{
  if (!str || !*str)
    return;
  const int idx = mCb.saveAs(str);
  if (idx >= 0)
    remember({PresetRef::kUser, idx});
  SetDirty(false);
}

void PresetSelector::OnMouseDown(float x, float y, const IMouseMod& mod)
{
  if (x < mRECT.L + kArrowWidth)
    step(-1);
  else if (x > mRECT.R - kArrowWidth)
    step(+1);
  else if (mMenu)
    mMenu->open();
}

void PresetSelector::OnMouseOver(float x, float y, const IMouseMod& mod)
{
  IControl::OnMouseOver(x, y, mod);
  SetDirty(false);
}

void PresetSelector::OnMouseOut()
{
  IControl::OnMouseOut();
  SetDirty(false);
}

// ---- PresetMenu ----------------------------------------------------------------------------

namespace {
constexpr float kRowH = 20.f, kHeaderH = 18.f, kSeparatorH = 7.f, kMenuPad = 4.f;
}

PresetMenu::PresetMenu(const IRECT& windowBounds, const IRECT& anchor, PresetSelector& selector)
: IControl(windowBounds)
, mAnchor(anchor)
, mSelector(selector)
{
  Hide(true);
}

float PresetMenu::rowHeight(const Row& r) const
{
  return r.type == Row::kSeparator ? kSeparatorH : r.type == Row::kHeader ? kHeaderH : kRowH;
}

float PresetMenu::contentHeight() const
{
  float h = 2.f * kMenuPad;
  for (const Row& r : mRows)
    h += rowHeight(r);
  return h;
}

void PresetMenu::open()
{
  const PresetCallbacks& cb = mSelector.callbacks();
  const PresetRef cur = mSelector.current();
  mRows.clear();
  mRows.push_back({Row::kHeader, "FACTORY"});
  for (int i = 0; i < cb.factoryCount(); ++i)
    mRows.push_back({Row::kPreset, cb.factoryName(i), {PresetRef::kFactory, i}});
  mRows.push_back({Row::kSeparator, ""});
  mRows.push_back({Row::kHeader, "SAVED"});
  if (cb.userCount() == 0)
    mRows.push_back({Row::kNote, "No saved presets yet", {}, 0, false});
  for (int i = 0; i < cb.userCount(); ++i)
    mRows.push_back({Row::kPreset, cb.userName(i), {PresetRef::kUser, i}});
  mRows.push_back({Row::kSeparator, ""});
  const bool canSave = cur.kind == PresetRef::kUser && mSelector.isEdited();
  mRows.push_back({Row::kAction, "Save", {}, 1, canSave});
  mRows.push_back({Row::kAction, "Save as\xE2\x80\xA6", {}, 2, true});

  // Drop down from the field; keep inside the window, scroll if it doesn't fit.
  const float top = mAnchor.B + 2.f;
  const float maxBottom = mRECT.B - 6.f;
  const float height = std::min(contentHeight(), maxBottom - top);
  mPanel = IRECT(mAnchor.L, top, mAnchor.R, top + height);
  mScroll = 0.f;
  mHover = -1;
  Hide(false);
}

void PresetMenu::close()
{
  Hide(true);
  if (GetUI())
    GetUI()->SetAllControlsDirty();
}

IRECT PresetMenu::rowRect(int i) const
{
  float y = mPanel.T + kMenuPad - mScroll;
  for (int k = 0; k < i; ++k)
    y += rowHeight(mRows[k]);
  return IRECT(mPanel.L + kMenuPad, y, mPanel.R - kMenuPad, y + rowHeight(mRows[i]));
}

int PresetMenu::rowAt(float x, float y) const
{
  if (!mPanel.Contains(x, y))
    return -1;
  for (int i = 0; i < int(mRows.size()); ++i)
    if (rowRect(i).Contains(x, y))
      return i;
  return -1;
}

void PresetMenu::Draw(IGraphics& g)
{
  // Shadow and panel.
  g.FillRoundRect(COLOR_BLACK.WithOpacity(0.45f), mPanel.GetTranslated(3.f, 4.f), 4.f);
  g.FillRoundRect(color::kPanel, mPanel, 4.f);
  g.DrawRoundRect(color::kPanelFrame, mPanel, 4.f, nullptr, 1.f);

  const PresetRef cur = mSelector.current();
  g.PathClipRegion(mPanel.GetPadded(-1.f)); // half-scrolled rows must not spill out of the panel
  const IText header(9.5f, color::kLabelDim, font::kLabel, EAlign::Near, EVAlign::Middle);
  const IText item(12.f, color::kLabel, font::kLabel, EAlign::Near, EVAlign::Middle);
  for (int i = 0; i < int(mRows.size()); ++i)
  {
    const Row& row = mRows[i];
    const IRECT r = rowRect(i);
    if (r.B < mPanel.T + 1.f || r.T > mPanel.B - 1.f)
      continue; // scrolled out of view
    switch (row.type)
    {
      case Row::kHeader:
        g.DrawText(header, row.text.c_str(), r.GetReducedFromLeft(6.f).GetVShifted(1.f));
        break;
      case Row::kSeparator:
        g.DrawLine(color::kGroupLine, r.L + 4.f, r.MH(), r.R - 4.f, r.MH());
        break;
      case Row::kNote:
        g.DrawText(item.WithFGColor(color::kLabelDim.WithOpacity(0.7f)), row.text.c_str(), r.GetReducedFromLeft(16.f));
        break;
      case Row::kPreset:
      case Row::kAction:
      {
        const bool selected = row.type == Row::kPreset && row.ref == cur;
        if (i == mHover && row.enabled)
          g.FillRoundRect(color::kTolexHi, r, 3.f);
        IColor c = row.type == Row::kAction ? color::kSilver : (selected ? color::kLampAmber : color::kLabel);
        if (!row.enabled)
          c = color::kLabelDim.WithOpacity(0.5f);
        if (selected)
          g.FillCircle(color::kLampAmber, r.L + 8.f, r.MH(), 2.2f);
        g.DrawText(item.WithFGColor(c), row.text.c_str(), r.GetReducedFromLeft(16.f));
        break;
      }
    }
  }
  g.PathClipRegion();
}

void PresetMenu::OnMouseOver(float x, float y, const IMouseMod& mod)
{
  IControl::OnMouseOver(x, y, mod);
  const int h = rowAt(x, y);
  if (h != mHover)
  {
    mHover = h;
    SetDirty(false);
  }
}

void PresetMenu::OnMouseWheel(float x, float y, const IMouseMod& mod, float d)
{
  const float maxScroll = std::max(0.f, contentHeight() - mPanel.H());
  mScroll = std::clamp(mScroll - d * kRowH, 0.f, maxScroll);
  mHover = rowAt(x, y);
  SetDirty(false);
}

void PresetMenu::OnMouseDown(float x, float y, const IMouseMod& mod)
{
  const int i = rowAt(x, y);
  if (i < 0)
  {
    if (!mPanel.Contains(x, y))
      close(); // click outside
    return;
  }
  const Row row = mRows[i];
  if (!row.enabled || row.type == Row::kHeader || row.type == Row::kSeparator || row.type == Row::kNote)
    return; // headers and notes are not clickable
  close();
  if (row.type == Row::kPreset)
    mSelector.choose(row.ref);
  else if (row.action == 1)
    mSelector.save();
  else if (row.action == 2)
    mSelector.startSaveAs();
}

} // namespace celestial::ui
