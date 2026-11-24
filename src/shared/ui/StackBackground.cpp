#include "StackBackground.h"

#include "Theme.h"

#include "IGraphics.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

using namespace iplug;
using namespace iplug::igraphics;

namespace celestial::ui {

namespace {

constexpr float kDegToRad = 3.14159265f / 180.f;
constexpr const char* kLogoText = brand::kLogoText;

// Small deterministic RNG so the textures look the same on every open and every machine.
struct Lcg
{
  uint32_t s;
  float next() { s = s * 1664525u + 1013904223u; return float(s >> 8) / float(1u << 24); }
};

void drawLabel(IGraphics& g, float cx, const char* text, float halfWidth = 40.f)
{
  const IText t(11.f, color::kBandText, font::kLabel, EAlign::Center, EVAlign::Middle);
  g.DrawText(t, text, IRECT(cx - halfWidth, layout::kBandTop, cx + halfWidth, layout::kBandBottom));
}

// Label band: flat colour, or brushed metal (vertical gradient, fine horizontal grain, a bright
// top edge and a dark bottom edge).
void drawBand(IGraphics& g, const IRECT& r)
{
  if constexpr (!brand::kBandMetallic)
  {
    g.FillRect(color::kBand, r);
    return;
  }
  const IColor& c = color::kBand;
  auto shade = [&](float k) {
    auto ch = [k](int v) { return int(std::clamp(float(v) * k, 0.f, 255.f)); };
    return IColor(255, ch(c.R), ch(c.G), ch(c.B));
  };
  g.PathRect(r);
  g.PathFill(IPattern::CreateLinearGradient(r.L, r.T, r.L, r.B,
                                            {{shade(1.12f), 0.f}, {shade(1.0f), 0.45f}, {shade(0.86f), 0.55f}, {shade(0.97f), 1.f}}));
  Lcg rng{uint32_t(r.L * 7.f + 3.f)};
  for (float y = r.T + 1.f; y < r.B - 1.f; y += 1.f)
  {
    const float a = 0.04f + 0.07f * rng.next();
    g.DrawLine((rng.next() < 0.5f ? COLOR_WHITE : COLOR_BLACK).WithOpacity(a), r.L, y + 0.5f, r.R, y + 0.5f);
  }
  g.DrawLine(COLOR_WHITE.WithOpacity(0.6f), r.L, r.T + 0.5f, r.R, r.T + 0.5f);
  g.DrawLine(COLOR_BLACK.WithOpacity(0.45f), r.L, r.B - 0.5f, r.R, r.B - 0.5f);
}

void drawGroup(IGraphics& g, const layout::Group& grp)
{
  drawBand(g, layout::bandRect(grp));
  g.DrawRoundRect(color::kGroupLine, layout::groupRect(grp), 3.f, nullptr, 1.f);
}

void fillQuad(IGraphics& g, const IColor& c, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3)
{
  g.PathMoveTo(x0, y0);
  g.PathLineTo(x1, y1);
  g.PathLineTo(x2, y2);
  g.PathLineTo(x3, y3);
  g.PathClose();
  g.PathFill(c);
}

// Music signs drawn as paths: the label font has no glyphs for them.
void drawFlat(IGraphics& g, float cx, float cy)
{
  IStrokeOptions round;
  round.mCapOption = ELineCap::Round;
  round.mJoinOption = ELineJoin::Round;
  g.PathMoveTo(cx - 3.f, cy - 10.f);
  g.PathLineTo(cx - 3.f, cy + 6.f);
  g.PathStroke(color::kLabel, 1.6f, round);
  g.PathMoveTo(cx - 3.f, cy - 1.f);
  g.PathLineTo(cx + 1.f, cy - 3.f);
  g.PathLineTo(cx + 4.f, cy - 2.f);
  g.PathLineTo(cx + 3.5f, cy + 1.5f);
  g.PathLineTo(cx - 3.f, cy + 6.f);
  g.PathStroke(color::kLabel, 1.6f, round);
}

void drawSharp(IGraphics& g, float cx, float cy)
{
  g.DrawLine(color::kLabel, cx - 2.f, cy - 9.f, cx - 2.f, cy + 9.f, nullptr, 1.3f);
  g.DrawLine(color::kLabel, cx + 2.f, cy - 10.f, cx + 2.f, cy + 8.f, nullptr, 1.3f);
  g.DrawLine(color::kLabel, cx - 5.f, cy - 2.f, cx + 5.f, cy - 4.f, nullptr, 2.2f);
  g.DrawLine(color::kLabel, cx - 5.f, cy + 4.f, cx + 5.f, cy + 2.f, nullptr, 2.2f);
}

void drawKnobScale(IGraphics& g, float cx)
{
  const float cy = layout::kControlY;
  for (int i = 0; i <= 10; ++i)
  {
    const float deg = layout::kKnobMinDeg + (layout::kKnobMaxDeg - layout::kKnobMinDeg) * i / 10.f;
    const float a = deg * kDegToRad;
    const bool end = (i == 0 || i == 10);
    const float r1 = layout::kTickInner, r2 = end ? layout::kTickOuterEnd : layout::kTickOuter;
    g.DrawLine(color::kLabel, cx + r1 * std::sin(a), cy - r1 * std::cos(a), cx + r2 * std::sin(a),
               cy - r2 * std::cos(a), nullptr, end ? 1.8f : 1.1f);
  }
}

void drawTolex(IGraphics& g, const IRECT& r)
{
  g.FillRect(color::kTolex, r);
  // Pebbled grain: two jittered dots per 6 px cell, one lighter, one darker.
  Lcg rng{12345u};
  constexpr float kCell = 6.f;
  for (float y = r.T; y < r.B; y += kCell)
    for (float x = r.L; x < r.R; x += kCell)
    {
      const float j1 = rng.next(), j2 = rng.next(), j3 = rng.next();
      const IRECT cell(x, y, x + kCell, y + kCell);
      // Skip cells hidden behind the head panel or the grille.
      if (layout::kHeadPanel.GetPadded(-2.f).Contains(cell) || layout::kGrill.GetPadded(-2.f).Contains(cell))
        continue;
      g.FillCircle(color::kTolexHi, x + 1.2f + j1 * 1.5f, y + 1.5f + j2 * 1.2f, 0.9f + j3 * 0.4f);
      g.FillCircle(color::kTolexLo, x + 4.0f + j2 * 1.2f, y + 4.0f + j1 * 1.4f, 1.0f + j1 * 0.4f);
    }
}

// Tolex folding in from `outer` to `inner`, lit from above: top face in shadow, bottom face catching light.
void drawBevel(IGraphics& g, const IRECT& o, const IRECT& i)
{
  fillQuad(g, COLOR_BLACK.WithOpacity(0.5f), o.L, o.T, o.R, o.T, i.R, i.T, i.L, i.T);
  fillQuad(g, COLOR_WHITE.WithOpacity(0.1f), o.L, o.B, o.R, o.B, i.R, i.B, i.L, i.B);
  fillQuad(g, COLOR_BLACK.WithOpacity(0.28f), o.L, o.T, i.L, i.T, i.L, i.B, o.L, o.B);
  fillQuad(g, COLOR_BLACK.WithOpacity(0.28f), o.R, o.T, i.R, i.T, i.R, i.B, o.R, o.B);
  // The fold where the flat frame turns into the bevel.
  g.DrawLine(COLOR_WHITE.WithOpacity(0.18f), o.L, o.T, o.R, o.T);
  g.DrawLine(COLOR_WHITE.WithOpacity(0.1f), o.L, o.T, o.L, o.B);
  g.DrawLine(COLOR_BLACK.WithOpacity(0.35f), o.L, o.B, o.R, o.B);
  g.DrawLine(COLOR_BLACK.WithOpacity(0.3f), o.R, o.T, o.R, o.B);
  // Corner seams.
  const IColor seam = COLOR_BLACK.WithOpacity(0.3f);
  g.DrawLine(seam, o.L, o.T, i.L, i.T);
  g.DrawLine(seam, o.R, o.T, i.R, i.T);
  g.DrawLine(seam, o.L, o.B, i.L, i.B);
  g.DrawLine(seam, o.R, o.B, i.R, i.B);
}

void drawStar(IGraphics& g, float x, float y, float size, bool dim)
{
  if (size > 0.93f && !dim)
  {
    // Four-pointed sparkle.
    g.PathMoveTo(x, y - 4.f);
    g.PathLineTo(x + 1.f, y - 1.f);
    g.PathLineTo(x + 4.f, y);
    g.PathLineTo(x + 1.f, y + 1.f);
    g.PathLineTo(x, y + 4.f);
    g.PathLineTo(x - 1.f, y + 1.f);
    g.PathLineTo(x - 4.f, y);
    g.PathLineTo(x - 1.f, y - 1.f);
    g.PathClose();
    g.PathFill(color::kStar);
    return;
  }
  const float alpha = dim ? 0.2f + size * 0.45f : 0.25f + size * 0.7f;
  const float r = dim ? 0.35f + size * 0.8f : 0.4f + size * 1.1f;
  g.FillCircle(color::kStar.WithOpacity(alpha), x, y, r);
}

void drawStars(IGraphics& g, const IRECT& logo)
{
  using namespace layout;
  Lcg rng{11u};
  const IRECT crest = brand::kCrest == brand::Crest::None
                        ? IRECT()
                        : IRECT(kCrestX - kCrestR - 8.f, kCrestY - kCrestR - 8.f, kCrestX + kCrestR + 8.f, kCrestY + kCrestR + 8.f);
  const IRECT presets = kPresetField.GetPadded(6.f);
  const IRECT meter = kMeterRect.GetPadded(6.f);
  const IRECT area(kHeadPanel.L + 6.f, kHeadPanel.T + 6.f, kHeadPanel.R - 6.f, kStrip.T - 4.f);
  // Sky around the logo.
  for (int i = 0; i < int(200 * brand::kStarDensity); ++i)
  {
    const float x = area.L + rng.next() * area.W();
    const float y = area.T + rng.next() * area.H();
    const float size = rng.next();
    if (logo.Contains(x, y) || crest.Contains(x, y) || presets.Contains(x, y) || meter.Contains(x, y))
      continue;
    drawStar(g, x, y, size, false);
  }
  // Fainter, smaller stars behind the lettering.
  for (int i = 0; i < int(90 * brand::kStarDensity); ++i)
    drawStar(g, logo.L + rng.next() * logo.W(), logo.T + rng.next() * logo.H(), rng.next(), true);
}

// Largest logo size (up to the design maximum) that ends before the preset field.
IText logoText(IGraphics& g, IRECT& bounds)
{
  using namespace layout;
  IText text(kLogoMaxSize, color::kIvory, font::kLogo, EAlign::Near, EVAlign::Middle);
  for (float size = kLogoMaxSize; size >= kLogoMaxSize * 0.5f; size -= 1.f)
  {
    text.mSize = size;
    IRECT measured;
    g.MeasureText(text, kLogoText, measured);
    if (kLogoLeft + measured.W() <= kLogoMaxRight)
    {
      bounds = IRECT(kLogoLeft, kLogoCentreY - measured.H() / 2.f, kLogoLeft + measured.W(),
                     kLogoCentreY + measured.H() / 2.f);
      return text;
    }
  }
  bounds = IRECT(kLogoLeft, kLogoCentreY - 15.f, kLogoMaxRight, kLogoCentreY + 15.f);
  return text;
}

// Ringed planet (Celestial Bass): the ring is drawn in two halves, the far one behind the disc.
void drawPlanet(IGraphics& g, float cx, float cy, float s = 1.f)
{
  const float kDiscR = 11.f * s, kRingA = 23.f * s, kRingB = 6.5f * s;
  constexpr float kTilt = -0.38f; // radians, right side up
  IStrokeOptions round;
  round.mCapOption = ELineCap::Round;
  auto ringHalf = [&](bool front) {
    constexpr int kSteps = 24;
    for (int i = 0; i <= kSteps; ++i)
    {
      const float t = (front ? 0.f : 3.14159265f) + 3.14159265f * float(i) / kSteps;
      const float x = kRingA * std::cos(t), y = kRingB * std::sin(t);
      const float px = cx + x * std::cos(kTilt) - y * std::sin(kTilt);
      const float py = cy + x * std::sin(kTilt) + y * std::cos(kTilt);
      if (i == 0)
        g.PathMoveTo(px, py);
      else
        g.PathLineTo(px, py);
    }
    g.PathStroke(color::kSilver, 2.2f * s, round);
  };
  ringHalf(false);
  g.FillCircle(color::kMoon, cx, cy, kDiscR);
  // Night side: a panel-coloured disc offset to the lower left, clipped by the planet's outline.
  g.FillCircle(color::kPanel.WithOpacity(0.35f), cx - 3.f * s, cy + 3.f * s, kDiscR - 2.f * s);
  g.FillCircle(color::kMoon, cx + 2.f * s, cy - 2.f * s, kDiscR - 4.f * s);
  ringHalf(true);
  g.FillCircle(color::kStarBlue, cx + 17.f * s, cy - 15.f * s, 1.3f * s);
  g.FillCircle(color::kStarPink, cx - 16.f * s, cy - 14.f * s, 1.2f * s);
  g.FillCircle(color::kStarBlue, cx + 12.f * s, cy + 17.f * s, 1.f * s);
}

// Round emblem: silver-rimmed dark disc with the planet; `s` scales it from the crest size.
void drawPlanetEmblem(IGraphics& g, float cx, float cy, float r, float s)
{
  g.FillCircle(color::kPanel, cx, cy, r);
  g.DrawCircle(color::kSilver, cx, cy, r, nullptr, 1.5f);
  g.DrawCircle(color::kSilver.WithOpacity(0.45f), cx, cy, r - 5.f * s, nullptr, 1.f);
  drawPlanet(g, cx, cy, s);
}

// Round emblem with the crescent moon (Celestial One); `s` scales it from the crest size.
void drawMoonEmblem(IGraphics& g, float cx, float cy, float r, float s)
{
  g.FillCircle(color::kPanel, cx, cy, r);
  g.DrawCircle(color::kSilver, cx, cy, r, nullptr, 1.5f);
  g.DrawCircle(color::kSilver.WithOpacity(0.45f), cx, cy, r - 5.f * s, nullptr, 1.f);
  // Crescent: a gold disc with a panel-coloured disc cut out of its upper right.
  g.FillCircle(color::kMoon, cx - 2.f * s, cy + 1.f * s, 17.f * s);
  g.FillCircle(color::kPanel, cx + 5.f * s, cy - 4.f * s, 14.f * s);
  g.FillCircle(color::kMoon, cx + 11.f * s, cy - 11.f * s, 2.f * s);
  g.FillCircle(color::kStarBlue, cx + 17.f * s, cy + 1.f * s, 1.3f * s);
  g.FillCircle(color::kStarPink, cx + 5.f * s, cy - 20.f * s, 1.2f * s);
  g.FillCircle(color::kStarBlue, cx + 15.f * s, cy + 12.f * s, 1.f * s);
}

void drawEmblem(IGraphics& g, brand::Crest kind, float cx, float cy, float r)
{
  const float s = r / layout::kCrestR;
  if (kind == brand::Crest::Planet)
    drawPlanetEmblem(g, cx, cy, r, s);
  else if (kind == brand::Crest::Moon)
    drawMoonEmblem(g, cx, cy, r, s);
}

void drawCrest(IGraphics& g)
{
  drawEmblem(g, brand::kCrest, layout::kCrestX, layout::kCrestY, layout::kCrestR);
}

// Black cloth with fine silver threads: a 3 px checker of thread crossings, every other one
// brighter (thread on top), with a little random variation so it reads as fabric.
void drawPinstripeGrille(IGraphics& g)
{
  const IRECT& gr = layout::kGrill;
  g.FillRect(color::kGrillBaseDark, gr);
  Lcg rng{777u};
  constexpr float kCell = 3.f;
  int row = 0;
  for (float y = gr.T; y < gr.B; y += kCell, ++row)
  {
    int col = 0;
    for (float x = gr.L; x < gr.R; x += kCell, ++col)
    {
      const bool over = ((row + col) & 1) == 0;
      const float a = (over ? 0.55f : 0.22f) + 0.15f * rng.next();
      const IRECT t = IRECT(x + 0.9f, y + 0.4f, x + 2.1f, y + 2.6f).Intersect(gr);
      if (!t.Empty())
        g.FillRect(color::kGrillThread.WithOpacity(a), t);
    }
  }
  g.FillRect(COLOR_BLACK.WithOpacity(0.3f), IRECT(gr.L, gr.T, gr.R, gr.T + 12.f));
}

void drawGrille(IGraphics& g)
{
  if constexpr (brand::kGrille == brand::Grille::Pinstripe)
  {
    drawPinstripeGrille(g);
    return;
  }
  const IRECT& gr = layout::kGrill;
  g.FillRect(color::kGrillBase, gr);
  // Basket weave: 16 px tiles, alternating pairs of horizontal and vertical strands.
  struct Strand { float x, y, w, h; };
  static const Strand kTile[] = {
    {0.5f, 1.f, 7.f, 1.6f}, {0.5f, 4.f, 7.f, 1.6f},  {9.f, 0.5f, 1.6f, 7.f},  {12.f, 0.5f, 1.6f, 7.f},
    {1.f, 8.5f, 1.6f, 7.f}, {4.f, 8.5f, 1.6f, 7.f},  {8.5f, 9.f, 7.f, 1.6f},  {8.5f, 12.f, 7.f, 1.6f},
  };
  for (float y = gr.T; y < gr.B; y += 16.f)
    for (float x = gr.L; x < gr.R; x += 16.f)
      for (const Strand& s : kTile)
      {
        const IRECT strand = IRECT(x + s.x, y + s.y, x + s.x + s.w, y + s.y + s.h).Intersect(gr);
        if (!strand.Empty())
          g.FillRect(color::kGrillStrand, strand);
      }
  // Shadow cast by the top bevel onto the cloth.
  g.FillRect(COLOR_BLACK.WithOpacity(0.22f), IRECT(gr.L, gr.T, gr.R, gr.T + 12.f));
}

void drawBadge(IGraphics& g)
{
  if constexpr (brand::kBadge != brand::Badge::Name)
  {
    using namespace layout;
    // Round emblem on the grille (top left or centred, Brand.h), with a soft shadow.
    for (int i = 3; i >= 1; --i)
      g.FillCircle(COLOR_BLACK.WithOpacity(0.12f + 0.08f * (3 - i)), kRoundBadgeX + 1.f, kRoundBadgeY + 1.5f * i,
                   kRoundBadgeR + i);
    drawEmblem(g, brand::kBadgeEmblem, kRoundBadgeX, kRoundBadgeY, kRoundBadgeR);
    if constexpr (brand::kBadge == brand::Badge::Crest)
      return;
  }
  const IRECT& b = layout::kBadge;
  // Soft shadow: stacked, slightly offset plates with falling opacity.
  g.FillRoundRect(COLOR_BLACK.WithOpacity(0.18f), IRECT(b.L + 1.f, b.T + 4.f, b.R + 5.f, b.B + 8.f), 6.f);
  g.FillRoundRect(COLOR_BLACK.WithOpacity(0.25f), IRECT(b.L + 1.f, b.T + 3.f, b.R + 3.f, b.B + 5.f), 5.f);
  g.FillRoundRect(COLOR_BLACK.WithOpacity(0.4f), IRECT(b.L + 1.f, b.T + 2.f, b.R + 1.f, b.B + 2.f), 4.f);
  g.FillRoundRect(IColor(255, 0x16, 0x1a, 0x21), b, 4.f);
  g.DrawRoundRect(color::kSilver, b, 4.f, nullptr, 1.2f);
  g.DrawLine(COLOR_WHITE.WithOpacity(0.25f), b.L + 4.f, b.T + 1.5f, b.R - 4.f, b.T + 1.5f);
  g.DrawLine(COLOR_BLACK.WithOpacity(0.6f), b.L + 4.f, b.B - 1.5f, b.R - 4.f, b.B - 1.5f);
  g.DrawText(IText(17.f, color::kIvory, font::kLogo, EAlign::Center, EVAlign::Middle), kLogoText, b);
}

} // namespace

StackBackground::StackBackground(const IRECT& bounds, std::function<bool()> isTunerMode)
: IControl(bounds)
, mIsTunerMode(std::move(isTunerMode))
{
  mIgnoreMouse = true;
}

void StackBackground::drawTextures(IGraphics& g)
{
  drawTolex(g, mRECT);
  drawBevel(g, layout::kHeadBevel, layout::kHeadPanel);
  drawBevel(g, layout::kCabBevel, layout::kGrill);

  // Head panel.
  g.FillRoundRect(color::kPanel, layout::kHeadPanel, 3.f);
  IRECT logoBounds;
  const IText logo = logoText(g, logoBounds);
  drawStars(g, logoBounds);
  g.DrawRoundRect(color::kPanelFrame, layout::kHeadPanel, 3.f, nullptr, 1.5f);
  g.DrawText(logo, kLogoText, logoBounds);
  drawCrest(g);

  // Seam between head and cabinet.
  g.FillRect(COLOR_BLACK.WithOpacity(0.6f), IRECT(0.f, layout::kSeamY, layout::kWidth, layout::kSeamY + 2.f));

  // Cabinet.
  drawGrille(g);
  drawBadge(g);
}

void StackBackground::drawAmpStrip(IGraphics& g)
{
  using namespace layout;
  for (const Group& grp : {kDriveGroup, kToneGroup, kLevelGroup})
    drawGroup(g, grp);
  for (float x : {kInputX, kGainX, kToneX[0], kToneX[1], kToneX[2], kToneX[3], kMasterX, kOutputX})
    drawKnobScale(g, x);
}

void StackBackground::drawTunerStrip(IGraphics& g)
{
  using namespace layout;
  drawGroup(g, kNoteGroup);
  drawGroup(g, kPitchGroup);
  drawGroup(g, kMuteGroup);
  drawLabel(g, kNoteX, "NOTE");
  drawLabel(g, kPitchGroup.x + kPitchGroup.w / 2.f, "PITCH");

  g.FillCircle(IColor(255, 0x0b, 0x0b, 0x0b), kNoteX, kNoteY, kNoteR);
  g.DrawCircle(IColor(255, 0x66, 0x66, 0x66), kNoteX, kNoteY, kNoteR, nullptr, 1.f);

  drawFlat(g, kCoarseX0 - 28.f, kCoarseY);
  drawSharp(g, kCoarseX1 + 28.f, kCoarseY);

  for (int i = 0; i < kCoarseLamps; ++i)
  {
    const float x = kCoarseX0 + (kCoarseX1 - kCoarseX0) * i / (kCoarseLamps - 1);
    const bool centre = i == kCoarseLamps / 2;
    g.DrawLine(color::kLabel, x, centre ? kCoarseTickTop : kCoarseTickTop + 2.5f, x, kCoarseTickTop + 5.f, nullptr,
               centre ? 1.6f : 1.f);
  }

  const IText smallText(9.f, color::kLabelDim, font::kLabel, EAlign::Center, EVAlign::Middle);
  g.DrawText(smallText, "FINE", IRECT(kFineX0 - 52.f, kFineY - 4.f, kFineX0 - 12.f, kFineY + 10.f));
  g.DrawText(smallText, "\xC2\xB1" "10\xC2\xA2", IRECT(kFineX1 + 10.f, kFineY - 4.f, kFineX1 + 50.f, kFineY + 10.f));
}

void StackBackground::Draw(IGraphics& g)
{
  if (!g.CheckLayer(mTextures))
  {
    g.StartLayer(this, mRECT, true);
    drawTextures(g);
    mTextures = g.EndLayer();
  }
  g.DrawLayer(mTextures);

  // The control strip: a dark field, no outline of its own (dropped 2026-11-22, it broke up the
  // composition); each group keeps its outline.
  g.FillRoundRect(color::kStrip, layout::kStrip, 4.f);
  drawGroup(g, layout::kSwitchGroup);
  if (mIsTunerMode && mIsTunerMode())
    drawTunerStrip(g);
  else
    drawAmpStrip(g);
}

} // namespace celestial::ui
