#pragma once

#include "../sequence/SequenceRaster.h"

namespace desktop {

struct ProgressPaint {
    double fraction = 0;
    std::uint32_t animationStep = 0;
    std::uint32_t background = 0xffefefef;
    std::uint32_t foreground = 0xff000080;
    std::uint32_t backgroundText = 0xff000000;
    std::uint32_t foregroundText = 0xffffffff;
};

void paintClassicProgress(sequence::Painter&, sequence::Rect, const ProgressPaint&, std::string_view label);

}
