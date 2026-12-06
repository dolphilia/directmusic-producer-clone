#include "ChoiceListPaint.h"

namespace desktop {

void paintClassicChoiceRow(sequence::Painter& painter, sequence::Rect bounds,
                           std::string_view caption, bool selected, bool enabled, ChoiceListStyle style,
                           float textHeight) {
    const bool highlighted = selected && (enabled || style.highlightDisabled);
    const auto ink = highlighted ? (enabled ? 0xffffffff : style.selectedDisabledText)
                                 : (enabled ? 0xff000000 : style.disabledText);
    painter.fill(bounds, highlighted ? style.selection : style.background);
    painter.text({bounds.x + style.inset, bounds.y, bounds.width - 2 * style.inset, bounds.height},
                 caption, sequence::Font::caption, textHeight, ink, sequence::TextAlignment::left,
                 style.minimumHorizontalScale, style.ellipsize);
    if (highlighted && style.showFocusDots) {
        const auto colour = style.focusColour == 0 ? ink : style.focusColour;
        const auto left = bounds.x + style.focusInset;
        const auto right = bounds.right() - style.focusInset - 1;
        for (auto x = left; x <= right; x += 2) {
            painter.fill({x, bounds.y, 1, 1}, colour);
            painter.fill({x, bounds.bottom() - 1, 1, 1}, colour);
        }
        for (auto y = bounds.y + 2; y < bounds.bottom() - 1; y += 2) {
            painter.fill({left, y, 1, 1}, colour);
            painter.fill({right, y, 1, 1}, colour);
        }
    }
}

void paintClassicChoiceFrame(sequence::Painter& painter, sequence::Rect bounds, sequence::Rect focusedRow) {
    painter.fill({bounds.x, bounds.y, bounds.width, 1}, 0xff777777);
    painter.fill({bounds.x, bounds.y, 1, bounds.height}, 0xff777777);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, 0xffffffff);
    painter.fill({bounds.right() - 1, bounds.y, 1, bounds.height}, 0xffffffff);

    if (focusedRow.empty()) return;
    constexpr std::uint32_t ink = 0xffffffff;
    for (auto x = focusedRow.x; x < focusedRow.right(); x += 2) {
        painter.fill({x, focusedRow.y, 1, 1}, ink);
        painter.fill({x, focusedRow.bottom() - 1, 1, 1}, ink);
    }
    for (auto y = focusedRow.y + 2; y < focusedRow.bottom() - 1; y += 2) {
        painter.fill({focusedRow.x, y, 1, 1}, ink);
        painter.fill({focusedRow.right() - 1, y, 1, 1}, ink);
    }
}

void paintClassicHeader(sequence::Painter& painter, sequence::Rect bounds) {
    painter.fill(bounds, 0xffeeeeee);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, 0xff777777);
}

void paintClassicHeaderColumn(sequence::Painter& painter, sequence::Rect bounds,
                              std::string_view caption, bool hovered, bool pressed, float textHeight) {
    if (hovered || pressed)
        painter.fill({bounds.x, bounds.y, bounds.width, bounds.height - 1}, pressed ? 0xffd4d0c8 : 0xffe5e5e5);
    painter.text({bounds.x + 3, bounds.y, bounds.width - 5, bounds.height},
                 caption, sequence::Font::caption, textHeight, 0xff000000);
}

}
