#pragma once

#include <juce_core/juce_core.h>
#include <producer/formats/param_control.h>
#include <algorithm>
#include <array>
#include <optional>
#include <utility>
#include <vector>

struct ParameterDialogObject {
    juce::String name,channels;
    juce::StringArray parameters;
    std::size_t tool=0;
    std::uint32_t channel=0;
    bool canAdd=false;
    std::optional<producer::formats::directmusic::ParamTarget> effect;
};
struct ParameterDialogStage {
    juce::String name;
    std::uint32_t id;
    std::vector<ParameterDialogObject> tools,effects;
};
