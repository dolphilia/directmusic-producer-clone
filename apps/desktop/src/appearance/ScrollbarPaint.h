#pragma once

#include "SequenceRaster.h"

#include <array>

namespace desktop {

enum class ScrollArrow { up, down, left, right };

struct ScrollbarPart {
    sequence::Rect bounds;
    bool hovered = false;
    bool pressed = false;
};

struct ScrollbarPaint {
    sequence::Rect track;
    ScrollbarPart thumb;
    std::array<ScrollbarPart, 2> arrows;
    bool vertical = true;
    bool enabled = true;
    bool focused = false;
};

void paintScrollbarPart(sequence::Painter&, const ScrollbarPart&);
void paintScrollbar(sequence::Painter&, const ScrollbarPaint&);
void paintCompactScrollbar(sequence::Painter&, const ScrollbarPaint&);

}
