#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <producer/formats/directmusic.h>
#include <vector>

namespace desktop {
struct NewFileChoice {
    producer::formats::directmusic::Kind kind;
    juce::String name;
};

// With default naming each choice carries the stem for its generated name.
std::unique_ptr<juce::DialogWindow> newFileDialog(juce::Component& owner,
    std::function<void(std::vector<NewFileChoice>, bool useDefaultName)> accepted,bool includeProject=true);
}
