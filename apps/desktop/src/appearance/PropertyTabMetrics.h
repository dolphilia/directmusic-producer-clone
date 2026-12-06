#pragma once

#include "ProducerText.h"

#include <array>
#include <optional>
#include <utility>

namespace desktop {

enum class PropertyTabStyle { general, segment, motif };

inline int propertyTabCaptionInset(PropertyTabStyle style) { return style == PropertyTabStyle::motif ? 7 : 6; }

inline std::optional<int> fixedPropertyTabWidth(PropertyTabStyle style, const juce::String& caption, int index) {
    if ((style != PropertyTabStyle::segment && style != PropertyTabStyle::motif)
        || producerJapaneseTextHeight(caption, 12.0f, 11.0f) == 11.0f)
        return {};
    if (style == PropertyTabStyle::motif) {
        constexpr std::array widths{51, 46, 63};
        if (juce::isPositiveAndBelow(index, static_cast<int>(widths.size())))
            return widths[static_cast<std::size_t>(index)];
        return {};
    }
    constexpr std::pair<const char*, int> widths[]{
        {"Time Signature", 92}, {"Sequence", 66}, {"Chordmap", 68}, {"Audiopath", 69}, {"Signpost Group", 96},
        {"Chord/Scale", 76}, {"Chord Inversion", 96}, {"Connection Properties", 134}, {"Track Group Assignment", 140},
        {"Audition Settings", 104}, {"Seed Variations", 94}, {"PChannel", 64}, {"Region", 54}, {"Variations", 64},
        {"Variations/Flags", 100}, {"Marker(s)", 70}, {"Marker/Enter Switch Point", 153}, {"Sample/Playback", 110},
        {"Compression/Streaming", 148}, {"Part", 48}, {"Flags", 48}, {"Band", 48}, {"Key", 48}};
    for (const auto& [name, width] : widths)
        if (caption == name) return width;
    constexpr std::array fallback{58, 48, 48, 64};
    if (juce::isPositiveAndBelow(index, static_cast<int>(fallback.size()))) return fallback[static_cast<std::size_t>(index)];
    return {};
}

}
