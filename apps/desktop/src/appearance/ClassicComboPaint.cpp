#include "ClassicComboPaint.h"

#include <algorithm>
#include <cmath>

namespace desktop {

void paintClassicCombo(sequence::Painter& painter, sequence::Rect bounds, const ClassicComboState& state) {
    const auto arrowWidth = std::min(15.0f, bounds.width - 2);
    const sequence::Rect arrow{bounds.right() - 1 - arrowWidth, bounds.y + 1, arrowWidth, bounds.height - 2};
    const sequence::Rect value{bounds.x + 2, bounds.y + 2, arrow.x - bounds.x - 3, bounds.height - 4};
    const bool depressed = state.pressed || state.popupOpen;
    const auto upper = depressed ? 0xff777777u : 0xffffffffu;
    const auto lower = depressed ? 0xffffffffu : 0xff777777u;
    const bool highlighted = state.focused && state.highlightFocusedValue;
    const auto ink = !state.enabled ? 0xff808080u : highlighted ? 0xffffffffu : 0xff000000u;

    painter.fill(bounds, state.background);
    painter.outline(bounds, 0xff888888);
    if (!arrow.empty()) {
        painter.fill(arrow, depressed ? 0xffd5d5d5 : 0xffededed);
        painter.fill({arrow.x, arrow.y, arrow.width, 1}, upper);
        painter.fill({arrow.x, arrow.y, 1, arrow.height}, upper);
        painter.fill({arrow.right() - 1, arrow.y, 1, arrow.height}, lower);
        painter.fill({arrow.x, arrow.bottom() - 1, arrow.width, 1}, lower);

        const auto x = arrow.x + std::floor(arrow.width / 2) - 2;
        const auto y = arrow.y + std::floor(arrow.height / 2) - 1;
        painter.clip(arrow, [&] {
            painter.fill({x, y, 5, 1}, state.arrowInk);
            painter.fill({x + 1, y + 1, 3, 1}, state.arrowInk);
            painter.fill({x + 2, y + 2, 1, 1}, state.arrowInk);
        });
    }

    if (value.empty()) return;
    if (highlighted) painter.fill(value, state.selection);
    const auto captionArea = state.placeholder
        ? sequence::Rect{bounds.x + 5, bounds.y + 1, bounds.width - bounds.height - 7, bounds.height - 4}
        : sequence::Rect{value.x + state.textInset, value.y, value.width - state.textInset - 1, value.height};
    if (state.beatDivision)
        paintBeatDivision(painter, value, *state.beatDivision, ink, state.textHeight);
    else
        painter.text(captionArea, state.caption, sequence::Font::caption, state.textHeight,
                     state.captionInk.value_or(state.placeholder ? 0x80000000u : ink), sequence::TextAlignment::left, 0.7f);
    if (state.focused && !state.popupOpen) paintClassicFocusDots(painter, value, ink);
}

void paintClassicFocusDots(sequence::Painter& painter, sequence::Rect value, std::uint32_t ink) {
    for (auto x = value.x; x < value.right(); x += 2) {
        painter.fill({x, value.y, 1, 1}, ink);
        painter.fill({x, value.bottom() - 1, 1, 1}, ink);
    }
    for (auto y = value.y + 2; y < value.bottom() - 1; y += 2) {
        painter.fill({value.x, y, 1, 1}, ink);
        painter.fill({value.right() - 1, y, 1, 1}, ink);
    }
}

}
