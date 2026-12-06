#pragma once

#include "ClassicButtonPaint.h"

#include <array>
#include <span>

namespace desktop {

struct ContainerFilesFace {
    struct Label {
        sequence::Rect bounds;
        std::string text;
        std::uint32_t ink = 0xff000000;
    };
    struct Button {
        sequence::Rect bounds;
        ClassicButtonState state;
    };

    sequence::Rect bounds;
    std::span<const sequence::Rect> background;
    Label title;
    std::array<Label, 4> labels;
    Label notice;
    std::array<Button, 7> buttons;
};

void paintContainerFilesFace(sequence::Painter&, const ContainerFilesFace&);

}
