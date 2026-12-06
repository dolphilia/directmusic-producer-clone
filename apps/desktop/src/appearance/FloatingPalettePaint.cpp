#include "FloatingPalettePaint.h"

#include "ClassicComboPaint.h"

#include <cmath>

namespace desktop {
namespace {

constexpr std::uint32_t face = 0xffc0c0c0;
constexpr std::uint32_t highlight = 0xffdfdfdf;
constexpr std::uint32_t shadow = 0xff808080;

void paintEdges(sequence::Painter& painter, sequence::Rect bounds, std::uint32_t topLeft, std::uint32_t bottomRight) {
    painter.fill({bounds.x, bounds.y, bounds.width, 1}, topLeft);
    painter.fill({bounds.x, bounds.y, 1, bounds.height}, topLeft);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, bottomRight);
    painter.fill({bounds.right() - 1, bounds.y + 1, 1, bounds.height - 1}, bottomRight);
}

void paintBevel(sequence::Painter& painter, sequence::Rect bounds, bool pressed) {
    painter.fill(bounds, face);
    paintEdges(painter, bounds, pressed ? 0xff000000 : 0xffffffff, pressed ? 0xffffffff : 0xff000000);
    paintEdges(painter, {bounds.x + 1, bounds.y + 1, bounds.width - 2, bounds.height - 2},
        pressed ? shadow : highlight, pressed ? highlight : shadow);
}

}

void paintFloatingPaletteFrame(sequence::Painter& painter, sequence::Rect bounds, sequence::Rect caption,
                               sequence::Rect title, std::string_view text, bool active) {
    const auto start = active ? 0xff000080 : shadow;
    const auto end = active ? 0xff1084d0 : face;
    paintBevel(painter, bounds, false);
    painter.fill(caption, end);
    painter.horizontalGradient({caption.x, caption.y, 0.91f * caption.width, caption.height}, start, end);
    painter.text(title, text, sequence::Font::captionBold, 11, active ? 0xffffffff : 0xff151515,
        sequence::TextAlignment::left, 1, true, sequence::TextBaseline::nearestPoint);
}

void paintFloatingPaletteClose(sequence::Painter& painter, sequence::Rect bounds, std::string_view icon,
                               bool pressed, bool focused) {
    paintBevel(painter, bounds, pressed);
    const auto offset = pressed ? 1 : 0;
    painter.svg({bounds.x + std::floor(bounds.width / 2) - 3 + offset,
                 bounds.y + std::floor(bounds.height / 2) - 3 + offset, 7, 6}, icon);
    if (focused) paintClassicFocusDots(painter, {bounds.x + 2, bounds.y + 2, bounds.width - 4, bounds.height - 4}, 0xff000000);
}

}
