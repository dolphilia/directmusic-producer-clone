#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <cmath>

namespace desktop {

inline std::array<int, 2> viewportWheelOffset(float deltaX, float deltaY, bool shift, bool overRow,
                                             bool horizontal, bool vertical, int stepX, int stepY) {
    const auto pixels = [](float delta, int step) {
        if (!std::isfinite(delta) || juce::approximatelyEqual(delta, 0.0f)) return 0;
        return juce::roundToInt(std::copysign(std::max(1.0f, std::abs(delta) * 14.0f * step), delta));
    };
    auto x = pixels(deltaX, stepX), y = pixels(deltaY, stepY);
    if (!(x != 0 && y != 0 && horizontal && vertical)) {
        if (horizontal && (x != 0 || shift || !vertical)) {
            x = x != 0 ? x : y;
            y = 0;
        } else {
            x = 0;
            if (!vertical) y = 0;
        }
    }
    const auto multiplier = overRow ? 2 : 1;
    return {-x * multiplier, -y * multiplier};
}

}
