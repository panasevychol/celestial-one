#pragma once

// Celestial One controls: amp knob, toggle switch with lamp, tuner display.

#include "IControl.h"
#include "IGraphicsPopupMenu.h"

#include <functional>
#include <string>
#include <vector>

namespace celestial::ui {

// Black knob with a knurled skirt and a light pointer. Its label sits in the label band above it
// and turns into the current value while the knob is hovered or dragged.
// Double-click: type a value. Right-click: back to the default (noon).
class AmpKnob : public iplug::igraphics::IKnobControlBase
{
public:
  AmpKnob(float centreX, int paramIdx, const char* label);
  void Draw(iplug::igraphics::IGraphics& g) override;
  void OnMouseOver(float x, float y, const iplug::igraphics::IMouseMod& mod) override;
  void OnMouseOut() override;
  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& mod) override;
  void OnMouseDblClick(float x, float y, const iplug::igraphics::IMouseMod& mod) override;

private:
  float mCentreX;
  std::string mLabel;
};

// Toggle lever with a small indicator lamp below it; the label sits in the band above.
class ToggleSwitch : public iplug::igraphics::ISwitchControlBase
{
public:
  ToggleSwitch(float centreX, int paramIdx, const char* label, const iplug::igraphics::IColor& lampColor);
  void Draw(iplug::igraphics::IGraphics& g) override;
  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& mod) override; // left click only

private:
  float mCentreX;
  std::string mLabel;
  iplug::igraphics::IColor mLampColor;
};

// Output level: a row of small lamps (green / amber / red) plus a clip lamp held for a moment.
// `readPeak` returns the highest absolute sample since its last call. Click: clear the clip lamp.
class LevelMeter : public iplug::igraphics::IControl
{
public:
  LevelMeter(const iplug::igraphics::IRECT& bounds, std::function<float()> readPeak);
  void Draw(iplug::igraphics::IGraphics& g) override;
  bool IsDirty() override; // polls the peak; dirty only when the lit segments or the clip lamp change
  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& mod) override;

private:
  std::function<float()> mReadPeak;
  float mLevelDb = -120.f;  // displayed level (instant attack, linear fall in dB)
  double mLastPoll = 0.0;   // seconds
  double mClipUntil = 0.0;  // clip lamp lit until this time
  int mLit = 0;             // segments drawn last time
  bool mClipShown = false;
};

struct TunerReading
{
  bool valid = false;
  float hz = 0.f;
};

// Note window plus coarse (±50 cents) and fine (±10 cents) lamp rows.
// Polls `read` every frame while visible.
class TunerDisplay : public iplug::igraphics::IControl
{
public:
  TunerDisplay(const iplug::igraphics::IRECT& bounds, std::function<TunerReading()> read);
  void Draw(iplug::igraphics::IGraphics& g) override;
  bool IsDirty() override { return !IsHidden(); }
  void Hide(bool hide) override;

private:
  std::function<TunerReading()> mRead;
  float mCents = 0.f;     // smoothed deviation shown by the lamps
  int mNote = -1;         // pitch class, -1 = none
  int mFramesSinceValid = 1000;
};

// ---- presets -------------------------------------------------------------------------------

// What the preset UI needs from the plugin. Factory and user presets are separate lists.
struct PresetCallbacks
{
  std::function<int()> factoryCount, userCount;
  std::function<std::string(int)> factoryName, userName;
  std::function<int()> matchingFactory, matchingUser; // preset equal to the current settings, or -1
  std::function<void(int)> applyFactory, applyUser;
  std::function<bool(int)> saveUser;                   // overwrite user preset i with the current settings
  std::function<int(const std::string&)> saveAs;       // new/overwritten user preset index, or -1
  std::function<int(const std::string&)> userIndexOf;  // user preset index by name, or -1
};

struct PresetRef
{
  enum Kind { kNone, kFactory, kUser } kind = kNone;
  int idx = -1;
  bool operator==(const PresetRef& o) const { return kind == o.kind && idx == o.idx; }
};

class PresetMenu;

// Compact preset field: < name >. Arrows step through all presets; clicking the name opens the menu.
// Shows the preset that matches the current settings, or the last chosen one with "*" once edited.
class PresetSelector : public iplug::igraphics::IControl
{
public:
  PresetSelector(const iplug::igraphics::IRECT& bounds, PresetCallbacks callbacks);
  void setMenu(PresetMenu* menu) { mMenu = menu; }

  void Draw(iplug::igraphics::IGraphics& g) override;
  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& mod) override;
  void OnMouseOver(float x, float y, const iplug::igraphics::IMouseMod& mod) override;
  void OnMouseOut() override;
  void OnTextEntryCompletion(const char* str, int valIdx) override;
  // Redraw only when what the field shows changes (also catches host automation / preset changes).
  bool IsDirty() override;

  // Used by the menu.
  const PresetCallbacks& callbacks() const { return mCb; }
  PresetRef current() const;  // matching preset, else the last chosen one
  bool isEdited() const;      // settings differ from every preset
  void choose(PresetRef ref);
  void save();                // overwrite the current user preset
  void startSaveAs();         // ask for a name, then save

private:
  static constexpr float kArrowWidth = 18.f;
  std::string nameOf(PresetRef ref) const;
  void step(int delta);

  PresetCallbacks mCb;
  PresetMenu* mMenu = nullptr;
  // Last preset chosen or saved. User presets are remembered by name: their indices shift when
  // presets are added or removed (also by other plugin instances).
  PresetRef::Kind mLastKind = PresetRef::kNone;
  int mLastFactory = -1;
  std::string mLastUserName;
  void remember(PresetRef ref);
  std::string mShown; // text drawn last time
  std::string displayText() const;
};

// Drop-down list under the preset field, same width. Covers the whole window while open so a
// click anywhere else closes it.
class PresetMenu : public iplug::igraphics::IControl
{
public:
  PresetMenu(const iplug::igraphics::IRECT& windowBounds, const iplug::igraphics::IRECT& anchor, PresetSelector& selector);
  void open();
  void close();

  void Draw(iplug::igraphics::IGraphics& g) override;
  void OnMouseDown(float x, float y, const iplug::igraphics::IMouseMod& mod) override;
  void OnMouseOver(float x, float y, const iplug::igraphics::IMouseMod& mod) override;
  void OnMouseWheel(float x, float y, const iplug::igraphics::IMouseMod& mod, float d) override;

private:
  struct Row
  {
    enum Type { kHeader, kSeparator, kPreset, kAction, kNote } type;
    std::string text;
    PresetRef ref;          // kPreset
    int action = 0;         // kAction: 1 = save, 2 = save as
    bool enabled = true;
  };

  float rowHeight(const Row& r) const;
  int rowAt(float x, float y) const;
  iplug::igraphics::IRECT rowRect(int i) const;
  float contentHeight() const;

  iplug::igraphics::IRECT mAnchor;
  PresetSelector& mSelector;
  std::vector<Row> mRows;
  iplug::igraphics::IRECT mPanel;
  float mScroll = 0.f;
  int mHover = -1;
};

} // namespace celestial::ui
