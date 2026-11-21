#pragma once

// Colours of selected text in an open value / name entry box.
//
// iPlug2 sets one text colour for the whole entry box. On macOS the selection highlight is light,
// so light text on it is hard to read; this makes only the selected text dark (the system
// selection colour stays). Call right after the entry box is created. Windows already draws
// selected text in the system highlight colours, so there it does nothing.

namespace celestial::ui {

#ifdef __APPLE__
void styleTextEntrySelection(void* platformView); // IGraphics::GetWindow()
#else
inline void styleTextEntrySelection(void*) {}
#endif

} // namespace celestial::ui
