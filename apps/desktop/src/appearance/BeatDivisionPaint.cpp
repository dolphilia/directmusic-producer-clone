#include "BeatDivisionPaint.h"
#include "SequenceView.h"

#include <cmath>
#include <cstdio>
#include <string>

namespace desktop {

void paintBeatDivision(sequence::Painter& painter, sequence::Rect area, BeatDivision division,
                       std::uint32_t ink, float textHeight) {
    const auto icon = beatDivisionIcon(division);
    if (icon.empty()) {
        painter.text({area.x + 2, area.y, area.width - 4, area.height}, std::to_string(division.count),
            sequence::Font::caption, textHeight, ink, sequence::TextAlignment::centre, 0.7f);
        return;
    }

    static const auto assets = [] {
        std::array<std::string, beatDivisionIcons.size()> svg;
        for (std::size_t i = 0; i < svg.size(); ++i)
            svg[i] = sequence::bundledControlSvg(beatDivisionIcons[i]);
        return svg;
    }();
    const auto index = static_cast<std::size_t>(std::find(beatDivisionIcons.begin(), beatDivisionIcons.end(), icon)
        - beatDivisionIcons.begin());
    const auto& svg = assets[index];
    const auto x = area.x + 3;
    const auto y = area.y + std::floor(area.height / 2);
    const bool tuplet = icon == beatDivisionIcons.back();
    const sequence::Rect iconBounds{x, tuplet ? y : y - 7, 16, tuplet ? 5.0f : 16.0f};
    if (ink == 0xff000000) {
        painter.svg(iconBounds, svg);
    } else {
        auto coloured = svg;
        char colour[8];
        std::snprintf(colour, sizeof colour, "#%06x", static_cast<unsigned>(ink & 0x00ffffff));
        for (auto offset = coloured.find("#000000"); offset != std::string::npos;
             offset = coloured.find("#000000", offset + 7))
            coloured.replace(offset, 7, colour);
        painter.svg(iconBounds, coloured);
    }
    if (tuplet)
        painter.text({x, y - 7, 16, 11}, std::to_string(division.count), sequence::Font::caption,
            9, ink, sequence::TextAlignment::centre);
}

}
