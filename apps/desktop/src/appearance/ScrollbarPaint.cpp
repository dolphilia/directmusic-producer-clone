#include "ScrollbarPaint.h"
#include "SequenceView.h"

#include <cmath>
#include <string>
#include <utility>

namespace desktop {
namespace {

using sequence::Painter;
using sequence::Rect;

const std::string& arrowSvg(ScrollArrow arrow, bool enabled) {
    static const auto icons = [] {
        std::array<std::array<std::string, 4>, 2> result;
        constexpr std::array names{"scroll-up", "scroll-down", "scroll-left", "scroll-right"};
        for (std::size_t index = 0; index < names.size(); ++index) {
            auto svg = sequence::bundledControlSvg(names[index]);
            result[1][index] = svg;
            if (const auto ink = svg.find("#000000"); ink != std::string::npos)
                svg.replace(ink, 7, "#808080");
            result[0][index] = std::move(svg);
        }
        return result;
    }();
    return icons[enabled][static_cast<std::size_t>(arrow)];
}

}

void paintScrollbarPart(sequence::Painter& painter, const ScrollbarPart& part) {
    const auto box = part.bounds;
    const auto start = part.pressed ? 0xffd5d5d5 : part.hovered ? 0xfffafafa : 0xfff5f5f5;
    const auto end = part.pressed ? 0xffe7e7e7 : part.hovered ? 0xffededed : 0xffe6e6e6;
    painter.verticalGradient(box, start, end);
    const auto light = part.pressed ? 0xff808080 : 0xffffffff;
    const auto dark = part.pressed ? 0xffffffff : 0xff777777;
    painter.fill({box.x, box.y, box.width, 1}, light);
    painter.fill({box.x, box.y, 1, box.height}, light);
    painter.fill({box.x, box.bottom() - 1, box.width, 1}, dark);
    painter.fill({box.right() - 1, box.y, 1, box.height}, dark);
}

namespace {

void paintTrack(Painter& painter, Rect track) {
    const auto area = track.intersect(painter.dirty());
    if (area.empty()) return;
    painter.fill(track, 0xffffffff);
    const auto left = static_cast<int>(std::floor(area.x - track.x));
    const auto top = static_cast<int>(std::floor(area.y - track.y));
    const auto right = static_cast<int>(std::ceil(area.right() - track.x));
    const auto bottom = static_cast<int>(std::ceil(area.bottom() - track.y));
    for (int row = top; row < bottom; ++row)
        for (int column = left + ((left + row) & 1); column < right; column += 2)
            painter.fill({track.x + static_cast<float>(column), track.y + static_cast<float>(row), 1, 1}, 0xfff0f0f0);
}

}

void paintScrollbar(Painter& painter, const ScrollbarPaint& state) {
    paintTrack(painter, state.track);
    const auto thumb = state.thumb.bounds;
    if (!thumb.intersect(painter.dirty()).empty()) {
        paintScrollbarPart(painter, state.thumb);
        if (state.focused && thumb.width > 6 && thumb.height > 6)
            painter.outline({thumb.x + 3, thumb.y + 3, thumb.width - 6, thumb.height - 6}, 0xff245887);
    }
    const std::array directions = state.vertical ? std::array{ScrollArrow::up, ScrollArrow::down}
                                                   : std::array{ScrollArrow::left, ScrollArrow::right};
    for (std::size_t index = 0; index < state.arrows.size(); ++index) {
        const auto& arrow = state.arrows[index];
        const auto box = arrow.bounds;
        if (box.intersect(painter.dirty()).empty()) continue;
        paintScrollbarPart(painter, arrow);
        const float shift = arrow.pressed ? 1 : 0;
        painter.svg({box.x + box.width / 2 - 4 + shift, box.y + box.height / 2 - 4 + shift, 8, 8},
                    arrowSvg(directions[index], state.enabled));
    }
}

void paintCompactScrollbar(Painter& painter, const ScrollbarPaint& state) {
    painter.fill(state.track, 0xfff0f0f0);
    const auto& thumb = state.thumb;
    if (!thumb.bounds.empty()) {
        const auto width = thumb.hovered || thumb.pressed ? 5.0f : 2.0f;
        const auto x = thumb.bounds.x + std::floor((thumb.bounds.width - width) / 2);
        painter.fill({x, thumb.bounds.y, width, thumb.bounds.height},
            thumb.pressed ? 0xff505050 : thumb.hovered ? 0xff707070 : 0xff868686);
    }

    static const std::array icons{sequence::bundledControlSvg("list-scroll-up"),
                                  sequence::bundledControlSvg("list-scroll-down")};
    for (std::size_t index = 0; index < state.arrows.size(); ++index) {
        const auto& arrow = state.arrows[index];
        const auto bounds = arrow.bounds;
        if (bounds.intersect(painter.dirty()).empty()) continue;
        painter.fill(bounds, arrow.pressed ? 0xffcccccc : arrow.hovered ? 0xffe0e0e0 : 0xfff0f0f0);
        if (arrow.pressed || arrow.hovered)
            painter.svg({bounds.x + bounds.width * 0.5f - 4, bounds.y + bounds.height * 0.5f - 4, 8, 8},
                icons[index]);
    }
}

}
