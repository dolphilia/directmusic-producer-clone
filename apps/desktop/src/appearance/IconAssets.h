#pragma once

#include <juce_graphics/juce_graphics.h>

namespace juce { class MouseCursor; }

namespace desktop {

enum class IconGroup { toolbar, tree };
enum class IconState { normal, disabled, disabledWithColour };

void drawIcon(juce::Graphics&, IconGroup, const juce::String& name, int x, int y,
              IconState = IconState::normal, bool showOpenFlap = false);
void drawControlIcon(juce::Graphics&, const juce::String& name, float x, float y,
                     juce::Colour ink = juce::Colours::black);
juce::Path controlIconOutline(const juce::String& name);
juce::Image createWindowMenuIcon(const juce::String& name, juce::Colour ink);
juce::MouseCursor createIconCursor(const juce::String& name, juce::Point<int> size, juce::Point<int> hotspot);

}
