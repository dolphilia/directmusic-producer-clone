#include "PropertyFrame.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace desktop {

void paintPropertyPage(sequence::Painter& painter, sequence::Rect bounds) {
    if (bounds.empty()) return;
    painter.fill(bounds, 0xfff0f0f0);
    painter.fill({bounds.x, bounds.y, 1, bounds.height}, 0xffffffff);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, 0xffa0a0a0);
    painter.fill({bounds.right() - 1, bounds.y, 1, bounds.height}, 0xffa0a0a0);
}

void paintPropertyTab(sequence::Painter& painter, sequence::Rect bounds, const PropertyTabFace& tab) {
    if (!tab.selected) {
        bounds.y += 2;
        bounds.height -= tab.wave ? 2 : 3;
    }
    if (bounds.width < 4 || bounds.height < 3) return;

    const auto x = bounds.x, y = bounds.y, width = bounds.width, height = bounds.height;
    const auto right = bounds.right(), bottom = bounds.bottom();
    const auto ink = tab.enabled || tab.wave ? 0xff000000 : 0xff808080;
    if (tab.wave) {
        painter.fill(bounds, tab.pressed ? 0xffdddddd : 0xffededed);
        painter.fill({x, y, width, 1}, 0xffffffff);
        painter.fill({x, y, 1, height}, 0xffffffff);
        painter.fill({right - 1, y, 1, height}, 0xff858585);
        painter.text({x + 4, y, width - 8, height}, tab.caption, sequence::Font::caption, tab.textHeight, ink,
                     sequence::TextAlignment::centre, 1, true);
    } else {
        painter.fill({x + 1, y + 1, width - 2, height - 1}, tab.pressed ? 0xffe2e2e2 : 0xfff0f0f0);
        painter.fill({x + 2, y, width - 4, 1}, 0xffffffff);
        painter.fill({x, y + 2, 1, height - 2}, 0xffffffff);
        painter.fill({x + 1, y + 1, 1, 1}, 0xffffffff);
        painter.fill({right - 2, y + 1, 1, height - 1}, 0xffa0a0a0);
        painter.fill({right - 1, y + 2, 1, height - 2}, 0xff707070);
        painter.text({x + tab.captionInset, y + 1, width - 2 * tab.captionInset, height - 2},
                     tab.caption, sequence::Font::caption, tab.textHeight, ink, sequence::TextAlignment::left, 1, true);
    }

    if (!tab.focused) return;
    for (auto column = x + 2; column < right - 2; column += 2) {
        painter.fill({column, y + 2, 1, 1}, ink);
        painter.fill({column, bottom - 3, 1, 1}, ink);
    }
    for (auto row = y + 4; row < bottom - 3; row += 2) {
        painter.fill({x + 2, row, 1, 1}, ink);
        painter.fill({right - 3, row, 1, 1}, ink);
    }
}

void paintWaveDocumentTab(sequence::Painter& painter, sequence::Rect bounds, const PropertyTabFace& tab,
                         float indent, std::uint32_t fill, std::uint32_t edge) {
    if (bounds.empty()) return;
    const auto left = bounds.x, top = bounds.y;
    const auto right = bounds.right(), base = bounds.bottom() - 1;
    const sequence::Point outline[]{{left, base}, {left + indent - 1, top + 2}, {left + indent + 2, top + 1},
        {right - indent - 2, top + 1}, {right - indent + 1, top + 2}, {right - 1, base}};
    painter.fillPolygon(outline, fill);
    painter.stroke(outline, tab.selected ? 1.0f : 0.5f, edge);
    const auto ink = tab.enabled ? 0xff000000u : 0xff808080u;
    painter.text({left + indent, top, bounds.width - indent * 2, bounds.height}, tab.caption,
        sequence::Font::caption, tab.textHeight, ink, sequence::TextAlignment::centre, 0.7f, true);
    if (tab.focused)
        for (auto x = left + indent; x < right - indent; x += 2) painter.fill({x, base - 3, 1, 1}, ink);
}

void paintPropertyTabOverflow(sequence::Painter& painter, sequence::Rect bounds, bool highlighted) {
    // The cross cuts through the disc so the translucent white rim and cross match.
    constexpr auto start = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 120"><circle cx="60" cy="60" r="60" fill="white" opacity=".6"/><path fill-rule="evenodd" d="M110 60A50 50 0 1 0 10 60A50 50 0 1 0 110 60Z M53 32h14v21h21v14H67v21H53V67H32V53h21z" opacity=")";
    constexpr auto end = R"("/></svg>)";
    painter.svg(bounds, std::string(start) + (highlighted ? ".8" : ".35") + end);
}

