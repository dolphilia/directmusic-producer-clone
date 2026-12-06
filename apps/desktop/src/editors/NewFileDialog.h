#pragma once

#include <juce_core/juce_core.h>
#include <producer/formats/directmusic.h>
#include <vector>

#include "NewFileWindow.h"

namespace desktop {
struct NewFileChoice {
    producer::formats::directmusic::Kind kind;
    juce::String name;
};

using NewFileDialog = NewFileWindow;

// With default naming each choice carries the stem for its generated name.
std::unique_ptr<NewFileDialog> newFileDialog(void* owner,
    std::function<void(std::vector<NewFileChoice>, bool useDefaultName)> accepted,bool includeProject=true);
}
