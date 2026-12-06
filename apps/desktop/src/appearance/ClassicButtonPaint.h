#pragma once

#include "../sequence/SequenceRaster.h"

#include <string>
#include <string_view>

namespace desktop {

struct ClassicButtonState {
    std::string label;
    float labelHeight = 11;
    bool enabled = true;
    bool hovered = false;
    bool pressed = false;
    bool preferred = false;
    bool focused = false;
    float labelVerticalInset = 4;
    float minimumLabelScale = 1;
    bool leftAlignedLabel = false;
    bool embossedDisabledLabel = false;

    bool operator==(const ClassicButtonState&) const = default;
};

void paintClassicButton(sequence::Painter&, sequence::Rect, const ClassicButtonState&);
void paintClassicButtonFace(sequence::Painter&, sequence::Rect, const ClassicButtonState&);
void paintClassicWindowButton(sequence::Painter&, sequence::Rect, std::string_view icon, const ClassicButtonState&);
void paintToolbarSeparator(sequence::Painter&, sequence::Rect);

}
