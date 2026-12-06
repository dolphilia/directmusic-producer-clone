#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <string_view>

namespace desktop {
namespace sequence {
class Painter;
struct Rect;
}

struct BeatDivision {
    int count;
    int denominator;
    bool operator==(const BeatDivision&) const = default;
};

inline constexpr std::array beatDivisionIcons{"beat-whole", "beat-half", "beat-quarter", "beat-eighth",
    "beat-sixteenth", "beat-thirty-second", "beat-tuplet"};

constexpr std::string_view beatDivisionIcon(BeatDivision division) {
    const auto [count, denominator] = division;
    if (count < 1 || count > 9) return {};
    if (!std::has_single_bit(static_cast<unsigned>(count)) || (denominator == 8 && count >= 3))
        return beatDivisionIcons.back();
    const auto unit = static_cast<std::uint64_t>(denominator) * static_cast<unsigned>(count);
    if (unit < 4) return beatDivisionIcons[unit < 2 ? 0 : 1];
    return beatDivisionIcons[static_cast<std::size_t>(2 + std::clamp(std::bit_width(unit) - 3, 0, 3))];
}

void paintBeatDivision(sequence::Painter&, sequence::Rect, BeatDivision, std::uint32_t ink, float textHeight);

}
