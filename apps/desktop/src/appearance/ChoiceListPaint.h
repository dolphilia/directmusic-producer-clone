#pragma once

#include "../sequence/SequenceRaster.h"

namespace desktop {

struct ChoiceListStyle {
    std::uint32_t selection = 0xff0066b8;
    float inset = 2;
    bool highlightDisabled = false;
    std::uint32_t disabledText = 0xff808080;
    std::uint32_t selectedDisabledText = 0xffd3d3d3;
    bool showFocusDots = false;
    float focusInset = 1;
    std::uint32_t focusColour = 0;
    std::uint32_t background = 0xffffffff;
    bool ellipsize = false;
    float minimumHorizontalScale = 1;
};

void paintClassicChoiceRow(sequence::Painter& painter, sequence::Rect bounds,
                           std::string_view caption, bool selected, bool enabled, ChoiceListStyle style,
                           float textHeight = 11);
void paintClassicChoiceFrame(sequence::Painter&, sequence::Rect bounds, sequence::Rect focusedRow);
void paintClassicHeader(sequence::Painter& painter, sequence::Rect bounds);
void paintClassicHeaderColumn(sequence::Painter& painter, sequence::Rect bounds,
                              std::string_view caption, bool hovered, bool pressed, float textHeight = 11);

}