void paintPropertyFrame(sequence::Painter& painter, sequence::Rect bounds, std::string_view title) {
    if (bounds.height <= 6 || bounds.empty())
        return;
    constexpr std::uint32_t edge = 0xff9b9b9b;
    const auto x = bounds.x;
    const auto y = bounds.y;
    const auto right = bounds.right();
    const auto bottom = bounds.bottom();
    const auto top = y + 6;
    const auto labelX = std::min(right, x + 9);
    const auto labelWidth = painter.text({labelX, y, right - labelX, 12}, title, sequence::Font::caption, 11, 0xff000000);
    const auto gapStart = std::min(right, x + 7);
    const auto gapEnd = std::min(right, gapStart + std::ceil(labelWidth) + 4);
    painter.fill({x, top, gapStart - x, 1}, edge);
    painter.fill({gapEnd, top, right - gapEnd, 1}, edge);
    painter.fill({x, top, 1, bottom - top}, edge);
    painter.fill({right - 1, top, 1, bottom - top}, edge);
    painter.fill({x, bottom - 1, bounds.width, 1}, edge);
}

void paintPropertySpin(sequence::Painter& painter, sequence::Rect bounds, bool up, bool enabled, bool pressed) {
    if (bounds.empty())
        return;
    const auto topLeft = pressed ? 0xff808080 : 0xffffffff;
    const auto bottomRight = pressed ? 0xffffffff : 0xff777777;
    const auto ink = enabled ? 0xff202020 : 0xffa0a0a0;
    painter.fill(bounds, pressed ? 0xffd5d5d5 : 0xffededed);
    painter.fill({bounds.x, bounds.y, bounds.width, 1}, topLeft);
    painter.fill({bounds.x, bounds.y, 1, bounds.height}, topLeft);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, bottomRight);
    painter.fill({bounds.right() - 1, bounds.y, 1, bounds.height}, bottomRight);
    const auto x = bounds.x + std::floor(bounds.width / 2);
    const auto y = bounds.y + std::floor(bounds.height / 2) - 1;
    painter.fill({x, y + (up ? 0 : 1), 1, 1}, ink);
    painter.fill({x - 1, y + (up ? 1 : 0), 3, 1}, ink);
}

void paintInsetTextFrame(sequence::Painter& painter, sequence::Rect bounds, bool enabled) {
    const auto edge = enabled ? 0xff737373 : 0xffa5a5a5;
    painter.fill({bounds.x, bounds.y, bounds.width, 1}, edge);
    painter.fill({bounds.x, bounds.y, 1, bounds.height}, edge);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, 0xffffffff);
}

void paintPropertyNumberBevel(sequence::Painter& painter, sequence::Rect bounds, bool enabled,
                              std::uint32_t disabledFill) {
    painter.fill(bounds, enabled ? 0xffffffff : disabledFill);
    paintInsetTextFrame(painter, bounds, enabled);
}

void paintTimedPositionNumber(sequence::Painter& painter, sequence::Rect bounds, std::string_view text,
                              float fontSize, bool focused) {
    painter.fill(bounds, 0xffffffff);
    painter.outline(bounds, focused ? 0xffaaa5e5u : 0xffd4d4d4u);
    painter.outline({bounds.x + 1, bounds.y + 1, bounds.width - 2, bounds.height - 2},
        focused ? 0xffb2aee9u : 0xffedededu);
    if (!focused)
        painter.text({bounds.x + 3, bounds.y, bounds.width - 5, bounds.height}, text,
            sequence::Font::caption, fontSize, 0xff000000);
}

namespace {
void paintFocusDots(sequence::Painter& painter, sequence::Rect bounds, std::uint32_t colour) {
    for (auto x = bounds.x; x < bounds.right(); x += 2) {
        painter.fill({x, bounds.y, 1, 1}, colour);
        painter.fill({x, bounds.bottom() - 1, 1, 1}, colour);
    }
    for (auto y = bounds.y + 2; y < bounds.bottom() - 1; y += 2) {
        painter.fill({bounds.x, y, 1, 1}, colour);
        painter.fill({bounds.right() - 1, y, 1, 1}, colour);
    }
}
}

