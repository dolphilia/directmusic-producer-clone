#pragma once

#include "SequenceGeometry.h"

#include <utility>
#include <vector>

namespace desktop::sequence {

using Region = std::vector<Rect>;

inline void subtract(Region& areas, Rect cut) {
    Region remaining;
    remaining.reserve(areas.size() + 3);
    for (const auto area : areas) {
        const auto overlap = area.intersect(cut);
        if (overlap.empty()) {
            remaining.push_back(area);
            continue;
        }
        const Rect pieces[]{
            {area.x, area.y, area.width, overlap.y - area.y},
            {area.x, overlap.bottom(), area.width, area.bottom() - overlap.bottom()},
            {area.x, overlap.y, overlap.x - area.x, overlap.height},
            {overlap.right(), overlap.y, area.right() - overlap.right(), overlap.height}
        };
        for (const auto piece : pieces)
            if (!piece.empty()) remaining.push_back(piece);
    }
    areas = std::move(remaining);
}

inline void subtract(Region& areas, const Region& cuts) {
    for (const auto cut : cuts) subtract(areas, cut);
}

} // namespace desktop::sequence
