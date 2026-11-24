#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cstdint>
#include <optional>

namespace desktop {
using CustomNoteColours=std::array<std::uint32_t,16>;
std::unique_ptr<juce::DialogWindow> noteColourDialog(juce::Component&,std::uint32_t rgb,CustomNoteColours&,
    std::function<void(std::optional<std::uint32_t>)> finished);
}
