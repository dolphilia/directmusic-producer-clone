#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace desktop {

bool useReskiaDragImages();

juce::ScaledImage makeReskiaDragImage(juce::Component& component, juce::Rectangle<int> bounds,
                                      float opacity, const char* surface,
                                      std::optional<juce::Point<int>> fadeOrigin = {});

void presentReskiaDragImage(juce::Component& source, const juce::var& description, const juce::ScaledImage& image,
                            const juce::MouseInputSource& input, const char* surface, juce::Component* embeddedImage = nullptr);

}
