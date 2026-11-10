#pragma once

// Static artwork of the amp stack: tolex, head panel with stars, logo and crest, the control
// strip with group outlines, label bands and knob scales, and the cabinet grille.
// The expensive textures are cached in a layer; only the mode-dependent strip is redrawn.

#include "IControl.h"

#include <functional>

namespace celestial::ui {

class StackBackground : public iplug::igraphics::IControl
{
public:
  // `isTunerMode` decides which control strip is drawn.
  StackBackground(const iplug::igraphics::IRECT& bounds, std::function<bool()> isTunerMode);

  void Draw(iplug::igraphics::IGraphics& g) override;

private:
  void drawTextures(iplug::igraphics::IGraphics& g);
  void drawAmpStrip(iplug::igraphics::IGraphics& g);
  void drawTunerStrip(iplug::igraphics::IGraphics& g);

  std::function<bool()> mIsTunerMode;
  iplug::igraphics::ILayerPtr mTextures;
};

} // namespace celestial::ui