void paintPropertySlider(sequence::Painter& painter, sequence::Rect track, float position,
                         PropertySliderAppearance appearance, bool enabled, bool focused) {
    if (track.empty()) return;
    const auto middle = track.y + std::floor(track.height / 2);
    const auto thumbX = position;
    if (appearance == PropertySliderAppearance::compact) {
        const sequence::Rect thumb{thumbX - 2, middle - 5, 5, 11};
        painter.fill({track.x, middle, track.width, 1}, 0xff808080);
        painter.fill({track.x, middle + 1, track.width, 1}, 0xffffffff);
        painter.fill(thumb, 0xffb8b8b8);
        painter.fill({thumb.x, thumb.y, 1, thumb.height}, 0xffffffff);
        painter.fill({thumb.right() - 1, thumb.y, 1, thumb.height}, 0xff707070);
        if (focused) paintFocusDots(painter, track, 0xff707070);
        return;
    }

    const auto railWidth = std::max(0.0f, track.width - 6);
    const sequence::Rect thumb{thumbX - 3, middle - 7, 6, 15};
    painter.fill({track.x + 3, middle, railWidth, 1}, 0xff909090);
    painter.fill({track.x + 3, middle + 1, railWidth, 1}, 0xffffffff);
    painter.fill(thumb, enabled ? 0xffe8e8e8 : 0xffd4d0c8);
    painter.fill({thumb.x, thumb.y, thumb.width, 1}, 0xffffffff);
    painter.fill({thumb.x, thumb.y, 1, thumb.height}, 0xffffffff);
    painter.fill({thumb.right() - 1, thumb.y, 1, thumb.height}, 0xff808080);
    painter.fill({thumb.x, thumb.bottom() - 1, thumb.width, 1}, 0xff808080);
    if (focused && appearance == PropertySliderAppearance::standardWithFocus)
        paintFocusDots(painter, {track.x + 1, track.y + 1, track.width - 2, track.height - 2}, 0xff808080);
}

void paintPropertyRangeLock(sequence::Painter& painter, sequence::Rect bounds, std::string_view artwork,
                            bool enabled, bool pressed, bool focused) {
    if (bounds.empty()) return;
    painter.fill(bounds, pressed ? 0xffd5d5d5 : 0xffededed);
    painter.fill({bounds.x, bounds.y, bounds.width, 1}, 0xffffffff);
    painter.fill({bounds.x, bounds.y, 1, bounds.height}, 0xffffffff);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, 0xff808080);
    painter.fill({bounds.right() - 1, bounds.y, 1, bounds.height}, 0xff808080);
    const sequence::Rect inset{bounds.x + 2, bounds.y + 2, bounds.width - 4, bounds.height - 4};
    if (!enabled) {
        painter.fill(inset, 0xffb7b7b7);
        return;
    }
    const auto x = bounds.x + std::trunc((bounds.width - 12) / 2) - 1;
    const auto y = bounds.y + std::trunc((bounds.height - 9) / 2) - 4;
    painter.svg({x, y, 14, 17}, artwork);
    if (focused) paintFocusDots(painter, inset, 0xff808080);
}

void paintPropertyCheck(sequence::Painter& painter, sequence::Rect bounds, std::string_view caption,
                        float labelHeight, bool enabled, bool checked, bool pressed, bool focused, bool mixed,
                        bool useEnabledColoursWhenDisabled) {
    const sequence::Rect square{bounds.x + 4, bounds.y + std::floor((bounds.height - 12) / 2), 12, 12};
    const auto edge = enabled ? 0xff666666 : 0xffa0a0a0;
    const auto normalColours = enabled || useEnabledColoursWhenDisabled;
    const auto ink = normalColours ? 0xff000000 : 0xff777777;
    painter.fill(square, normalColours && !pressed ? 0xffffffff : 0xffd4d0c8);
    painter.fill({square.x, square.y, 12, 1}, edge);
    painter.fill({square.x, square.y, 1, 12}, edge);
    painter.fill({square.right() - 1, square.y + 1, 1, 11}, 0xffb5b5b5);
    painter.fill({square.x + 1, square.bottom() - 1, 11, 1}, 0xffb5b5b5);
    if (checked || mixed) {
        const sequence::Point check[] = {{square.x + 3, square.y + 5.5f},
            {square.x + 5, square.y + 8.5f}, {square.x + 9, square.y + 3.5f}};
        painter.stroke(check, 1.5f, mixed ? 0xff777777 : ink);
    }
    const auto x = bounds.x + 19;
    const auto labelWidth = painter.text({x, bounds.y, bounds.width - 19, bounds.height},
                                         caption, sequence::Font::caption, labelHeight, ink);
    if (focused && (caption.empty() || labelWidth > 0)) {
        const auto left = caption.empty() ? square.x - 2 : x;
        const auto y = caption.empty() ? square.y - 2 : bounds.y + 3;
        const auto lower = caption.empty() ? square.bottom() + 1 : bounds.bottom() - 4;
        const auto end = caption.empty() ? square.right() + 1 : std::min(bounds.right(), x + std::ceil(labelWidth)) - 1;
        for (auto column = left; column <= end; column += 2) {
            painter.fill({column, y, 1, 1}, ink);
            painter.fill({column, lower, 1, 1}, ink);
        }
        for (auto row = y + 2; row < lower; row += 2) {
            painter.fill({left, row, 1, 1}, ink);
            painter.fill({end, row, 1, 1}, ink);
        }
    }
}

