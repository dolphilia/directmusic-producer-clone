#include "SaveConfirmationPaint.h"

#include <cmath>

namespace desktop {
namespace {
using sequence::Font;
using sequence::Painter;
using sequence::Rect;

constexpr auto face = 0xffcecac1u;
constexpr auto shadow = 0xff757575u;
constexpr auto darkEdge = 0xff383838u;
constexpr auto white = 0xffffffffu;
constexpr auto black = 0xff000000u;
constexpr auto pointSize = 11.0f;

Rect inset(Rect r, float edge) {
    return {r.x + edge, r.y + edge, r.width - 2 * edge, r.height - 2 * edge};
}

void bevel(Painter& painter, Rect r, std::uint32_t topLeft, std::uint32_t bottomRight) {
    painter.fill({r.x, r.y, r.width, 1}, topLeft);
    painter.fill({r.x, r.y, 1, r.height}, topLeft);
    painter.fill({r.x, r.bottom() - 1, r.width, 1}, bottomRight);
    painter.fill({r.right() - 1, r.y + 1, 1, r.height - 1}, bottomRight);
}

void paintButton(Painter& painter, const SaveConfirmationButton& button, float textHeight, std::string_view closeSvg) {
    auto bounds = button.bounds;
    painter.fill(bounds, face);
    if (button.preferred) {
        painter.outline(bounds, black);
        bounds = inset(bounds, 1);
    }
    bevel(painter, bounds, button.pressed ? darkEdge : white, button.pressed ? white : darkEdge);
    bevel(painter, inset(bounds, 1), button.pressed ? shadow : face, button.pressed ? face : shadow);

    auto labelBounds = button.bounds;
    if (button.pressed) {
        labelBounds.x += 1;
        labelBounds.y += 1;
    }
    const auto centreX = labelBounds.x + std::floor(labelBounds.width / 2);
    if (button.closesWindow) {
        const auto centreY = labelBounds.y + std::floor(labelBounds.height / 2);
        painter.svg({centreX - 3, centreY - 3, 7, 6}, closeSvg);
        return;
    }
    painter.text(labelBounds, button.label, Font::dialog, textHeight, black, sequence::TextAlignment::centre);
    if (button.mnemonic >= 0) {
        const auto advance = [&](std::string_view text) {
            return std::ceil(painter.textWidth(text, Font::dialog, textHeight));
        };
        const auto offset = static_cast<std::size_t>(button.mnemonic);
        const auto start = centreX - std::floor(advance(button.label) / 2);
        const auto prefix = advance(button.label.substr(0, offset));
        painter.fill({start + prefix, labelBounds.bottom() - 5,
                      advance(button.label.substr(0, offset + 1)) - prefix, 1}, black);
    }
    if (button.focused) {
        const Rect focus{button.bounds.x + 4, button.bounds.y + 3, button.bounds.width - 8, button.bounds.height - 6};
        for (auto x = focus.x; x < focus.right(); x += 2) {
            painter.fill({x, focus.y, 1, 1}, black);
            painter.fill({x, focus.bottom() - 1, 1, 1}, black);
        }
        for (auto y = focus.y + 2; y < focus.bottom() - 1; y += 2) {
            painter.fill({focus.x, y, 1, 1}, black);
            painter.fill({focus.right() - 1, y, 1, 1}, black);
        }
    }
}
}

int saveConfirmationMessageHeight(std::string_view text, float width) {
    const auto size = sequence::textHeightForPointSize(Font::dialog, pointSize);
    return static_cast<int>(std::ceil(sequence::measureParagraphHeight(text, Font::dialog, size, width)));
}

void paintSaveConfirmation(Painter& painter, const SaveConfirmationFace& window,
                           std::string_view warningSvg, std::string_view closeSvg) {
    painter.fill(window.bounds, face);
    bevel(painter, window.bounds, face, darkEdge);
    bevel(painter, inset(window.bounds, 1), white, shadow);

    const auto caption = window.caption;
    constexpr auto end = 0xff9dc3ebu;
    painter.horizontalGradient({caption.x, caption.y, caption.width - 16, caption.height}, 0xff0d215cu, end);
    painter.fill({caption.right() - 16, caption.y, 16, caption.height}, end);
    painter.text({caption.x + 2, caption.y, window.closeButton.bounds.x - caption.x - 4, caption.height},
                 window.title, Font::dialogBold, sequence::textHeightForPointSize(Font::dialogBold, pointSize), white);

    const auto textHeight = sequence::textHeightForPointSize(Font::dialog, pointSize);
    painter.svg(window.warningBounds, warningSvg);
    painter.paragraph(window.messageBounds, window.message, Font::dialog, textHeight, black);
    for (const auto& button : window.buttons) paintButton(painter, button, textHeight, closeSvg);
    paintButton(painter, window.closeButton, textHeight, closeSvg);
}

}
