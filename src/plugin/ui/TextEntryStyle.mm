#include "TextEntryStyle.h"

#import <Cocoa/Cocoa.h>

namespace celestial::ui {

void styleTextEntrySelection(void* platformView)
{
  NSView* view = (__bridge NSView*) platformView;
  // While the entry box is being edited, the window's first responder is its field editor.
  NSResponder* responder = view.window.firstResponder;
  if (![responder isKindOfClass:[NSTextView class]])
    return;
  NSTextView* editor = (NSTextView*) responder;
  editor.selectedTextAttributes = @{
    NSBackgroundColorAttributeName : [NSColor selectedTextBackgroundColor],
    NSForegroundColorAttributeName : [NSColor colorWithSRGBRed:0x10 / 255.0 green:0x13 / 255.0 blue:0x18 / 255.0 alpha:1.0], // color::kPanel
  };
  editor.insertionPointColor = [NSColor whiteColor];
}

} // namespace celestial::ui
