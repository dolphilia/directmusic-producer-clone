#pragma once

#include <juce_graphics/juce_graphics.h>
#include <producer/formats/style.h>

namespace desktop {

inline constexpr juce::uint32 timelineRuleColour = 0xff000000;
inline constexpr juce::uint32 timelineBeatColour = 0xff343399;
inline constexpr juce::uint32 timelineSelectedBeatColour = 0xffcccc65;
inline constexpr juce::uint32 timelineGridColour = 0xffccccff;
inline constexpr int timelineRuleWidth = 2;
inline constexpr int timelineHeaderRuleWidth = 4;
inline constexpr juce::uint32 timelinePianoSharpRowColour = 0xffe6e6e6;
inline constexpr juce::uint32 timelinePianoWhiteKeyColour = 0xffffffe8;

enum class TimelineBackgroundDirection { topToBottom, leftToRight };

inline void paintTimelineRowBackground(juce::Graphics& g, juce::Rectangle<int> area, bool active,
                                       TimelineBackgroundDirection direction = TimelineBackgroundDirection::topToBottom) {
    if (area.isEmpty()) return;
    const auto start = juce::Colour(active ? 0xffffffc0 : 0xffc0c0c0);
    const auto end = juce::Colours::white;
    g.setGradientFill(direction == TimelineBackgroundDirection::leftToRight
        ? juce::ColourGradient::horizontal(start, end, area)
        : juce::ColourGradient::vertical(start, end, area));
    g.fillRect(area);
}

inline void drawTimelineBeatLine(juce::Graphics& g, int x, int top, int bottom, bool measure,
                                 bool selected = false) {
    const int width = measure ? timelineRuleWidth : 1;
    g.setColour(juce::Colour(measure ? (selected ? 0xffffffff : timelineRuleColour)
                                    : (selected ? timelineSelectedBeatColour : timelineBeatColour)));
    g.fillRect(x - width / 2, top, width, bottom - top);
}

inline juce::Colour pianoRollNoteColour(
    bool selected, producer::formats::directmusic::StyleNoteColours colours = {}) {
    constexpr producer::formats::directmusic::StyleNoteColours formatDefaults;
    // Map the format's default red to the display palette without rewriting Pattern data.
    const auto rgb = selected
        ? (colours.selected == formatDefaults.selected ? 0xff0100u : colours.selected)
        : colours.unselected;
    return juce::Colour(0xff000000u | rgb);
}

}
