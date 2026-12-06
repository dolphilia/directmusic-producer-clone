#pragma once

#include <producer/formats/style.h>
#include <cstdint>

namespace desktop {

inline constexpr std::uint32_t timelineRuleColour = 0xff000000;
inline constexpr std::uint32_t timelineBeatColour = 0xff343399;
inline constexpr std::uint32_t timelineSelectedBeatColour = 0xffcccc65;
inline constexpr std::uint32_t timelineGridColour = 0xffccccff;
inline constexpr int timelineRuleWidth = 2;
inline constexpr int timelineHeaderRuleWidth = 4;
inline constexpr std::uint32_t timelinePianoSharpRowColour = 0xffe6e6e6;
inline constexpr std::uint32_t timelinePianoWhiteKeyColour = 0xffffffe8;

inline std::uint32_t pianoRollNoteInk(
    bool selected, producer::formats::directmusic::StyleNoteColours colours = {}) {
    constexpr producer::formats::directmusic::StyleNoteColours formatDefaults;
    // Map the format's default red to the display palette without rewriting Pattern data.
    const auto rgb = selected
        ? (colours.selected == formatDefaults.selected ? 0xff0100u : colours.selected)
        : colours.unselected;
    return 0xff000000u | rgb;
}

} // namespace desktop
