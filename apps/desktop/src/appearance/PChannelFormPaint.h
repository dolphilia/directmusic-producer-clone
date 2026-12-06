#pragma once

#include "ClassicButtonPaint.h"

#include <array>

namespace desktop {

struct PChannelFormFace {
    struct Label {
        sequence::Rect bounds;
        std::string text;
    };
    struct Button {
        sequence::Rect bounds;
        ClassicButtonState state;
    };
    struct Spin {
        sequence::Rect bounds;
        bool enabled, pressed;
    };

    sequence::Rect bounds, list;
    Label group, inputLabel, listLabel, candidateName;
    std::array<Button, 5> buttons;
    std::array<Spin, 2> spins;
};

void paintPChannelForm(sequence::Painter&, const PChannelFormFace&);

}
