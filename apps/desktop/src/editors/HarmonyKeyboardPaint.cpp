#include "HarmonyKeyboardPaint.h"

#include <string>

namespace desktop {
namespace {

std::uint32_t adjustKeyColour(std::uint32_t colour, bool hovered, bool pressed) {
    if (!hovered && !pressed) return colour;
    const auto factor = 1.0f / (1.0f + (pressed ? 0.2f : 0.12f));
    const auto component = [colour, factor, pressed](unsigned shift) {
        const auto value = static_cast<float>((colour >> shift) & 255);
        return static_cast<std::uint32_t>(pressed ? factor * value : 255 - factor * (255 - value)) << shift;
    };
    return (colour & 0xff000000u) | component(16) | component(8) | component(0);
}

}

void paintHarmonyKey(sequence::Painter& painter, sequence::Rect bounds, const HarmonyKeyFace& face) {
    const bool black = harmonyBlackKey(face.note);
    const auto colour = face.selected ? face.selection : face.missing ? 0xff286abdu : black ? 0xff252525u
        : face.octaves > 1 && face.note < 24 ? 0xfff6e99au : 0xfffafafau;
    const bool light = face.selected || face.missing || black;
    const auto ink = light ? 0xffffffffu : 0xff292929u;
    painter.fill(bounds, face.enabled ? adjustKeyColour(colour, face.hovered, face.pressed) : 0xffb7b7b7u);
    painter.outline(bounds, 0xff444444u);
    if (face.root)
        painter.ellipse({bounds.x + (bounds.width - 4) * 0.5f, bounds.bottom() - 8, 4, 4}, ink);
    else if (face.note % 12 == 0 && bounds.width >= 6) {
        const auto label = face.octaves == 1 ? std::string("C") : std::to_string(face.note / 12 + 1);
        painter.text({bounds.x, bounds.bottom() - 12, bounds.width, 12}, label,
            sequence::Font::caption, 8, ink, sequence::TextAlignment::centre);
    }
    if (face.caret)
        painter.outline({bounds.x + 1, bounds.y + 1, bounds.width - 2, bounds.height - 2},
            light ? 0xffffffffu : 0xff000080u);
}

void paintInversionKeyboard(sequence::Painter& painter, sequence::Rect bounds, std::uint64_t tones, unsigned first, unsigned last) {
    painter.clip(bounds, [&] {
        visitInversionKeys(first, last, bounds.width, bounds.height, [&](unsigned note, float x, float width, float height) {
            const bool selected = note < 64 && (tones & (std::uint64_t{1} << note));
            const sequence::Rect area{bounds.x + x, bounds.y, width, height};
            painter.fill(area, selected ? 0xffff0000 : harmonyBlackKey(note) ? 0xff000000 : 0xffffffff);
            constexpr auto edge = 0xff000000u;
            painter.fill({area.x, area.y, area.width, 1}, edge, true);
            painter.fill({area.x, area.bottom() - 1, area.width, 1}, edge, true);
            painter.fill({area.x, area.y + 1, 1, area.height - 2}, edge, true);
            painter.fill({area.right() - 1, area.y + 1, 1, area.height - 2}, edge, true);
            if (note % 12 == 0)
                painter.text({area.x, area.bottom() - 10, area.width, 10}, std::to_string(note / 12 + 1),
                    sequence::Font::caption, 8, 0xff000000, sequence::TextAlignment::centre);
        });
    });
}

}
