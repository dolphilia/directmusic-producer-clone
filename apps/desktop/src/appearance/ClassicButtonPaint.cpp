#include "ClassicButtonPaint.h"

namespace desktop {

void paintClassicButtonFace(sequence::Painter& painter, sequence::Rect bounds, const ClassicButtonState& state) {
    if (bounds.width < 3 || bounds.height < 3) return;

    const auto x = bounds.x;
    const auto y = bounds.y;
    const auto edge = state.enabled && state.preferred ? 0xff202020 : 0xffa0a0a0;
    const auto face = state.pressed ? 0xffdadada : state.enabled && state.hovered ? 0xfff5f5f5 : 0xffededed;
    const auto topLeft = state.pressed ? 0xff777777 : 0xffffffff;
    const auto bottomRight = state.pressed ? 0xffffffff : 0xff707070;
    painter.fill(bounds, edge);
    const sequence::Rect inner{x + 1, y + 1, bounds.width - 2, bounds.height - 2};
    painter.fill(inner, face);
    painter.fill({inner.x, inner.y, inner.width, 1}, topLeft);
    painter.fill({inner.x, inner.y, 1, inner.height}, topLeft);
    painter.fill({inner.x, inner.bottom() - 1, inner.width, 1}, bottomRight);
    painter.fill({inner.right() - 1, inner.y, 1, inner.height}, bottomRight);
}

void paintClassicWindowButton(sequence::Painter& painter, sequence::Rect bounds, std::string_view icon,
                              const ClassicButtonState& state) {
    paintClassicButtonFace(painter, bounds, state);
    const auto offset = state.pressed ? 4.0f : 3.0f;
    const sequence::Rect iconBounds{bounds.x + offset, bounds.y + offset, 12, 10};
    if (state.enabled) painter.svg(iconBounds, icon);
    else painter.withOpacity(iconBounds, 0.4f, [&] { painter.svg(iconBounds, icon); });
}

void paintToolbarSeparator(sequence::Painter& painter, sequence::Rect bounds) {
    painter.fill({bounds.x, bounds.y, 1, bounds.height}, 0xffadadad);
    painter.fill({bounds.x + 1, bounds.y, 1, bounds.height}, 0xfffafafa);
}

void paintClassicButton(sequence::Painter& painter, sequence::Rect bounds, const ClassicButtonState& state) {
    if (bounds.width < 3 || bounds.height < 3) return;
    paintClassicButtonFace(painter, bounds, state);
    const auto x = bounds.x;
    const auto y = bounds.y;
    const auto right = bounds.right();
    const auto bottom = bounds.bottom();

    const auto ink = state.enabled ? 0xff000000 : state.embossedDisabledLabel ? 0xffa0a0a0 : 0xff808080;
    const auto shift = state.pressed ? 1.0f : 0.0f;
    const auto inset = state.labelVerticalInset;
    const auto labelInset = state.leftAlignedLabel ? 5.0f : 4.0f;
    const auto alignment = state.leftAlignedLabel ? sequence::TextAlignment::left : sequence::TextAlignment::centre;
    const sequence::Rect label{x + labelInset + shift, y + inset + shift, bounds.width - 2 * labelInset, bounds.height - 2 * inset};
    if (!state.enabled && state.embossedDisabledLabel) {
        painter.text({label.x + 1, label.y + 1, label.width, label.height}, state.label, sequence::Font::caption,
            state.labelHeight, 0xffffffff, alignment, state.minimumLabelScale, state.minimumLabelScale < 1);
    }
    painter.text(label, state.label, sequence::Font::caption, state.labelHeight, ink, alignment,
        state.minimumLabelScale, state.minimumLabelScale < 1);

    if (state.focused) {
        for (auto column = x + 4; column < right - 4; column += 2) {
            painter.fill({column, y + 3, 1, 1}, ink);
            painter.fill({column, bottom - 4, 1, 1}, ink);
        }
        for (auto row = y + 5; row < bottom - 4; row += 2) {
            painter.fill({x + 4, row, 1, 1}, ink);
            painter.fill({right - 5, row, 1, 1}, ink);
        }
    }
}

}
