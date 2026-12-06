#include "ProgressPaint.h"

#include <algorithm>
#include <cmath>

namespace desktop {

void paintClassicProgress(sequence::Painter& painter, sequence::Rect bounds, const ProgressPaint& state,
                          std::string_view label) {
    if (bounds.empty()) return;
    painter.fill(bounds, state.background);
    painter.fill({bounds.x, bounds.y, bounds.width, 1}, 0xff777777);
    painter.fill({bounds.x, bounds.y, 1, bounds.height}, 0xff777777);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, 0xffffffff);
    painter.fill({bounds.right() - 1, bounds.y + 1, 1, bounds.height - 1}, 0xffffffff);

    const sequence::Rect interior{bounds.x + 2, bounds.y + 2, bounds.width - 4, bounds.height - 4};
    if (interior.empty()) return;
    const auto drawLabel = [&](std::uint32_t colour) {
        painter.text(interior, label, sequence::Font::caption, std::min(12.0f, bounds.height * 0.6f), colour,
                     sequence::TextAlignment::centre);
    };
    drawLabel(state.backgroundText);
    const auto paintFill = [&](sequence::Rect fill) {
        if (fill.intersect(painter.dirty()).empty()) return;
        painter.fill(fill, state.foreground);
        if (!label.empty()) painter.clip(fill, [&] { drawLabel(state.foregroundText); });
    };
    if (state.fraction >= 0 && state.fraction <= 1) {
        paintFill({interior.x, interior.y, static_cast<float>(std::round(state.fraction * interior.width)), interior.height});
        return;
    }

    const auto block = std::max(4, static_cast<int>(interior.height) / 2);
    const auto step = 2 * block;
    const auto offset = static_cast<float>(state.animationStep % static_cast<std::uint32_t>(step));
    for (auto x = interior.x + offset - static_cast<float>(step); x < interior.right(); x += static_cast<float>(step))
        paintFill(interior.intersect({x, interior.y, static_cast<float>(block), interior.height}));
}

}