void paintBoundaryFrame(sequence::Painter& painter, sequence::Rect bounds, std::string_view title,
                        float titleHeight, std::uint32_t background) {
    if (bounds.height <= 8 || bounds.width <= 9) return;
    const auto x = bounds.x;
    const auto top = bounds.y + 6;
    const auto bottom = bounds.bottom();
    painter.outline({x + 1, top + 1, bounds.width - 1, bottom - top - 1}, 0xffffffff);
    painter.outline({x, top, bounds.width - 1, bottom - top - 1}, 0xffa0a0a0);
    const auto titleWidth = std::min(bounds.width - 7, std::ceil(painter.textWidth(title, sequence::Font::caption, titleHeight)) + 5);
    painter.fill({x + 7, bounds.y, titleWidth, 12}, background);
    painter.text({x + 9, bounds.y, titleWidth - 2, 12}, title, sequence::Font::caption, titleHeight, 0xff000000);
}

void paintPropertyRadioIndicator(sequence::Painter& painter, sequence::Rect circle,
                                 bool enabled, bool checked, bool pressed) {
    painter.ellipse(circle, enabled ? 0xff707070 : 0xffa0a0a0);
    painter.ellipse({circle.x + 1, circle.y + 1, 9, 9}, enabled && !pressed ? 0xffffffff : 0xfff0f0f0);
    if (checked) painter.ellipse({circle.x + 3.5f, circle.y + 3.5f, 4, 4}, enabled ? 0xff000000 : 0xff808080);
}

void paintPropertyRadioButton(sequence::Painter& painter, sequence::Rect bounds, std::string_view label,
                              float labelHeight, bool enabled, bool checked, bool pressed, bool focused) {
    paintPropertyRadioIndicator(painter, {bounds.x + 2, bounds.y + (bounds.height - 11) / 2, 11, 11},
        enabled, checked, pressed);
    const auto ink = enabled ? 0xff000000 : 0xff808080;
    const sequence::Rect area{bounds.x + 16, bounds.y, bounds.width - 16, bounds.height};
    const auto width = painter.text(area, label, sequence::Font::caption, labelHeight, ink);
    if (focused && width > 0)
        paintFocusDots(painter, {area.x, area.y, std::min(area.width, std::ceil(width)), area.height}, ink);
}

void paintPropertyRadio(sequence::Painter& painter, sequence::Rect bounds, std::string_view label,
                        float labelHeight, float labelWidth, bool enabled, bool checked, bool pressed, bool focused) {
    const auto x = bounds.x + 2;
    const auto y = bounds.y + (bounds.height == 13 ? 1.0f : 2.5f);
    paintPropertyRadioIndicator(painter, {x, y, 11, 11}, enabled, checked, pressed);
    const auto ink = enabled ? 0xff000000 : 0xff808080;

    const sequence::Rect area{bounds.x + 17, bounds.y, bounds.width - 19, bounds.height};
    if (area.empty()) return;
    if (bounds.height > 16)
        painter.paragraph({area.x, area.y + 2, area.width, area.height - 2}, label, sequence::Font::caption, labelHeight, ink);
    else
        painter.text(area, label, sequence::Font::caption, labelHeight, ink);

    if (!focused) return;
    const auto right = area.x + std::min(area.width, std::ceil(labelWidth));
    const auto bottom = area.bottom() - 2;
    for (auto column = area.x - 1; column <= right; column += 2) {
        painter.fill({column, area.y + 1, 1, 1}, ink);
        painter.fill({column, bottom, 1, 1}, ink);
    }
    for (auto row = area.y + 3; row < bottom; row += 2) {
        painter.fill({area.x - 1, row, 1, 1}, ink);
        painter.fill({right, row, 1, 1}, ink);
    }
}

}
