#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace desktop {

#if JUCE_MAC
const juce::MouseCursor& closedHandCursor();
#else
inline const juce::MouseCursor& closedHandCursor() {
    static const juce::MouseCursor cursor{juce::MouseCursor::DraggingHandCursor};
    return cursor;
}
#endif

}
